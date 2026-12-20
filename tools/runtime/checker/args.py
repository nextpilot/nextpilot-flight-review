"""检查器命令行的公共参数 —— 只在这里声明，单个检查器与门禁聚合器共用。

两组参数各有各的用处，所以拆成两个函数，不合成一个大而全的 ``add_common_args``：

- ``selection_args``：选面相关（``--scope`` / ``--stage`` / ``--include`` / ``--ignore`` / ``--env``）。
  门禁聚合器（``psc check``）与单个检查器都要，是同一组参数的两处入口，必须同源。
- ``context_args``：单个检查器才有的上下文（``--root`` / ``--work`` / ``--action``）。
  聚合器自己从脚本位置推仓库根、按 stage 定 action，不吃这三个。

阶段词表 ``STAGES`` 与取值归一 ``normalize_stage`` 也在这里：它们是 ``--stage`` 的取值域，
跟声明放在一处；解析成 ``CheckContext`` 的活仍在 ``scope.context``。
"""

from __future__ import annotations

import argparse
from pathlib import Path

#: 门禁阶段：develop（本地手动） → commit（pre-commit） → push（pre-push） → ci。
STAGES = ("develop", "commit", "push", "ci")


def normalize_stage(stage: str | None) -> str:
    """校验并归一阶段；空串表示未指定，非法值直接终止（不猜用户想要哪一段）。"""
    if not stage:
        return ""
    if stage not in STAGES:
        raise SystemExit(f"未知 stage：{stage}（develop / commit / push / ci）")
    return stage


def add_selection_args(parser: argparse.ArgumentParser) -> None:
    """选面参数：改哪些文件、按哪个阶段的口径、覆盖哪些环境变量。"""
    parser.add_argument(
        "--scope",
        default=None,
        help=(
            "选择面：staged / unstaged / untracked / tracked / worktree / all"
            " / <路径或通配>（逗号分隔）/ <git diff 串，如 origin/main...HEAD、HEAD~1>；"
            "不写则用 stage 默认"
        ),
    )
    parser.add_argument("--stage", choices=STAGES, default=None, help="执行阶段：develop / commit / push / ci")
    parser.add_argument("--include", action="append", default=[], help="只处理匹配的文件或目录，支持通配符")
    parser.add_argument("--ignore", action="append", default=[], help="忽略匹配的文件或目录，支持通配符")
    parser.add_argument("--env", action="append", default=[], metavar="KEY=VALUE", help="覆盖环境变量")


def add_context_args(parser: argparse.ArgumentParser) -> None:
    """单个检查器的上下文参数：仓库根、临时目录、本阶段是校验还是回写。"""
    parser.add_argument("--root", type=Path, default=Path.cwd(), help="仓库根，默认当前目录")
    parser.add_argument("--work", type=Path, default=None, help="构建/临时目录")
    parser.add_argument("--action", choices=("check", "write"), default=None, help="当前阶段动作：检查或修正")


__all__ = ["STAGES", "add_context_args", "normalize_stage", "add_selection_args"]
