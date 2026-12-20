"""Phase 2：ci 协议 + 注册表 + 守卫的单元测试。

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
sys.path.insert(0, str(CI))

from ci_protocol import result_from_exit  # noqa: E402
from ci_registry import discover, for_stage, issues  # noqa: E402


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
        metas = discover(CI)
        names = {m.file for m in metas}
        self.assertIn("check-doc-links.py", names)
        self.assertIn("check-ci-registry.py", names)
        # 调度器自身 / 公共运行时 / 产品探测工具不进集合。
        self.assertNotIn("preflightcheck.py", names)
        self.assertNotIn("check_runtime.py", names)
        self.assertNotIn("check-product-bins.py", names)

    def test_real_repo_metadata_healthy(self):
        self.assertEqual(issues(discover(CI)), [])

    def test_categories_present(self):
        metas = {m.name: m for m in discover(CI)}
        self.assertEqual(metas["doc-links"].category, "guard")
        self.assertEqual(metas["format"].category, "format")
        self.assertEqual(metas["shell"].category, "shell")
        # 构建执行器 check-build 已迁出 tools/build/；ci 里 build 类由依赖守卫 occupy。
        self.assertEqual(metas["build-deps"].category, "build")
        self.assertEqual(metas["clang-tidy"].category, "analyze")

    def test_for_stage_filters(self):
        metas = discover(CI)
        ci_names = {m.name for m in for_stage(metas, "ci")}
        self.assertIn("build-deps", ci_names)  # 依赖守卫只跑 ci；构建执行器在 tools/build/
        push_names = {m.name for m in for_stage(metas, "push")}
        self.assertNotIn("build-deps", push_names)

    def test_issues_catches_bad_category(self):
        with tempfile.TemporaryDirectory() as tmp:
            d = Path(tmp)
            (d / "check-bad.py").write_text(
                'CATEGORY = "bogus"\nSTAGES = ("ci",)\nDESCRIPTION = "x"\n',
                encoding="utf-8",
            )
            problems = issues(discover(d))
            self.assertTrue(any("CATEGORY" in p for p in problems))

    def test_issues_catches_missing_metadata(self):
        with tempfile.TemporaryDirectory() as tmp:
            d = Path(tmp)
            (d / "check-bare.py").write_text('STAGES = ("ci",)\n', encoding="utf-8")
            problems = issues(discover(d))
            self.assertTrue(any("CATEGORY" in p for p in problems))
            self.assertTrue(any("DESCRIPTION" in p for p in problems))

    def test_action_map(self):
        with tempfile.TemporaryDirectory() as tmp:
            d = Path(tmp)
            (d / "check-fmt.py").write_text(
                'CATEGORY = "format"\nDESCRIPTION = "x"\nSTAGES = {"commit": "write", "push": "check"}\n',
                encoding="utf-8",
            )
            meta = discover(d)[0]
            self.assertEqual(meta.action_for("commit"), "write")
            self.assertEqual(meta.action_for("push"), "check")
            self.assertEqual(meta.action_for("ci"), "check")  # fallback


if __name__ == "__main__":
    unittest.main()
