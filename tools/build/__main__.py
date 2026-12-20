"""``python3 -m build`` 独立入口 —— 与 ``psc build`` 共用 engine 真源。"""

from __future__ import annotations

import argparse
from pathlib import Path

from .configs import names
from .engine import run_config


def build_parser(prog: str | None = None) -> argparse.ArgumentParser:
    """构建的参数定义 —— ``psc build`` 与 ``python -m build`` 共用这一份。"""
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
        from .configs import CONFIGS

        for cfg in CONFIGS.values():
            print(f"  {cfg.name:<12}{cfg.note}")
        return 0

    from .configs import get

    root = args.root.expanduser().resolve()
    return run_config(root, get(args.config), tests=not args.no_tests)


if __name__ == "__main__":
    raise SystemExit(main())
