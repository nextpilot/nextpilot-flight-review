"""工具链体检（原 setup.py check；check 留给门禁） —— psc 一级命令门面，转调 tools/setup/setup.py。"""

from __future__ import annotations

from pathlib import Path

from .common import run_setup

NAME = "doctor"
SUMMARY = "工具链体检：实测 / 要求 / 来源 / 落点 / 修法"
USAGE = "psc doctor [组件] [--json]"
DETAIL = (
    "体检当前工具链（原 setup.py check）。不给组件=全查；--json 机器可读。\n"
    "注意：门禁体检请用 ``psc check``，本命令只查工具链安装状态。"
)
FLAGS = ("--json", "--root")


def run(argv: list[str], repo_root: Path) -> int:
    return run_setup("check", argv, repo_root)
