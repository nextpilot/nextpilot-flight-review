"""check-workflow-outputs.py 的回归集：输出契约与重复键两件事都不能静默。

这里测的都是静态文本判定，不碰真实 workflow：
    python3 -m unittest discover -s tools/tests -p 'test_*.py'
"""

from __future__ import annotations

import contextlib
import importlib.util
import io
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

TOOLS = Path(__file__).resolve().parent.parent
CI = TOOLS / "ci"
sys.path.insert(0, str(CI))


def load_module(name: str, filename: str):
    """文件名带连字符，常规 import 不行；按路径载入。"""
    spec = importlib.util.spec_from_file_location(name, CI / filename)
    assert spec and spec.loader
    mod = importlib.util.module_from_spec(spec)
    sys.modules[name] = mod
    spec.loader.exec_module(mod)
    return mod


cw = load_module("check_workflow_outputs", "check-workflow-outputs.py")

CLEAN = """\
name: ci
on: [push]
jobs:
  build:
    name: build
    runs-on: ubuntu-latest
    steps:
      - name: resolve
        id: base
        run: |
          echo "base=main" >> "$GITHUB_OUTPUT"
      - name: use
        run: git diff "${{ steps.base.outputs.base }}...HEAD"
"""


class CheckFileTest(unittest.TestCase):
    def check(self, text: str) -> list[str]:
        with tempfile.TemporaryDirectory() as d:
            p = Path(d) / "wf.yml"
            p.write_text(text, encoding="utf-8")
            return cw.check_file(p)

    def test_clean_passes(self):
        self.assertEqual(self.check(CLEAN), [])

    def test_unknown_output_key(self):
        bad = CLEAN.replace("steps.base.outputs.base", "steps.base.outputs.base_sha")
        problems = self.check(bad)
        self.assertEqual(len(problems), 1)
        self.assertIn("只写出过 base", problems[0])

    def test_unknown_step_id(self):
        bad = CLEAN.replace("steps.base.outputs.base", "steps.nope.outputs.base")
        problems = self.check(bad)
        self.assertEqual(len(problems), 1)
        self.assertIn("没有 id: nope 的 step", problems[0])

    def test_echo_without_redirect_is_not_a_write(self):
        bad = CLEAN.replace(' >> "$GITHUB_OUTPUT"', "")
        problems = self.check(bad)
        self.assertEqual(len(problems), 1)
        self.assertIn("只写出过", problems[0])

    def test_printf_style_write_is_recognized(self):
        text = CLEAN.replace(
            'echo "base=main" >> "$GITHUB_OUTPUT"',
            '''printf 'base=%s\\n' "$GITHUB_SHA" >> "$GITHUB_OUTPUT"''',
        )
        self.assertEqual(self.check(text), [])

    def test_duplicate_job_key(self):
        text = CLEAN.replace("    runs-on: ubuntu-latest", "    runs-on: ubuntu-latest\n    runs-on: ubuntu-24.04")
        problems = self.check(text)
        self.assertEqual(len(problems), 1)
        self.assertIn("键 'runs-on' 重复", problems[0])

    def test_same_key_in_two_jobs_is_fine(self):
        text = (
            CLEAN
            + """\
  lint:
    name: lint
    runs-on: ubuntu-latest
    steps:
      - name: noop
        run: "true"
"""
        )
        self.assertEqual(self.check(text), [])


class MainExitCodeTest(unittest.TestCase):
    def run_main(self, argv: list[str]) -> int:
        # 检查器会打印诊断清单；单测里吞掉，免得盖过 unittest 自己的输出
        with (
            mock.patch.object(sys, "argv", ["check-workflow-outputs.py", *argv]),
            contextlib.redirect_stdout(io.StringIO()),
            contextlib.redirect_stderr(io.StringIO()),
        ):
            return cw.main()

    def test_missing_path_returns_2(self):
        self.assertEqual(self.run_main(["/nonexistent/workflows"]), 2)

    def test_clean_file_returns_0(self):
        with tempfile.TemporaryDirectory() as d:
            p = Path(d) / "wf.yml"
            p.write_text(CLEAN, encoding="utf-8")
            self.assertEqual(self.run_main([str(p)]), 0)

    def test_broken_file_returns_1(self):
        with tempfile.TemporaryDirectory() as d:
            p = Path(d) / "wf.yml"
            p.write_text(CLEAN.replace("outputs.base", "outputs.missing"), encoding="utf-8")
            self.assertEqual(self.run_main([str(p)]), 1)


if __name__ == "__main__":
    unittest.main()
