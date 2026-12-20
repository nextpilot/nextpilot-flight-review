"""runtime.log 的单测：颜色决策（CI 无色 / FORCE_COLOR 覆盖）+ 级别分流。

纯 stdlib unittest。用 contextlib 重定向 + 环境变量补丁验证，不碰真实终端。
"""

from __future__ import annotations

import io
import logging
import sys
import unittest
from pathlib import Path
from typing import cast
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))

import runtime.log as runtime_log  # noqa: E402
from runtime.log import detect_env, get_logger, is_ci, is_color_enabled  # noqa: E402


class EnvDetectionTest(unittest.TestCase):
    def test_github_ci(self):
        with patch.dict("os.environ", {"GITHUB_ACTIONS": "true"}, clear=True):
            self.assertEqual(detect_env(), runtime_log.ENV_GITHUB)
            self.assertTrue(is_ci())

    def test_gitee_ci(self):
        with patch.dict("os.environ", {"GITEE_WORKFLOW_RUN_ID": "123"}, clear=True):
            self.assertEqual(detect_env(), runtime_log.ENV_GITEE)
            self.assertTrue(is_ci())

    def test_generic_ci(self):
        with patch.dict("os.environ", {"CI": "true"}, clear=True):
            self.assertEqual(detect_env(), runtime_log.ENV_GENERIC_CI)
            self.assertTrue(is_ci())

    def test_dev(self):
        with patch.dict("os.environ", {}, clear=True):
            self.assertEqual(detect_env(), runtime_log.ENV_DEV)
            self.assertFalse(is_ci())

    def test_github_wins_over_generic_ci(self):
        # 本仓库 GitHub 镜像跑 CI，GitHub 判定须优先于通用 CI。
        with patch.dict("os.environ", {"GITHUB_ACTIONS": "true", "CI": "true"}, clear=True):
            self.assertEqual(detect_env(), runtime_log.ENV_GITHUB)


class ColorDecisionTest(unittest.TestCase):
    def test_no_color_wins(self):
        with patch.dict("os.environ", {"NO_COLOR": "1", "FORCE_COLOR": "1"}, clear=True):
            self.assertFalse(is_color_enabled())

    def test_force_color_overrides_ci(self):
        with patch.dict("os.environ", {"FORCE_COLOR": "1", "CI": "true"}, clear=True):
            self.assertTrue(is_color_enabled())

    def test_ci_disables_color(self):
        for key in ("GITHUB_ACTIONS", "CI", "GITHUB_ENV", "GITEE_WORKFLOW_RUN_ID"):
            with self.subTest(key=key), patch.dict("os.environ", {key: "true"}, clear=True):
                self.assertFalse(is_color_enabled())

    def test_tty_required(self):
        # 非 CI、无覆盖时，非 TTY（stdout/stderr 被重定向）应为无色。
        with patch.dict("os.environ", {}, clear=True), patch("sys.stdout.isatty", return_value=False):
            self.assertFalse(is_color_enabled())


class StreamRoutingTest(unittest.TestCase):
    def _logger_with_streams(self, name: str, out: io.StringIO, err: io.StringIO):
        log = get_logger(name)
        # 构造时 handler 顺序固定：[0]=stdout(INFO/OK)，[1]=stderr(WARN/ERROR)。
        # 单测把流重绑到捕获对象，验证分级分流。
        cast(logging.StreamHandler, log._log.handlers[0]).setStream(out)  # noqa: SLF001
        cast(logging.StreamHandler, log._log.handlers[1]).setStream(err)  # noqa: SLF001
        return log

    def test_info_and_ok_to_stdout_error_to_stderr(self):
        out, err = io.StringIO(), io.StringIO()
        with patch.dict("os.environ", {"CI": "true"}, clear=True):
            log = self._logger_with_streams("route_a", out, err)
            log.info("信息")
            log.ok("成功")
            log.warn("注意")
            log.error("出错")
        self.assertIn("[psc] 信息", out.getvalue())
        self.assertIn("[psc] ✓ 成功", out.getvalue())
        self.assertIn("[psc] ! 注意", err.getvalue())
        self.assertIn("[psc] ✗ 出错", err.getvalue())

    def test_no_ansi_in_ci(self):
        out, err = io.StringIO(), io.StringIO()
        with patch.dict("os.environ", {"CI": "true"}, clear=True):
            log = self._logger_with_streams("route_b", out, err)
            log.ok("成功")
            log.error("出错")
        self.assertNotIn("\033[", out.getvalue())
        self.assertNotIn("\033[", err.getvalue())

    def test_force_color_emits_ansi(self):
        out, err = io.StringIO(), io.StringIO()
        with patch.dict("os.environ", {"FORCE_COLOR": "1"}, clear=True):
            log = self._logger_with_streams("route_c", out, err)
            log.ok("成功")
            log.error("出错")
        self.assertIn("\033[32m", out.getvalue())
        self.assertIn("\033[31m", err.getvalue())


if __name__ == "__main__":
    unittest.main()
