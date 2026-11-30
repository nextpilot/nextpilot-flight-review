#!/usr/bin/env python3
"""ci 阶段：Release / Debug configure + build + ctest。"""

from __future__ import annotations

import argparse
import os
import shutil
from pathlib import Path

from check_runtime import add_common_args, context, run

STAGES = ("ci",)


def jobs() -> str:
    return os.environ.get("PS_JOBS") or str(os.cpu_count() or 4)


def cmake_args(root: Path, cfg: str) -> list[str]:
    directory = f"build-preflight-{cfg}"
    if os.name == "nt" and not shutil.which("cl"):
        return [str(root), "-B", directory, "-G", "Visual Studio 17 2022", "-A", "x64"]
    return [str(root), "-B", directory, "-G", "Ninja", f"-DCMAKE_BUILD_TYPE={cfg}"]


def build_args(cfg: str) -> list[str]:
    directory = f"build-preflight-{cfg}"
    if os.name == "nt" and not shutil.which("cl"):
        return ["--build", directory, "--config", cfg, "--", f"-j{jobs()}"]
    return ["--build", directory, "-j", jobs()]


def ctest_args(cfg: str) -> list[str]:
    directory = f"build-preflight-{cfg}"
    if os.name == "nt" and not shutil.which("cl"):
        return ["--test-dir", directory, "-C", cfg, "-j", jobs(), "--output-on-failure"]
    return ["--test-dir", directory, "-j", jobs(), "--output-on-failure"]


def main() -> int:
    parser = argparse.ArgumentParser(add_help=True)
    add_common_args(parser)
    args = parser.parse_args()
    ctx = context(args)

    tmp = Path(os.environ.get("PS_TMPDIR") or os.environ.get("TMPDIR") or "/tmp")

    for cfg in ("Release", "Debug"):
        if (
            run(
                ["cmake", *cmake_args(ctx.root, cfg), "-DPS_BUILD_TESTS=ON"],
                root=ctx.root,
                log=tmp / f"preflight-{cfg}-cmake.log",
            ).returncode
            != 0
        ):
            print(f"{cfg} configure 失败")
            return 1
        if run(["cmake", *build_args(cfg)], root=ctx.root, log=tmp / f"preflight-{cfg}-build.log").returncode != 0:
            print(f"{cfg} build 失败")
            return 1
        if run(["ctest", *ctest_args(cfg)], root=ctx.root, log=tmp / f"preflight-{cfg}-ctest.log").returncode != 0:
            print(f"{cfg} ctest 红")
            return 1
    print("Release / Debug 构建与 ctest 全绿")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
