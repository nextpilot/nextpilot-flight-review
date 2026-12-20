"""psc 统一输出层 —— 基于标准库 logging，终端彩色、CI 自动无色。

设计：
- 有记录：走 logging（分级 + 统一 ``[psc]`` 前缀），不裸 print；输出只到
  stdout/stderr 标准流，CI 日志可直接捕获，不落盘、不污染工作区。
  级别分流：INFO → stdout，WARNING/ERROR → stderr。
- 有颜色：仅在交互终端启用 ANSI 颜色。CI（GitHub Actions / Gitee Go / 通用 CI
  环境变量）或非 TTY（管道、日志重定向）自动无色——GitHub 日志里 ANSI 码会以
  ``^[[31m`` 形式出现在文本中，必须关掉。``NO_COLOR`` / ``FORCE_COLOR`` 可覆盖。
- 零依赖：只用 stdlib，不引入 colorama 之类三方库。

颜色优先级（先命中先生效）：
    NO_COLOR 非空        → 强制无色（https://no-color.org 约定）
    FORCE_COLOR 非空     → 强制彩色
    GITHUB_ACTIONS / CI / GITHUB_ENV / GITEE_* → 无色
    stdout/stderr 非 TTY → 无色；均为 TTY → 彩色

用法：
    from .output import get_logger
    log = get_logger(__name__)
    log.info("普通信息")
    log.ok("成功")       # 绿色 ✓
    log.warn("注意")     # 黄色 !
    log.error("出问题了") # 红色 ✗（写 stderr）
"""

from __future__ import annotations

import logging
import os
import sys

_PREFIX = "[psc]"

_RESET = "\033[0m"
_COLORS = {
    "INFO": "",  # 普通信息不加码
    "OK": "\033[32m",  # 绿
    "WARNING": "\033[33m",  # 黄
    "ERROR": "\033[31m",  # 红
}
# 自定义级别 OK（介于 INFO 与 WARNING 之间偏信息侧），只用于成功提示。
OK_LEVEL = logging.INFO + 1
logging.addLevelName(OK_LEVEL, "OK")

_MARKS = {"INFO": "", "OK": "✓", "WARNING": "!", "ERROR": "✗"}

# 运行环境标识（供 psc 各命令感知自己跑在哪，也供日志标注）。
ENV_GITHUB = "github-ci"
ENV_GITEE = "gitee-ci"
ENV_GENERIC_CI = "ci"
ENV_DEV = "dev"

# 判定用的环境变量，按优先级从专到泛（先命中先生效）。
_GITHUB_ENV = ("GITHUB_ACTIONS", "GITHUB_ENV")
_GITEE_ENV = ("GITEE_WORKFLOW_RUN_ID", "GITEE")
_GENERIC_CI_ENV = ("CI", "TF_BUILD", "JENKINS_URL", "BUILD_NUMBER", "TEAMCITY_VERSION")


def detect_env() -> str:
    """识别 psc 当前运行环境：github-ci / gitee-ci / ci / dev。

    本仓库 GitHub 镜像跑 CI（Gitee 单向推代码过去），故 GitHub 判定优先于
    通用 CI。返回字符串常量而非布尔，便于日志标注和各命令分支处理。
    """
    if any(os.environ.get(key) for key in _GITHUB_ENV):
        return ENV_GITHUB
    if any(os.environ.get(key) for key in _GITEE_ENV):
        return ENV_GITEE
    if any(os.environ.get(key) for key in _GENERIC_CI_ENV):
        return ENV_GENERIC_CI
    return ENV_DEV


def is_ci() -> bool:
    """是否为任一 CI 环境（github / gitee / 通用）。"""
    return detect_env() != ENV_DEV


def use_color() -> bool:
    """是否启用颜色：CI / 非 TTY 一律关，NO_COLOR / FORCE_COLOR 可覆盖。"""
    if os.environ.get("NO_COLOR"):
        return False
    if os.environ.get("FORCE_COLOR"):
        return True
    if is_ci():
        return False  # GitHub 日志里 ANSI 码以 ^[[31m 形式出现，必须关。
    return sys.stdout.isatty() and sys.stderr.isatty()


class _ColorFormatter(logging.Formatter):
    def format(self, record: logging.LogRecord) -> str:
        message = record.getMessage()
        kind = record.levelname
        mark = _MARKS.get(kind, "")
        head = f"{_PREFIX} {mark} " if mark else f"{_PREFIX} "
        color = _COLORS.get(kind, "") if use_color() else ""
        return f"{color}{head}{message}{_RESET if color else ''}"


class PscLogger:
    """语义日志器：ok/info/warn/error，按级别自动分流到 stderr。"""

    def __init__(self, name: str) -> None:
        self._log = logging.getLogger(f"psc.{name}")
        self._log.setLevel(logging.INFO)
        self._log.propagate = False
        if not self._log.handlers:
            fmt = _ColorFormatter()

            out = logging.StreamHandler(stream=sys.stdout)
            out.setFormatter(fmt)
            out.addFilter(lambda r: r.levelno <= OK_LEVEL)

            err = logging.StreamHandler(stream=sys.stderr)
            err.setFormatter(fmt)
            err.addFilter(lambda r: r.levelno > OK_LEVEL)

            self._log.addHandler(out)
            self._log.addHandler(err)

    def info(self, message: str) -> None:
        self._log.info(message)

    def ok(self, message: str) -> None:
        self._log.log(OK_LEVEL, message)

    def warn(self, message: str) -> None:
        self._log.warning(message)

    def error(self, message: str) -> None:
        self._log.error(message)

    def raw(self, message: str) -> None:
        """原样输出（help / 版本正文，不加 [psc] 前缀、不加颜色）。

        仍是"记录"：走 stdout 标准流、可被 CI 捕获；只是绕过 formatter 的多行
        前缀，保证 help 正文每行干净。
        """
        sys.stdout.write(message if message.endswith("\n") else message + "\n")


def get_logger(name: str = "cli") -> PscLogger:
    return PscLogger(name)
