"""统一输出层 —— 标准库 logging，终端彩色、CI 自动无色，前缀可指定。

- 有记录：走 logging（分级 + 前缀），不裸 print；只到 stdout/stderr，CI 日志可直接捕获。
  INFO → stdout，WARNING/ERROR → stderr。
- 有颜色：仅在交互终端启用 ANSI 颜色。CI（GitHub Actions / Gitee / 通用 CI 环境变量）
  或非 TTY（管道、日志重定向）自动无色——GitHub 日志里 ANSI 码会以 ``^[[31m`` 形式
  出现在文本中，必须关掉。``NO_COLOR`` / ``FORCE_COLOR`` 可覆盖。
- 零依赖：只用 stdlib。

颜色优先级（先命中先生效）：
    NO_COLOR 非空        → 强制无色（https://no-color.org 约定）
    FORCE_COLOR 非空     → 强制彩色
    GITHUB_ACTIONS / CI / GITHUB_ENV / GITEE_* → 无色
    stdout/stderr 非 TTY → 无色；均为 TTY → 彩色
"""

from __future__ import annotations

import contextlib
import logging
import os
import sys
from typing import IO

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

# 运行环境标识（供各命令感知自己跑在哪，也供日志标注）。
ENV_GITHUB = "github-ci"
ENV_GITEE = "gitee-ci"
ENV_GENERIC_CI = "ci"
ENV_DEV = "dev"

# 判定用的环境变量，按优先级从专到泛（先命中先生效）。
_GITHUB_ENV = ("GITHUB_ACTIONS", "GITHUB_ENV")
_GITEE_ENV = ("GITEE_WORKFLOW_RUN_ID", "GITEE")
_GENERIC_CI_ENV = ("CI", "TF_BUILD", "JENKINS_URL", "BUILD_NUMBER", "TEAMCITY_VERSION")


def detect_env() -> str:
    """识别当前运行环境：github-ci / gitee-ci / ci / dev。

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


def is_color_enabled() -> bool:
    """是否启用颜色：CI / 非 TTY 一律关，NO_COLOR / FORCE_COLOR 可覆盖。"""
    if os.environ.get("NO_COLOR"):
        return False
    if os.environ.get("FORCE_COLOR"):
        return True
    if is_ci():
        return False  # GitHub 日志里 ANSI 码以 ^[[31m 形式出现，必须关。
    return sys.stdout.isatty() and sys.stderr.isatty()


def make_streams_write_safely() -> None:
    """让标准流不因终端代码页而崩：重定向一律 UTF-8，真控制台只放宽 errors。

    Windows 的 stdout 默认是 ANSI 代码页（cp1252 / cp936），而本仓库的输出带中文
    和 ``✓`` / ``✗``：直接 ``write`` 就抛 UnicodeEncodeError，``psc --help`` 在
    GitHub 的 windows-2022 上因此变成退出码 1（实测 run 50688792697；Linux 侧
    locale 是 UTF-8，所以一直没暴露）。CI 日志与重定向文件按 UTF-8 收，故非 TTY
    切 UTF-8；真控制台保留系统代码页、只把编不出的字符降级成 ``?``，不为了几个
    符号把整屏中文搞成乱码。

    这是输出层自己的事，别的模块不要各自兜底；import 本模块即生效（psc 门面、
    单文件直跑、检查器都先经过这里才写第一行）。
    """
    for stream in (sys.stdout, sys.stderr):
        reconfigure = getattr(stream, "reconfigure", None)
        if reconfigure is None:
            continue
        try:
            if stream.isatty():
                reconfigure(errors="replace")
            else:
                reconfigure(encoding="utf-8", errors="replace")
        except (OSError, ValueError):
            continue


make_streams_write_safely()


class _ColorFormatter(logging.Formatter):
    def __init__(self, prefix: str) -> None:
        super().__init__()
        self._prefix = prefix

    def format(self, record: logging.LogRecord) -> str:
        message = record.getMessage()
        kind = record.levelname
        mark = _MARKS.get(kind, "")
        head = f"{self._prefix} {mark} " if mark else f"{self._prefix} "
        color = _COLORS.get(kind, "") if is_color_enabled() else ""
        return f"{color}{head}{message}{_RESET if color else ''}"


class Logger:
    """语义日志器：ok/info/warn/error，按级别自动分流到 stderr。"""

    def __init__(self, name: str, prefix: str = "psc") -> None:
        self._log = logging.getLogger(f"{prefix}.{name}")
        self._log.setLevel(logging.INFO)
        self._log.propagate = False
        if not self._log.handlers:
            fmt = _ColorFormatter(f"[{prefix}]")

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
        """原样输出（help / 版本正文，不加前缀、不加颜色）。

        仍是「记录」：走 stdout 标准流、可被 CI 捕获；只是绕过 formatter 的多行
        前缀，保证 help 正文每行干净。
        """
        sys.stdout.write(message if message.endswith("\n") else message + "\n")

    @contextlib.contextmanager
    def redirect(self, stream: IO[str]):
        """临时把本记录器整条输出改到 stream，退出时复原。

        setup 的 prepare 要往 stdout 打 JSON，日志必须先让到 stderr；用上下文管理器
        而不是在 main 里直接改全局，退出后其它命令的日志仍回 stdout。
        """
        handlers = [h for h in self._log.handlers if isinstance(h, logging.StreamHandler)]
        saved = [handler.stream for handler in handlers]
        for handler in handlers:
            handler.stream = stream
        try:
            yield
        finally:
            for handler, original in zip(handlers, saved, strict=True):
                handler.stream = original


def get_logger(name: str = "cli", prefix: str = "psc") -> Logger:
    return Logger(name, prefix)


#: setup 域的进程级记录器：与 ``psc`` 前缀分开，日志一眼看得出是工具链内核在说话。
_SETUP = get_logger("setup", "ps-setup")


def info(message: str) -> None:
    _SETUP.info(message)


def ok(message: str) -> None:
    _SETUP.ok(message)


def warn(message: str) -> None:
    _SETUP.warn(message)


def error(message: str) -> None:
    _SETUP.error(message)


def raw(message: str) -> None:
    _SETUP.raw(message)


def redirect(stream: IO[str]):
    """把 setup 日志临时改到 stream（见 ``Logger.redirect``）。"""
    return _SETUP.redirect(stream)
