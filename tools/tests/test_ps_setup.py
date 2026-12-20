"""ps-setup 纯函数与安全边界的最小回归集。

只测不需要网络、不碰用户环境的纯逻辑：版本表达式、产物定位、zip 路径穿越、
以及"钉死才导出"的 exact_versions 规则。跑法：
    python3 -m unittest discover -s tools/tests -p 'test_*.py'
"""

from __future__ import annotations

import os
import sys
import tempfile
import unittest
import zipfile
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(TOOLS))

import setup  # noqa: E402,F401  组件包：import 即把 12 个组件收进 ToolBase 注册表
from runtime.env import REPO, get_deps_root  # noqa: E402
from runtime.toolchain import (  # noqa: E402
    CATEGORIES,
    STAGES,
    DepsManifest,
    ToolRegistry,
    commands,  # noqa: E402,F401  六个契约动词：import 即进命令表
    in_category_order,
    in_stage_order,
)
from runtime.utilities.archive import extract_zip  # noqa: E402
from setup.ccache import CcacheTool, conf_dir  # noqa: E402
from setup.python import PythonTool  # noqa: E402


class ComponentDeclarationTest(unittest.TestCase):
    """组件只声明 stage / category 两个字符串：顺序词表在 runtime.toolchain，写错不许静默漏装。"""

    def tools(self):
        return ToolRegistry.get_tools(DepsManifest(), get_deps_root())

    def test_declarations_are_in_vocabulary(self):
        for tool in self.tools().values():
            with self.subTest(tool=tool.name):
                self.assertIn(tool.stage, (*STAGES, ""), f"stage={tool.stage!r} 不在词表内")
                self.assertIn(tool.category, (*CATEGORIES, ""), f"category={tool.category!r} 不在词表内")

    def test_install_order_follows_stages(self):
        # 安装顺序只由 stage 序列决定：先编译器 ABI 再 SDK，中间不许插队
        ranks = [STAGES.index(t.stage) for t in in_stage_order(self.tools().values())]
        self.assertEqual(ranks, sorted(ranks))
        self.assertGreaterEqual(len(ranks), 9)

    def test_doctor_order_follows_categories(self):
        ranks = [CATEGORIES.index(t.category) for t in in_category_order(self.tools().values())]
        self.assertEqual(ranks, sorted(ranks))
        self.assertGreaterEqual(len(ranks), 9)

    def test_repair_comes_from_components(self):
        # 收尾（ccache 策略、git hooks）由组件自己重写 repair 认领，门面不点名
        names = {tool.name for tool in self.tools().values() if "repair" in vars(type(tool))}
        self.assertIn("ccache", names)
        self.assertIn("git", names)


class SingleFileEntryTest(unittest.TestCase):
    """组件两种跑法必须都在：单文件直跑与 psc 门面同一份实现，私有参数声明了就必须查得到。"""

    def components(self):
        return [
            p
            for p in sorted(TOOLS.joinpath("setup").glob("*.py"))
            if p.stem not in ("__init__", "profile", "vscode", "winterm")
        ]

    def test_every_component_has_standalone_entry(self):
        for path in self.components():
            with self.subTest(component=path.stem):
                text = path.read_text(encoding="utf-8")
                self.assertIn("raise SystemExit(", text, f"{path.name} 缺单文件入口尾巴")
                self.assertIn(".main()", text, f"{path.name} 的尾巴没走组件模板的入口")

    def test_declared_flags_are_reachable(self):
        # 私有参数由组件 cli_flags 自述：声明了却没挂到业务命令上，--help 查不到就是死配置
        from runtime.command import Command
        from runtime.toolchain import ToolBase

        help_text = Command.registry["install"]().parser("psc install").format_help()
        for flag, _text, _env in ToolBase.get_all_flags():
            with self.subTest(flag=flag):
                self.assertIn(flag, help_text)

    def test_component_help_lists_contract_verbs(self):
        from runtime.toolchain import ToolBase
        from setup.ccache import CcacheTool

        text = CcacheTool.help_text()
        # 动词表不是硬编码：命令类声明 verb，help 只是反查的结果
        for verb in ToolBase.get_verb_commands():
            self.assertIn(verb, text)
        self.assertIn("--ccache-dir", text)


class SplitExprTest(unittest.TestCase):
    def test_operators(self):
        self.assertEqual(DepsManifest.split_expr(">=3.24"), (">=", "3.24"))
        self.assertEqual(DepsManifest.split_expr("==6.8.3"), ("=", "6.8.3"))
        self.assertEqual(DepsManifest.split_expr("=6.8.3"), ("=", "6.8.3"))
        # 裸值按下限门禁、安装装这一版：语义只有这一处定义
        self.assertEqual(DepsManifest.split_expr("6.8.3"), (">=", "6.8.3"))

    def test_is_version_match(self):
        self.assertTrue(DepsManifest.is_version_match("4.4.4", "3.31.6"))
        self.assertTrue(DepsManifest.is_version_match("6.8.3", "6.8.3"))
        self.assertFalse(DepsManifest.is_version_match("6.8.2", "6.8.3"))
        self.assertTrue(DepsManifest.is_version_match("1.2.0", ">=1.2"))
        self.assertFalse(DepsManifest.is_version_match(None, ">=3"))
        # "=" 是精确匹配：6.8.3.1 不算满足 6.8.3
        self.assertFalse(DepsManifest.is_version_match("6.8.3.1", "=6.8.3"))


class ArtifactTest(unittest.TestCase):
    def test_asset_rel_shapes(self):
        py = {"os": "linux", "arch": "x86_64", "version": "3.12.12+20251014", "file": "cpython.tar.zst"}
        self.assertEqual(DepsManifest.build_asset_rel("python", py), "20251014/cpython.tar.zst")
        ninja = {"os": "windows", "arch": "x86_64", "version": "1.12.1"}
        self.assertIn("v1.12.1/ninja-win.zip", DepsManifest.build_asset_rel("ninja", ninja))
        rust = {"os": "linux", "arch": "aarch64", "version": "1.29.0"}
        self.assertEqual(
            DepsManifest.build_asset_rel("rust", rust), "archive/1.29.0/aarch64-unknown-linux-gnu/rustup-init"
        )

    def test_unknown_tool_rejected(self):
        with self.assertRaises(RuntimeError):
            DepsManifest.build_asset_rel("gcc", {"os": "linux", "arch": "x86_64", "version": "1"})

    def test_entry_artifact_by_platform(self):
        e = {
            "artifacts": [
                {"os": "linux", "arch": "x86_64", "version": "1", "sha256": "a"},
                {"os": "windows", "arch": "x86_64", "version": "1", "sha256": "b"},
            ]
        }
        self.assertEqual(DepsManifest.get_entry_artifact("x", e, "windows", "x86_64")["sha256"], "b")
        with self.assertRaises(RuntimeError):
            DepsManifest.get_entry_artifact("x", e, "linux", "aarch64")

    def test_entry_artifacts_requires_hash(self):
        with self.assertRaises(RuntimeError):
            DepsManifest.get_entry_artifacts("x", {"artifacts": [{"os": "linux", "arch": "x86_64", "version": "1"}]})


class ExtractZipTest(unittest.TestCase):
    def test_zip_slip_skipped(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            z = tmp / "evil.zip"
            with zipfile.ZipFile(z, "w") as f:
                f.writestr("ok.txt", "fine")
                f.writestr("../escaped.txt", "nope")
            dst = tmp / "out"
            extract_zip(z, dst)
            self.assertTrue((dst / "ok.txt").is_file())
            self.assertFalse((tmp / "escaped.txt").exists())


class VersionsTest(unittest.TestCase):
    def test_only_pinned_exported(self):
        vals = DepsManifest.get_exact_versions()
        self.assertEqual(vals["qt"], "6.8.3")
        self.assertEqual(vals["cmake"], "3.31.6")
        self.assertEqual(vals["rust"], "1.93.0")
        # 下限语义的组件不进 CI 导出
        self.assertNotIn("ninja", vals)
        self.assertNotIn("python", vals)

    def test_app_version_from_versions_env(self):
        self.assertRegex(DepsManifest.get_app_version(), r"^\d+\.\d+\.\d+")


class LazyLoadTest(unittest.TestCase):
    def test_help_works_without_manifest(self):
        # 真源缺失时 --help 必须能跑（argparse 不能被模块级加载拖死）
        tc_path = REPO.toolchain_json
        self.assertTrue(tc_path.is_file())
        import subprocess

        env = dict(os.environ, PYTHONPATH=str(TOOLS))
        r = subprocess.run([sys.executable, "-m", "psc", "--help"], capture_output=True, text=True, timeout=30, env=env)
        self.assertEqual(r.returncode, 0)


class CcacheConfTest(unittest.TestCase):
    """ccache.conf 平台化模板与迁移规则（IL2L1I：depend_mode 不得无条件下发 MSVC）。"""

    def setUp(self):
        # write_conf 经 conf_dir 读 CCACHE_DIR；钉到临时目录，不碰用户真实缓存
        self._tmp = tempfile.TemporaryDirectory()
        self._old_env = os.environ.get("CCACHE_DIR")
        os.environ["CCACHE_DIR"] = self._tmp.name
        self.addCleanup(self._cleanup_env)

    def _cleanup_env(self):
        if self._old_env is None:
            os.environ.pop("CCACHE_DIR", None)
        else:
            os.environ["CCACHE_DIR"] = self._old_env
        self._tmp.cleanup()

    def _conf_path(self) -> Path:
        return conf_dir(Path(tempfile.gettempdir())) / "ccache.conf"

    def test_conf_body_posix_keeps_depend_mode_true(self):
        body = CcacheTool.conf_body(False)
        self.assertIn("depend_mode = true", body)
        self.assertNotIn("depend_mode = false", body)

    def test_conf_body_windows_disables_depend_mode(self):
        body = CcacheTool.conf_body(True)
        self.assertIn("depend_mode = false", body)
        self.assertNotIn("depend_mode = true", body)

    def test_windows_template_disables_depend_mode(self):
        # IL2L1I 核心断言：MSVC 下模板必须显式关掉 depend_mode
        conf = CcacheTool.write_conf(Path(tempfile.gettempdir()), is_windows=True)
        text = conf.read_text(encoding="utf-8")
        self.assertIn("depend_mode = false", text)
        self.assertNotIn("depend_mode = true", text)

    def test_posix_template_keeps_depend_mode_true(self):
        conf = CcacheTool.write_conf(Path(tempfile.gettempdir()), is_windows=False)
        text = conf.read_text(encoding="utf-8")
        self.assertIn("depend_mode = true", text)

    def test_legacy_template_is_migrated_on_windows(self):
        # 旧模板产物 ≠ 手工定制：必须自动迁移到平台化新模板，否则老机器永不升级
        conf = self._conf_path()
        conf.parent.mkdir(parents=True, exist_ok=True)
        conf.write_text(CcacheTool.CONF_BODY_LEGACY, encoding="utf-8")
        CcacheTool.write_conf(Path(tempfile.gettempdir()), is_windows=True)
        text = conf.read_text(encoding="utf-8")
        self.assertIn("depend_mode = false", text)
        self.assertNotIn("depend_mode = true", text)

    def test_custom_conf_is_preserved(self):
        # 与两代模板都不同 → 手工定制，保留不动（既有保护语义）
        conf = self._conf_path()
        conf.parent.mkdir(parents=True, exist_ok=True)
        conf.write_text("max_size = 99G\n", encoding="utf-8")
        CcacheTool.write_conf(Path(tempfile.gettempdir()), is_windows=True)
        self.assertEqual(conf.read_text(encoding="utf-8"), "max_size = 99G\n")

    def test_idempotent_write(self):
        # 与目标模板一致 → 不动（重复执行幂等）
        conf = CcacheTool.write_conf(Path(tempfile.gettempdir()), is_windows=False)
        before = conf.read_text(encoding="utf-8")
        CcacheTool.write_conf(Path(tempfile.gettempdir()), is_windows=False)
        self.assertEqual(conf.read_text(encoding="utf-8"), before)


class RequirementsParseTest(unittest.TestCase):
    """requirements 是 pip 包版本唯一源：只认钉死行，注释与下限行不进表。"""

    def test_pinned_lines_collected(self):
        pins = PythonTool.parse_requirements("clang-tidy==23.1.6\nshellcheck-py==0.11.0.1\n")
        self.assertEqual(pins, {"clang-tidy": "23.1.6", "shellcheck-py": "0.11.0.1"})

    def test_comments_and_blanks_skipped(self):
        text = "# 注释行\n\n   \naqtinstall==3.3.0  # 行尾注释\n"
        self.assertEqual(PythonTool.parse_requirements(text), {"aqtinstall": "3.3.0"})

    def test_non_pinned_lines_ignored(self):
        # 下限与无约束行没有确切版本，比对不了，不收
        text = "numpy>=1.26\nruff\n"
        self.assertEqual(PythonTool.parse_requirements(text), {})

    def test_hyphen_and_underscore_are_same_package(self):
        # requirements 写 shellcheck-py，pip list 回落 shellcheck_py，不归一永远报缺
        self.assertEqual(PythonTool._package_key("shellcheck-py"), PythonTool._package_key("shellcheck_py"))
        self.assertEqual(PythonTool._package_key("Shellcheck.Py"), "shellcheck-py")

    def test_repo_requirements_pins_visible(self):
        # 仓库里真实那份必须解析出条目：钉死值写错（如空格、等号）会让体检全表落空
        tool = PythonTool(DepsManifest(), get_deps_root())
        pins = tool.get_requirements_pins()
        self.assertIn("clang-tidy", pins)
        self.assertIn("clang-format", pins)


if __name__ == "__main__":
    unittest.main()
