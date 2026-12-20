"""门禁域：检查器模板、选面、结论、发现与自检。

包外只认这些（其它模块都是包内细节，不许被外面 import）：

    模板      CheckerBase                         继承它 + 声明 name/stages + 实现 check(ctx)；它也是 Command，命令名 check-<短名>
    参数      add_selection_args                  公共命令行参数只声明一份：门禁聚合器与单个检查器共用
    选面      CheckContext / make_context / select / matches / get_diff_tokens / parse_scope / normalize_stage
    结论      make_passed / make_failed / make_skipped / Result / EXIT_SKIP / result_from_exit
    发现      discover / for_stage / find_orphans  门禁自身编排用（每个检查器同时是 psc 一级命令 check-<短名>）
    自检      find_issues                         元数据（name/stages/category/契约）校验
"""

from __future__ import annotations

from .args import STAGES, add_selection_args, normalize_stage
from .core import (
    VALID_ACTIONS,
    VALID_CATEGORIES,
    VALID_STAGES,
    CheckerBase,
    CheckerMeta,
    discover,
    find_issues,
    find_orphans,
    for_stage,
)
from .result import EXIT_SKIP, Result, make_failed, make_passed, make_skipped, result_from_exit
from .scope import (
    CheckContext,
    get_diff_tokens,
    make_context,
    matches,
    parse_scope,
    select,
)

__all__ = [
    "EXIT_SKIP",
    "STAGES",
    "VALID_ACTIONS",
    "VALID_CATEGORIES",
    "VALID_STAGES",
    "CheckContext",
    "CheckerBase",
    "CheckerMeta",
    "Result",
    "add_selection_args",
    "discover",
    "make_failed",
    "find_issues",
    "find_orphans",
    "for_stage",
    "get_diff_tokens",
    "make_context",
    "matches",
    "normalize_stage",
    "parse_scope",
    "make_passed",
    "result_from_exit",
    "select",
    "make_skipped",
]
