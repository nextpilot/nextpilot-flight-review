"""ci 域检查器注册表：继承 ``Checker`` 的类是唯一真源。

每个 ``tools/ci/check-*.py`` 里有一个继承 ``runtime.checker.Checker`` 的类，类体声明：

    class DocLinks(Checker):
        name = "doc-links"            # 短名；缺省取文件名去掉 check- 前缀和 .py
        category = "guard"            # guard / format / shell / build / analyze
        stages = ("push", "ci")       # 或 {"commit": "write", "push": "check"} 阶段→动作
        description = "..."           # 一行说明，进 psc check --list

注册在 import 时完成（模板类的 ``__init_subclass__``），本模块只做三件事：
1. discover() 把 ``check-*.py`` import 一遍，读 ``Checker.registry``；
2. for_stage() 按阶段筛出该跑的检查器（复用 preflight 的筛选语义）；
3. issues() 校验元数据完整性——缺 category/description、类别越界、stages
   阶段名非法都会被守卫 check-ci-registry 抓到，使「新增检查器忘记声明」变红。

不在表里的 ``check-*.py``（如 ``check-product-bins.py``）就只是普通脚本：
它没有继承 ``Checker``，所以自然不进门禁调度，不需要维护排除名单。

类别到去向的映射（落地在 lint.yml / 本地 preflight）：
    guard / format / shell → lint 快速并行 job + 本地 preflight
    build / analyze        → 本地 ci 自检 + 专项 workflow（build-and-test / tidy）

语言说明：纯 Python + stdlib，无 C++ 对位概念、无三方底座，故无需豁免注释。
"""

from __future__ import annotations

import sys
from dataclasses import dataclass
from pathlib import Path

CI_DIR = Path(__file__).resolve().parent
# tools/ 进 sys.path：注册发现器在 runtime 底座里。
_TOOLS = CI_DIR.parent
if str(_TOOLS) not in sys.path:
    sys.path.insert(0, str(_TOOLS))

from runtime.checker import Checker  # noqa: E402
from runtime.discovery import LoadProblem, load_all, owner_file  # noqa: E402

VALID_CATEGORIES = frozenset({"guard", "format", "shell", "build", "analyze"})
VALID_STAGES = frozenset({"develop", "commit", "push", "ci"})
VALID_ACTIONS = frozenset({"check", "write"})

# 加载失败的脚本：注册表缺它的检查器，`psc check` 启动时要把这件事说出来。
PROBLEMS: list[LoadProblem] = []


@dataclass(frozen=True)
class CheckMeta:
    """一条检查器（类本身 + 从类属性读出的元数据）。"""

    cls: type[Checker]  # 检查器类
    file: str  # 文件名，如 check-doc-links.py
    name: str  # 短名，如 doc-links
    category: str  # guard / format / shell / build / analyze
    stages: tuple[str, ...]
    actions: dict[str, str]
    description: str
    has_stages: bool = True

    @property
    def path(self) -> Path:
        found = owner_file(self.cls)
        return found if found is not None else Path(self.file)

    def action_for(self, stage: str) -> str:
        return self.actions.get(stage, "check")


def _stages(value: object) -> tuple[tuple[str, ...], dict[str, str]]:
    """解析 stages：元组是阶段集，字典是阶段→动作映射。"""
    if isinstance(value, (tuple, list)):
        return tuple(str(item) for item in value), {}
    if isinstance(value, dict):
        stages = tuple(str(key) for key in value)
        actions = {str(key): str(action) for key, action in value.items()}
        return stages, actions
    return (), {}


def discover(directory: Path | None = None) -> list[CheckMeta]:
    """import 目录下的 ``check-*.py``，返回其中已注册的检查器。"""
    global PROBLEMS
    base = (directory or CI_DIR).resolve()
    PROBLEMS = load_all(base, "check-*.py", {"__pycache__"})

    metas: list[CheckMeta] = []
    for cls in Checker.registry.values():
        path = owner_file(cls)
        if path is None or path.parent != base:
            continue
        stages, actions = _stages(cls.stages)
        metas.append(
            CheckMeta(
                cls=cls,
                file=path.name,
                name=str(cls.name or path.stem.removeprefix("check-")),
                category=str(cls.category or ""),
                stages=stages,
                actions=actions,
                description=str(cls.description or ""),
                has_stages="stages" in cls.__dict__,
            )
        )
    return sorted(metas, key=lambda meta: meta.file)


def for_stage(metas: list[CheckMeta], stage: str, meta_stage: str | None = None) -> list[CheckMeta]:
    """复用 preflight 的筛选语义：develop 按 push 阶段的元数据筛。"""
    key = meta_stage or ("push" if stage == "develop" else stage)
    return [meta for meta in metas if key in meta.stages]


def orphans(directory: Path | None = None) -> list[str]:
    """``check-*.py`` 里出现了 ``Checker`` 字样却没有注册类 —— 想当检查器却没注册上。

    典型原因是类没声明 ``name``（``__init_subclass__`` 不认它），或类没继承 ``Checker``。
    纯脚本（不引用 ``Checker`` 的，如 ``check-product-bins.py``）不算。
    """
    base = (directory or CI_DIR).resolve()
    registered = {owner_file(cls) for cls in Checker.registry.values()}
    found: list[str] = []
    for path in sorted(base.glob("check-*.py")):
        if path.resolve() in registered:
            continue
        if "Checker" in path.read_text(encoding="utf-8", errors="replace"):
            found.append(path.name)
    return found


def issues(metas: list[CheckMeta]) -> list[str]:
    """校验元数据完整性；返回人类可读的问题清单，空列表表示健康。"""
    problems: list[str] = []
    seen: dict[str, str] = {}
    for meta in metas:
        label = meta.file
        if not meta.has_stages:
            # 没有 stages 的检查器不进门禁调度（如移植中的工具），不强制其余元数据。
            continue
        if not meta.category:
            problems.append(f"{label}: 缺 category（应为 {'/'.join(sorted(VALID_CATEGORIES))} 之一）")
        elif meta.category not in VALID_CATEGORIES:
            problems.append(f"{label}: category={meta.category!r} 越界")
        if not meta.description:
            problems.append(f"{label}: 缺 description（一行说明，进 psc check --list）")
        expected = label.removeprefix("check-").removesuffix(".py")
        if meta.name != expected:
            problems.append(f"{label}: name={meta.name!r} 与文件名不一致（应为 {expected!r}）")
        if meta.name in seen:
            problems.append(f"{label}: 检查器名 {meta.name!r} 与 {seen[meta.name]} 重复")
        else:
            seen[meta.name] = label
        bad_stages = [stage for stage in meta.stages if stage not in VALID_STAGES]
        if bad_stages:
            problems.append(f"{label}: stages 含非法阶段 {bad_stages}")
        bad_actions = [action for action in meta.actions.values() if action not in VALID_ACTIONS]
        if bad_actions:
            problems.append(f"{label}: stages 动作越界 {bad_actions}")
    return problems
