"""psc 一级命令：代码生成 —— 脚本是唯一真源，psc 只是同一份脚本的入口。

``tools/codegen`` 下的脚本各自带参数解析并可直接跑，``psc gen <目标> …`` 只做路由：
选定脚本，把后面的参数原样透传（``psc gen vscode-index --tree vs``）。``-h/--help`` 归门面，
``psc gen -h`` 列目标、``psc gen <目标> -h`` 等同它；要看脚本自己的用法直接跑脚本。
生成逻辑不在这里复制一份。
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

# tools/ 进 sys.path：命令模板在 runtime 底座里，脚本方式直跑也能 import。
if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from runtime import proc  # noqa: E402
from runtime.command import Command  # noqa: E402

#: 目标 → 脚本名。``.sh`` 走 bash，其余用跑 psc 的这个解释器。
#: 只收本仓当前真能跑的目标：``nmea-metadata.py`` / ``ubx-metadata.py`` 写向
#: ``src/extensions/builtin/gnss``，该目录已随解析器重写撤掉、产物也不再从它生成，
#: 因此不进门面（要复活先给出新的产物落点）。
SCRIPTS = {
    "seed-flights": "gen-seed-flights.py",
    "vscode-index": "vscode-index.py",
    "mavlink": "mavlink-gen.sh",
    "mavlink-metadata": "mavlink-metadata.py",
}


class Gen(Command):
    """``psc gen``：把 ``tools/codegen`` 下的脚本按目标跑起来。"""

    name = "gen"
    summary = "代码生成（seed CSV / mavlink 代码与元数据 / VSCode 基准索引）"

    def configure(self, parser: argparse.ArgumentParser) -> None:
        parser.add_argument("target", choices=tuple(SCRIPTS), metavar="目标", help="生成脚本，见 tools/codegen")
        parser.add_argument(
            "args",
            nargs=argparse.REMAINDER,
            help="原样透传给脚本（脚本自己的 --help / --output 等照旧）",
        )

    def run(self, argv: list[str], repo_root: Path) -> int:
        args = self.parser().parse_args(argv)
        script = Path(repo_root) / "tools" / "codegen" / SCRIPTS[args.target]
        head = ["bash", str(script)] if script.suffix == ".sh" else [sys.executable, str(script)]
        return proc.run([*head, *args.args], root=repo_root).returncode
