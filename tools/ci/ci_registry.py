"""ci 域检查器注册表：脚本头部元数据是唯一真源。

每个 ``tools/ci/check-*.py`` 的模块头部可声明：

    NAME         = "doc-links"            # 短名，缺省取文件名去掉 check- 前缀和 .py
    CATEGORY     = "guard"                # guard / format / shell / build / analyze
    STAGES       = ("push", "ci")         # 或 {"commit": "write", "push": "check"} 阶段→动作
    DESCRIPTION  = "校验 markdown 相对链接可落地"

注册表的职责只有三件：
1. discover() 从头部 ast 静态读取元数据（不 import 脚本，无副作用）；
2. for_stage() 按阶段筛出该跑的检查器（复用 preflight 的筛选语义）；
3. issues() 校验元数据完整性——缺 CATEGORY/DESCRIPTION、类别越界、STAGES
   阶段名非法都会被守卫 check-ci-registry 抓到，使「新增 check 忘记声明」变红。

类别到去向的映射（落地在 lint.yml / 本地 preflight）：
    guard / format / shell → lint 快速并行 job + 本地 preflight
    build / analyze        → 本地 ci 自检 + 专项 workflow（build-and-test / tidy）

不 import 检查器本体是刻意的：脚本 import 期会 bootstrap() 改环境变量，
注册表只做静态元数据查询，绝不能触发这些副作用。

语言说明：纯 Python + stdlib ast/dataclass，无 C++ 对位概念、无三方底座，
故无需豁免注释。
"""

from __future__ import annotations

import ast
from dataclasses import dataclass
from pathlib import Path

CI_DIR = Path(__file__).resolve().parent

VALID_CATEGORIES = frozenset({"guard", "format", "shell", "build", "analyze"})
VALID_STAGES = frozenset({"develop", "commit", "push", "ci"})
VALID_ACTIONS = frozenset({"check", "write"})

# 不是门禁检查器：调度器自身 / 公共运行时 / 产品探测工具（被 pack 调用，非 check）。
NON_CHECKERS = frozenset(
    {"preflightcheck.py", "check_runtime.py", "ci_protocol.py", "ci_registry.py", "check-product-bins.py"}
)


@dataclass(frozen=True)
class CheckMeta:
    """一条检查器的静态元数据。"""

    file: str  # 文件名，如 check-doc-links.py
    name: str  # 短名，如 doc-links
    category: str  # guard / format / shell / build / analyze
    stages: tuple[str, ...]
    actions: dict[str, str]
    description: str
    has_stages: bool = True

    @property
    def path(self) -> Path:
        return CI_DIR / self.file

    def action_for(self, stage: str) -> str:
        return self.actions.get(stage, "check")


def _string(node: ast.AST | None) -> str | None:
    if isinstance(node, ast.Constant) and isinstance(node.value, str):
        return node.value
    return None


def _stages(node: ast.AST) -> tuple[tuple[str, ...], dict[str, str]]:
    """解析 STAGES：元组是阶段集，字典是阶段→动作映射。"""
    try:
        value = ast.literal_eval(node)
    except (ValueError, SyntaxError):
        return (), {}
    if isinstance(value, (tuple, list)):
        return tuple(str(item) for item in value), {}
    if isinstance(value, dict):
        stages = tuple(str(key) for key in value)
        actions = {str(key): str(action) for key, action in value.items()}
        return stages, actions
    return (), {}


def _read_file(path: Path) -> dict[str, ast.AST]:
    """静态读取模块顶层的名字→赋值节点。"""
    try:
        tree = ast.parse(path.read_text(encoding="utf-8"))
    except (OSError, SyntaxError, UnicodeDecodeError):
        return {}
    found: dict[str, ast.AST] = {}
    for node in tree.body:
        if isinstance(node, ast.Assign):
            for target in node.targets:
                if isinstance(target, ast.Name):
                    found[target.id] = node.value
        elif isinstance(node, ast.AnnAssign) and isinstance(node.target, ast.Name) and node.value is not None:
            found[node.target.id] = node.value
    return found


def discover(directory: Path | None = None) -> list[CheckMeta]:
    """扫描目录下所有 check-*.py 的头部元数据（不 import、无副作用）。"""
    base = directory or CI_DIR
    metas: list[CheckMeta] = []
    for path in sorted(base.glob("check-*.py")):
        if path.name in NON_CHECKERS:
            continue
        values = _read_file(path)
        stages, actions = _stages(values["STAGES"]) if "STAGES" in values else ((), {})
        short = path.stem.removeprefix("check-")
        metas.append(
            CheckMeta(
                file=path.name,
                name=_string(values.get("NAME")) or short,
                category=_string(values.get("CATEGORY")) or "",
                stages=stages,
                actions=actions,
                description=_string(values.get("DESCRIPTION")) or "",
                has_stages="STAGES" in values,
            )
        )
    return metas


def for_stage(metas: list[CheckMeta], stage: str, meta_stage: str | None = None) -> list[CheckMeta]:
    """复用 preflight 的筛选语义：develop 按 push 阶段的元数据筛。"""
    key = meta_stage or ("push" if stage == "develop" else stage)
    return [meta for meta in metas if key in meta.stages]


def issues(metas: list[CheckMeta]) -> list[str]:
    """校验元数据完整性；返回人类可读的问题清单，空列表表示健康。"""
    problems: list[str] = []
    for meta in metas:
        label = meta.file
        if not meta.has_stages:
            # 没有 STAGES 的脚本不进门禁调度（如移植中的工具），不强制其余元数据。
            continue
        if not meta.category:
            problems.append(f"{label}: 缺 CATEGORY（应为 {'/'.join(sorted(VALID_CATEGORIES))} 之一）")
        elif meta.category not in VALID_CATEGORIES:
            problems.append(f"{label}: CATEGORY={meta.category!r} 越界")
        if not meta.description:
            problems.append(f"{label}: 缺 DESCRIPTION（一行说明，进 psc check --list）")
        bad_stages = [stage for stage in meta.stages if stage not in VALID_STAGES]
        if bad_stages:
            problems.append(f"{label}: STAGES 含非法阶段 {bad_stages}")
        bad_actions = [action for action in meta.actions.values() if action not in VALID_ACTIONS]
        if bad_actions:
            problems.append(f"{label}: STAGES 动作越界 {bad_actions}")
    return problems
