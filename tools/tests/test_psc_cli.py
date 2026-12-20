"""psc 顶层 CLI 的单测：标准 argparse 子命令 + help 一处生成 + 参数透传保序。

不跑真实命令（handler 会装环境/编译），只测门面层：parser 结构、help 等价、
参数切片、未知命令拒绝。用 unittest.mock 替换 Command.handler 避免副作用。
"""

from __future__ import annotations

import contextlib
import dataclasses
import io
import sys
import unittest
from pathlib import Path
from unittest.mock import patch

TOOLS = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(TOOLS))

from psc import cli, registry  # noqa: E402


class SubcommandParserTest(unittest.TestCase):
    def test_uses_real_subparsers(self):
        # 命令识别走标准 argparse subparsers，不是扁平位置参数。
        sub_actions = [
            a
            for a in cli.build_parser()._actions  # noqa: SLF001 - 单测需探 parser 结构
            if type(a).__name__ == "_SubParsersAction"
        ]
        self.assertEqual(len(sub_actions), 1)
        choices = sub_actions[0].choices
        for name in ("install", "doctor", "check", "build", "gen", "pack"):
            self.assertIn(name, choices)

    def test_help_command_is_registered(self):
        sub_actions = [
            a
            for a in cli.build_parser()._actions  # noqa: SLF001
            if type(a).__name__ == "_SubParsersAction"
        ]
        self.assertIn("help", sub_actions[0].choices)

    def test_unknown_command_rejected(self):
        err = io.StringIO()
        with contextlib.redirect_stderr(err):
            with self.assertRaises(SystemExit) as ctx:
                cli.build_parser().parse_known_args(["bogus"])
        self.assertEqual(ctx.exception.code, 2)
        self.assertIn("invalid choice", err.getvalue())


class HelpIdentityTest(unittest.TestCase):
    def _run_cli(self, argv: list[str]) -> tuple[str, str, int]:
        out, err = io.StringIO(), io.StringIO()
        with (
            patch.dict("os.environ", {"CI": "true"}, clear=True),
            contextlib.redirect_stdout(out),
            contextlib.redirect_stderr(err),
        ):
            rc = cli.main(argv)
        return out.getvalue(), err.getvalue(), rc

    def test_cmd_dash_h_equals_help_cmd(self):
        h1, _, r1 = self._run_cli(["build", "-h"])
        h2, _, r2 = self._run_cli(["help", "build"])
        self.assertEqual(r1, 0)
        self.assertEqual(r2, 0)
        self.assertEqual(h1, h2)

    def test_no_command_prints_help(self):
        out, _, rc = self._run_cli([])
        self.assertEqual(rc, 0)
        self.assertIn("psc", out)
        self.assertIn("一级命令", out)


class PassthroughTest(unittest.TestCase):
    def _captured_handler(self):
        def fake(argv: list[str], root: Path) -> int:
            return 0

        return {}, fake

    def _run_with_fake(self, name: str, fake, argv: list[str]) -> tuple[dict, int]:
        seen: dict[str, object] = {}

        def wrapped(a: list[str], r: Path) -> int:
            seen["argv"] = a
            return fake(a, r)

        patched = dataclasses.replace(registry.COMMANDS[name], handler=wrapped)
        with (
            patch.dict(registry.COMMANDS, {name: patched}),
            patch.dict("os.environ", {"CI": "true"}, clear=True),
            contextlib.redirect_stdout(io.StringIO()),
            contextlib.redirect_stderr(io.StringIO()),
        ):
            rc = cli.main(argv)
        return seen, rc

    def test_flags_passthrough_in_order(self):
        # 下游以 - 开头的 flag 必须原样透传、顺序不变（REMAINDER 会截断，故靠 argv 切片）。
        seen, fake = self._captured_handler()
        captured, rc = self._run_with_fake("doctor", fake, ["doctor", "--json", "--root", "/tmp/x"])
        self.assertEqual(rc, 0)
        self.assertEqual(captured["argv"], ["--json", "--root", "/tmp/x"])

    def test_passthrough_with_equals_flag(self):
        seen, fake = self._captured_handler()
        captured, rc = self._run_with_fake("check", fake, ["check", "--stage=push", "--scope=all"])
        self.assertEqual(rc, 0)
        self.assertEqual(captured["argv"], ["--stage=push", "--scope=all"])


if __name__ == "__main__":
    unittest.main()
