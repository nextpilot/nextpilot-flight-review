"""检查器模板：结果协议 + 注册表发现 + 撇下未注册脚本的单元测试。

纯 stdlib unittest，随 tools/tests 一起被 build-and-test.yml 的
`python -m unittest discover -s tools/tests` 收走。
"""

from __future__ import annotations

import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CI = ROOT / "tools" / "ci"
sys.path.insert(0, str(ROOT / "tools"))

from runtime.checker import discover, find_issues, find_orphans, for_stage, result_from_exit  # noqa: E402


def metas_of(directory: Path):
    """只取发现结果里的检查器表（加载失败清单另有断言）。"""
    return discover(directory)[0]


class ProtocolTest(unittest.TestCase):
    def test_exit_mapping(self):
        self.assertTrue(result_from_exit(0).passed)
        self.assertTrue(result_from_exit(2).skipped)
        self.assertTrue(result_from_exit(3).failed)
        self.assertTrue(result_from_exit(1).failed)
        self.assertTrue(result_from_exit(124).failed)  # 超时
        self.assertTrue(result_from_exit(127).failed)  # 缺命令

    def test_result_message_carries(self):
        r = result_from_exit(0, message="ok")
        self.assertEqual(r.message, "ok")
        self.assertEqual(r.status, "pass")


class RegistryTest(unittest.TestCase):
    def test_discover_real_checkers(self):
        names = {m.file for m in metas_of(CI)}
        self.assertIn("check-doc-links.py", names)
        self.assertIn("check-ci-registry.py", names)
        # ci/ 里每个 check-*.py 都是检查器，没有"只在盘上、不在表里"的脚本。
        self.assertEqual(names, {path.name for path in CI.glob("check-*.py")})

    def test_real_repo_metadata_healthy(self):
        self.assertEqual(find_issues(metas_of(CI)), [])
        self.assertEqual(find_orphans(CI), [])

    def test_categories_present(self):
        metas = {m.name: m for m in metas_of(CI)}
        self.assertEqual(metas["doc-links"].category, "guard")
        self.assertEqual(metas["format"].category, "format")
        self.assertEqual(metas["shell"].category, "shell")
        # 构建执行器 check-build 已迁出 tools/build/；ci 里 build 类由依赖守卫 occupy。
        self.assertEqual(metas["build-deps"].category, "build")
        self.assertEqual(metas["clang-tidy"].category, "analyze")

    def test_for_stage_filters(self):
        metas = metas_of(CI)
        ci_names = {m.name for m in for_stage(metas, "ci")}
        self.assertIn("build-deps", ci_names)  # 依赖守卫只跑 ci；构建执行器在 tools/build/
        push_names = {m.name for m in for_stage(metas, "push")}
        self.assertNotIn("build-deps", push_names)

    def test_load_problem_reported(self):
        # import 不起来的检查器要在发现结果里报出来，而不是静默从表里消失。
        with tempfile.TemporaryDirectory() as tmp:
            d = Path(tmp)
            (d / "check-broken.py").write_text("class Broken(CheckerBase:\n", encoding="utf-8")
            found, problems = discover(d)
            self.assertEqual(found, [])
            self.assertEqual([p.path.name for p in problems], ["check-broken.py"])

    def test_issues_catches_bad_category(self):
        with tempfile.TemporaryDirectory() as tmp:
            d = Path(tmp)
            (d / "check-bad.py").write_text(
                "from runtime.checker import CheckerBase\n"
                "\n"
                "\n"
                "class Bad(CheckerBase):\n"
                '    name = "bad"\n'
                '    category = "bogus"\n'
                '    stages = ("ci",)\n'
                '    description = "x"\n',
                encoding="utf-8",
            )
            problems = find_issues(metas_of(d))
            self.assertTrue(any("category" in p for p in problems), problems)

    def test_orphans_catches_class_without_name(self):
        # 想当检查器但没声明 name 的类不会被注册：布局上看得见，就得报出来。
        with tempfile.TemporaryDirectory() as tmp:
            d = Path(tmp)
            (d / "check-bare.py").write_text(
                'from runtime.checker import CheckerBase\n\n\nclass Bare(CheckerBase):\n    stages = ("ci",)\n',
                encoding="utf-8",
            )
            metas_of(d)
            self.assertIn("check-bare.py", find_orphans(d))

    def test_issues_catches_missing_metadata(self):
        with tempfile.TemporaryDirectory() as tmp:
            d = Path(tmp)
            (d / "check-sparse.py").write_text(
                "from runtime.checker import CheckerBase\n"
                "\n"
                "\n"
                "class Sparse(CheckerBase):\n"
                '    name = "sparse"\n'
                '    stages = ("ci",)\n',
                encoding="utf-8",
            )
            problems = find_issues(metas_of(d))
            self.assertTrue(any("description" in p for p in problems), problems)

    def test_action_map(self):
        with tempfile.TemporaryDirectory() as tmp:
            d = Path(tmp)
            (d / "check-fmt.py").write_text(
                "from runtime.checker import CheckerBase\n"
                "\n"
                "\n"
                "class Fmt(CheckerBase):\n"
                '    name = "fmt"\n'
                '    category = "format"\n'
                '    description = "x"\n'
                '    stages = {"commit": "write", "push": "check"}\n',
                encoding="utf-8",
            )
            meta = metas_of(d)[0]
            self.assertEqual(meta.get_action_for("commit"), "write")
            self.assertEqual(meta.get_action_for("push"), "check")
            self.assertEqual(meta.get_action_for("ci"), "check")  # fallback


if __name__ == "__main__":
    unittest.main()
