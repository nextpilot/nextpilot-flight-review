#!/usr/bin/env python3
"""bash -n：对改动命中的 shell 文件做语法检查。"""

from __future__ import annotations

import argparse
import shutil
import subprocess
import sys

from check_runtime import add_common_args, context, select

CATEGORY = "shell"
DESCRIPTION = "bash -n：对改动命中的 shell 文件做语法检查"
STAGES = ("push", "ci")


def main() -> int:
    parser = argparse.ArgumentParser(add_help=True)
    add_common_args(parser)
    args = parser.parse_args()
    ctx = context(args)

    files = select(ctx, "*.sh")
    if not files:
        print("无 shell 改动")
        return 0
    bash = shutil.which("bash")
    if not bash:
        print("bash 缺失，shell 语法未查")
        return 2

    rc = 0
    for item in files:
        rc |= subprocess.run([bash, "-n", item], cwd=ctx.root, check=False).returncode
    return rc


if __name__ == "__main__":
    sys.exit(main())
