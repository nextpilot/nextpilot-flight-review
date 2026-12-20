#!/usr/bin/env python3
"""bash -n：对改动命中的 shell 文件做语法检查。"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

# tools/ 进 sys.path：检查器模板在 runtime 底座里，脚本方式直跑也能 import。
if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from runtime import proc  # noqa: E402
from runtime.checker import (  # noqa: E402
    CheckContext,
    CheckerBase,  # noqa: E402
    Result,
    make_failed,
    make_passed,
    make_skipped,
    select,
)
from runtime.env import find_command  # noqa: E402


class Shell(CheckerBase):
    """对改动命中的 shell 文件跑 bash -n。"""

    name = "shell"
    category = "shell"
    description = "bash -n：对改动命中的 shell 文件做语法检查"
    stages = ("push", "ci")

    def check(self, ctx: CheckContext, args: argparse.Namespace) -> Result:
        files = select(ctx, "*.sh")
        if not files:
            return make_passed("无 shell 改动")
        bash = find_command("bash")
        if not bash:
            return make_skipped("bash 缺失，shell 语法未查")

        bad = [item for item in files if proc.run([bash, "-n", item], cwd=ctx.root, check=False).returncode]
        if bad:
            return make_failed(f"{len(bad)}/{len(files)} 个 shell 文件语法不通过")
        return make_passed(f"{len(files)} 个 shell 文件语法通过")


if __name__ == "__main__":
    raise SystemExit(Shell().main())
