#!/usr/bin/env python3
"""bash -n：对改动命中的 shell 文件做语法检查。"""

from __future__ import annotations

import argparse
import shutil
import subprocess
import sys
from pathlib import Path

# tools/ 进 sys.path：检查器模板在 runtime 底座里，脚本方式直跑也能 import。
_TOOLS = Path(__file__).resolve().parents[1]
if str(_TOOLS) not in sys.path:
    sys.path.insert(0, str(_TOOLS))

from runtime.checker import Checker  # noqa: E402
from runtime.result import Result, failed, passed, skipped  # noqa: E402
from runtime.scope import Context, select  # noqa: E402


class Shell(Checker):
    """对改动命中的 shell 文件跑 bash -n。"""

    name = "shell"
    category = "shell"
    description = "bash -n：对改动命中的 shell 文件做语法检查"
    stages = ("push", "ci")

    def check(self, ctx: Context, args: argparse.Namespace) -> Result:
        files = select(ctx, "*.sh")
        if not files:
            return passed("无 shell 改动")
        bash = shutil.which("bash")
        if not bash:
            return skipped("bash 缺失，shell 语法未查")

        bad = [item for item in files if subprocess.run([bash, "-n", item], cwd=ctx.root, check=False).returncode]
        if bad:
            return failed(f"{len(bad)}/{len(files)} 个 shell 文件语法不通过")
        return passed(f"{len(files)} 个 shell 文件语法通过")


if __name__ == "__main__":
    raise SystemExit(Shell().main())
