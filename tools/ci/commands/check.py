"""门禁命令 —— 本域的阶段门禁入口，与 ``python -m ci`` 是同一份实现。"""

from __future__ import annotations

from pathlib import Path

NAME = "check"
SUMMARY = "门禁：按阶段跑静态守卫 / 格式 / 构建检查"
USAGE = "psc check [--stage push|ci] [--scope 文件…] [--only 检查器名…] [-- 检查器参数…]"
DETAIL = (
    "跑 preflight 门禁（原 preflightcheck.py）。默认全阶段；\n"
    "--stage push 推前快检，--stage ci 全量；--scope 限定改动文件；\n"
    "--only 只跑指定检查器（全名 check-xxx 或短名 xxx，可多次）；\n"
    "单跑时 -- 之后的参数原样透传给该检查器，与直调它等价。"
)
FLAGS = ("--stage push|ci", "--scope 文件…", "--only 检查器名…", "-- 检查器参数…")


def run(argv: list[str], repo_root: Path) -> int:
    from ..preflightcheck import run as ci_run

    return int(ci_run(argv))
