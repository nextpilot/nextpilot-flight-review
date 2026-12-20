"""``psc build`` 一级命令 —— 构建参数与执行的真源，``get_python -m build`` 也调这里。

构建配置矩阵在 ``configs.py``，执行在 ``engine.py``；本文件只放命令类与它的参数定义，
与 codegen / pack 各域的 ``commands.py`` 同一个住法。
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

# tools/ 进 sys.path：命令模板在 runtime 底座里，脚本方式直跑也能 import。
if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from runtime.build import BuildBase  # noqa: E402

from .configs import CONFIGS, get, names  # noqa: E402
from .engine import run_config  # noqa: E402


def build_parser(prog: str | None = None) -> argparse.ArgumentParser:
    """构建的参数定义 —— ``psc build`` 与 ``get_python -m build`` 共用这一份。"""
    parser = argparse.ArgumentParser(prog=prog, description="本地统一构建入口（configure → build → ctest）")
    parser.add_argument(
        "--config",
        default=None,
        choices=names(),
        help="构建配置，默认 release",
    )
    parser.add_argument("--list", action="store_true", help="列出所有配置")
    parser.add_argument("--no-tests", action="store_true", help="只 configure + build，不跑 ctest")
    parser.add_argument("--root", type=Path, default=Path.cwd(), help="仓库根，默认当前目录")
    return parser


def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)

    if args.list:
        for cfg in CONFIGS.values():
            print(f"  {cfg.name:<12}{cfg.note}")
        return 0

    root = args.root.expanduser().resolve()
    return run_config(root, get(args.config), tests=not args.no_tests)


class Build(BuildBase):
    """``psc build``：本地统一构建入口。"""

    name = "build"
    summary = "构建：按配置 configure → build → ctest"

    def parser(self, prog: str | None = None) -> argparse.ArgumentParser:
        return build_parser(prog)

    def perform(self, argv: list[str], repo_root: Path) -> int:
        return main(argv)
