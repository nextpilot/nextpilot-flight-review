"""ps-setup 纯函数与安全边界的最小回归集。

只测不需要网络、不碰用户环境的纯逻辑：版本表达式、产物定位、zip 路径穿越、
以及"钉死才导出"的 exact_versions 规则。跑法：
    python3 -m unittest discover -s tools/tests -p 'test_*.py'
"""

from __future__ import annotations

import importlib.util
import os
import sys
import tempfile
import unittest
import zipfile
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent
SETUP = TOOLS / "setup"
sys.path.insert(0, str(SETUP))


def load_ps_setup():
    """按路径载入并登记进 sys.modules（dataclass 需要）。"""
    spec = importlib.util.spec_from_file_location("ps_setup", SETUP / "setup.py")
    assert spec and spec.loader
    mod = importlib.util.module_from_spec(spec)
    sys.modules["ps_setup"] = mod
    spec.loader.exec_module(mod)
    return mod


ps = load_ps_setup()


class SplitExprTest(unittest.TestCase):
    def test_operators(self):
        self.assertEqual(ps.DepsManifest.split_expr(">=3.24"), (">=", "3.24"))
        self.assertEqual(ps.DepsManifest.split_expr("==6.8.3"), ("=", "6.8.3"))
        self.assertEqual(ps.DepsManifest.split_expr("=6.8.3"), ("=", "6.8.3"))
        # 裸值按下限门禁、安装装这一版：语义只有这一处定义
        self.assertEqual(ps.DepsManifest.split_expr("6.8.3"), (">=", "6.8.3"))

    def test_is_version_match(self):
        self.assertTrue(ps.DepsManifest.is_version_match("4.4.4", "3.31.6"))
        self.assertTrue(ps.DepsManifest.is_version_match("6.8.3", "6.8.3"))
        self.assertFalse(ps.DepsManifest.is_version_match("6.8.2", "6.8.3"))
        self.assertTrue(ps.DepsManifest.is_version_match("1.2.0", ">=1.2"))
        self.assertFalse(ps.DepsManifest.is_version_match(None, ">=3"))
        # "=" 是精确匹配：6.8.3.1 不算满足 6.8.3
        self.assertFalse(ps.DepsManifest.is_version_match("6.8.3.1", "=6.8.3"))


class ArtifactTest(unittest.TestCase):
    def test_asset_rel_shapes(self):
        py = {"os": "linux", "arch": "x86_64", "version": "3.12.12+20251014", "file": "cpython.tar.zst"}
        self.assertEqual(ps.DepsManifest.build_asset_rel("python", py), "20251014/cpython.tar.zst")
        ninja = {"os": "windows", "arch": "x86_64", "version": "1.12.1"}
        self.assertIn("v1.12.1/ninja-win.zip", ps.DepsManifest.build_asset_rel("ninja", ninja))
        rust = {"os": "linux", "arch": "aarch64", "version": "1.29.0"}
        self.assertEqual(
            ps.DepsManifest.build_asset_rel("rust", rust), "archive/1.29.0/aarch64-unknown-linux-gnu/rustup-init"
        )

    def test_unknown_tool_rejected(self):
        with self.assertRaises(RuntimeError):
            ps.DepsManifest.build_asset_rel("gcc", {"os": "linux", "arch": "x86_64", "version": "1"})

    def test_entry_artifact_by_platform(self):
        e = {
            "artifacts": [
                {"os": "linux", "arch": "x86_64", "version": "1", "sha256": "a"},
                {"os": "windows", "arch": "x86_64", "version": "1", "sha256": "b"},
            ]
        }
        self.assertEqual(ps.DepsManifest.get_entry_artifact("x", e, "windows", "x86_64")["sha256"], "b")
        with self.assertRaises(RuntimeError):
            ps.DepsManifest.get_entry_artifact("x", e, "linux", "aarch64")

    def test_entry_artifacts_requires_hash(self):
        with self.assertRaises(RuntimeError):
            ps.DepsManifest.get_entry_artifacts("x", {"artifacts": [{"os": "linux", "arch": "x86_64", "version": "1"}]})


class ExtractZipTest(unittest.TestCase):
    def test_zip_slip_skipped(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            z = tmp / "evil.zip"
            with zipfile.ZipFile(z, "w") as f:
                f.writestr("ok.txt", "fine")
                f.writestr("../escaped.txt", "nope")
            dst = tmp / "out"
            ps.Utils.extract_zip(z, dst)
            self.assertTrue((dst / "ok.txt").is_file())
            self.assertFalse((tmp / "escaped.txt").exists())


class VersionsTest(unittest.TestCase):
    def test_only_pinned_exported(self):
        vals = ps.DepsManifest.get_exact_versions()
        self.assertEqual(vals["qt"], "6.8.3")
        self.assertEqual(vals["cmake"], "3.31.6")
        self.assertEqual(vals["rust"], "1.93.0")
        # 下限语义的组件不进 CI 导出
        self.assertNotIn("ninja", vals)
        self.assertNotIn("python", vals)

    def test_app_version_from_versions_env(self):
        self.assertRegex(ps.DepsManifest.get_app_version(), r"^\d+\.\d+\.\d+")


class LazyLoadTest(unittest.TestCase):
    def test_help_works_without_manifest(self):
        # 真源缺失时 --help 必须能跑（argparse 不能被模块级加载拖死）
        tc_path = ps.REPO.toolchain_json
        self.assertTrue(tc_path.is_file())
        import subprocess

        r = subprocess.run(
            [sys.executable, str(SETUP / "setup.py"), "--help"], capture_output=True, text=True, timeout=30
        )
        self.assertEqual(r.returncode, 0)


class CcacheConfTest(unittest.TestCase):
    """ccache.conf 平台化模板与迁移规则（IL2L1I：depend_mode 不得无条件下发 MSVC）。"""

    def setUp(self):
        # write_conf 经 EnvPathLayout 读 CCACHE_DIR；钉到临时目录，不碰用户真实缓存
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
        layout = ps.EnvPathLayout(Path(tempfile.gettempdir()))
        return layout.ccache_conf_dir / "ccache.conf"

    def test_conf_body_posix_keeps_depend_mode_true(self):
        body = ps.CcacheTool.conf_body(False)
        self.assertIn("depend_mode = true", body)
        self.assertNotIn("depend_mode = false", body)

    def test_conf_body_windows_disables_depend_mode(self):
        body = ps.CcacheTool.conf_body(True)
        self.assertIn("depend_mode = false", body)
        self.assertNotIn("depend_mode = true", body)

    def test_windows_template_disables_depend_mode(self):
        # IL2L1I 核心断言：MSVC 下模板必须显式关掉 depend_mode
        conf = ps.CcacheTool.write_conf(Path(tempfile.gettempdir()), is_windows=True)
        text = conf.read_text(encoding="utf-8")
        self.assertIn("depend_mode = false", text)
        self.assertNotIn("depend_mode = true", text)

    def test_posix_template_keeps_depend_mode_true(self):
        conf = ps.CcacheTool.write_conf(Path(tempfile.gettempdir()), is_windows=False)
        text = conf.read_text(encoding="utf-8")
        self.assertIn("depend_mode = true", text)

    def test_legacy_template_is_migrated_on_windows(self):
        # 旧模板产物 ≠ 手工定制：必须自动迁移到平台化新模板，否则老机器永不升级
        conf = self._conf_path()
        conf.parent.mkdir(parents=True, exist_ok=True)
        conf.write_text(ps.CcacheTool.CONF_BODY_LEGACY, encoding="utf-8")
        ps.CcacheTool.write_conf(Path(tempfile.gettempdir()), is_windows=True)
        text = conf.read_text(encoding="utf-8")
        self.assertIn("depend_mode = false", text)
        self.assertNotIn("depend_mode = true", text)

    def test_custom_conf_is_preserved(self):
        # 与两代模板都不同 → 手工定制，保留不动（既有保护语义）
        conf = self._conf_path()
        conf.parent.mkdir(parents=True, exist_ok=True)
        conf.write_text("max_size = 99G\n", encoding="utf-8")
        ps.CcacheTool.write_conf(Path(tempfile.gettempdir()), is_windows=True)
        self.assertEqual(conf.read_text(encoding="utf-8"), "max_size = 99G\n")

    def test_idempotent_write(self):
        # 与目标模板一致 → 不动（重复执行幂等）
        conf = ps.CcacheTool.write_conf(Path(tempfile.gettempdir()), is_windows=False)
        before = conf.read_text(encoding="utf-8")
        ps.CcacheTool.write_conf(Path(tempfile.gettempdir()), is_windows=False)
        self.assertEqual(conf.read_text(encoding="utf-8"), before)


class RequirementsParseTest(unittest.TestCase):
    """requirements 是 pip 包版本唯一源：只认钉死行，注释与下限行不进表。"""

    def test_pinned_lines_collected(self):
        pins = ps.PythonTool.parse_requirements("clang-tidy==23.1.6\nshellcheck-py==0.11.0.1\n")
        self.assertEqual(pins, {"clang-tidy": "23.1.6", "shellcheck-py": "0.11.0.1"})

    def test_comments_and_blanks_skipped(self):
        text = "# 注释行\n\n   \naqtinstall==3.3.0  # 行尾注释\n"
        self.assertEqual(ps.PythonTool.parse_requirements(text), {"aqtinstall": "3.3.0"})

    def test_non_pinned_lines_ignored(self):
        # 下限与无约束行没有确切版本，比对不了，不收
        text = "numpy>=1.26\nruff\n"
        self.assertEqual(ps.PythonTool.parse_requirements(text), {})

    def test_hyphen_and_underscore_are_same_package(self):
        # requirements 写 shellcheck-py，pip list 回落 shellcheck_py，不归一永远报缺
        self.assertEqual(ps.PythonTool._package_key("shellcheck-py"), ps.PythonTool._package_key("shellcheck_py"))
        self.assertEqual(ps.PythonTool._package_key("Shellcheck.Py"), "shellcheck-py")

    def test_repo_requirements_pins_visible(self):
        # 仓库里真实那份必须解析出条目：钉死值写错（如空格、等号）会让体检全表落空
        tool = ps.PythonTool(ps.DepsManifest(), ps.EnvPathLayout.get_default_root())
        pins = tool.get_requirements_pins()
        self.assertIn("clang-tidy", pins)
        self.assertIn("clang-format", pins)


if __name__ == "__main__":
    unittest.main()
