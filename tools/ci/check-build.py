#!/usr/bin/env python3
"""ci 阶段：全量 Release / Debug + 工作台最小闭包（Debug）configure + build + ctest。"""

from __future__ import annotations

import argparse
import os
import shutil
from pathlib import Path

from check_runtime import add_common_args, context, run

CATEGORY = "build"
DESCRIPTION = "全量 Release/Debug + 工作台最小闭包 configure + build + ctest"
STAGES = ("ci",)


def jobs() -> str:
    return os.environ.get("PS_JOBS") or str(os.cpu_count() or 4)


def cmake_args(root: Path, cfg: str, build_type: str | None = None) -> list[str]:
    """cfg 决定构建目录名，build_type 决定 CMAKE_BUILD_TYPE（默认同 cfg）。"""
    directory = f"build/preflight-{cfg}"
    build_type = build_type or cfg
    if os.name == "nt" and not shutil.which("cl"):
        return [str(root), "-B", directory, "-G", "Visual Studio 17 2022", "-A", "x64"]
    return [str(root), "-B", directory, "-G", "Ninja", f"-DCMAKE_BUILD_TYPE={build_type}"]


def build_args(cfg: str, config: str | None = None) -> list[str]:
    directory = f"build/preflight-{cfg}"
    config = config or cfg
    if os.name == "nt" and not shutil.which("cl"):
        return ["--build", directory, "--config", config, "--", f"-j{jobs()}"]
    return ["--build", directory, "-j", jobs()]


def ctest_args(cfg: str, config: str | None = None) -> list[str]:
    directory = f"build/preflight-{cfg}"
    config = config or cfg
    if os.name == "nt" and not shutil.which("cl"):
        return ["--test-dir", directory, "-C", config, "-j", jobs(), "--output-on-failure"]
    return ["--test-dir", directory, "-j", jobs(), "--output-on-failure"]


def main() -> int:
    parser = argparse.ArgumentParser(add_help=True)
    add_common_args(parser)
    args = parser.parse_args()
    ctx = context(args)

    tmp = Path(os.environ.get("PS_TMPDIR") or os.environ.get("TMPDIR") or "/tmp")

    # 构建矩阵：全量 Release/Debug + 工作台最小闭包（Debug）。工作台模式单列一个构建轴，
    # 否则该模式的编译断裂与测试回归都不会暴露。
    # 每项：(目录后缀, CMAKE_BUILD_TYPE, 额外 cmake 参数)。
    matrix: tuple[tuple[str, str, list[str]], ...] = (
        ("Release", "Release", []),
        ("Debug", "Debug", []),
        ("wb", "Debug", ["-DPS_WORKBENCH_ONLY=ON"]),
    )
    for suffix, build_type, extra in matrix:
        if (
            run(
                ["cmake", *cmake_args(ctx.root, suffix, build_type), *extra, "-DPS_BUILD_TESTS=ON"],
                root=ctx.root,
                log=tmp / f"preflight-{suffix}-cmake.log",
            ).returncode
            != 0
        ):
            print(f"{suffix} configure 失败")
            return 1
        if (
            run(
                ["cmake", *build_args(suffix, build_type)],
                root=ctx.root,
                log=tmp / f"preflight-{suffix}-build.log",
            ).returncode
            != 0
        ):
            print(f"{suffix} build 失败")
            return 1
        if (
            run(["ctest", *ctest_args(suffix)], root=ctx.root, log=tmp / f"preflight-{suffix}-ctest.log").returncode
            != 0
        ):
            print(f"{suffix} ctest 红")
            return 1
    print("Release / Debug / 工作台构建与 ctest 全绿")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
