"""build 命令 —— 本域的编译入口（单一真源 configs.py + engine.py）。"""

from __future__ import annotations

from pathlib import Path

NAME = "build"
SUMMARY = "本地统一编译入口（release / debug / clang / asan / workbench）"
USAGE = "psc build [--config release|debug|clang|asan|workbench]"
DETAIL = (
    "按配置跑 configure → build → ctest。配置是单一真源 tools/build/configs.py，\n"
    "与 CI build-and-test.yml 同名配置参数一一对应。--list 列全部配置。"
)
FLAGS = ("--config release|debug|clang|asan|workbench", "--list", "--no-tests", "--root")


def run(argv: list[str], repo_root: Path) -> int:
    from ..__main__ import main as build_main

    return int(build_main(argv))
