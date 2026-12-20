"""门禁检查器的模板类 —— 继承 + 声明 name/stages + 实现 check(ctx) 即被门禁发现。

和 ``Command`` 同一思路：检查器是一个类，**继承即注册**（``__init_subclass__``）。
发现 = 把一个目录下的 ``check-*.py`` import 一遍，再读 ``Checker.registry``；
注册表本身就是真源，不再有单独的注册表模块要维护。

约定（守卫 ``tools/ci/check-ci-registry.py`` 拦）：
- 类属性 ``name`` 必填，与文件名一致（``check-foo.py`` ↔ ``name = "foo"``）；
- ``stages`` 决定哪些阶段跑（``("push", "ci")`` 或 ``{"commit": "write", ...}``）；
- ``category`` / ``description`` 进门禁 help 与分组；
- ``configure(parser)`` 加私有参数（可选）；``check(ctx)`` 返回 ``Result``（必填）；
- ``main(argv)`` 给脚本独立执行（``if __name__ == "__main__": raise SystemExit(...)``）。
"""

from __future__ import annotations

import argparse
from dataclasses import dataclass
from pathlib import Path
from typing import ClassVar

from .discovery import LoadProblem, load_all, owner_file
from .result import Result
from .scope import STAGES, Context, add_common_args, context

#: 检查器分组：进门禁清单与 help 的分组
VALID_CATEGORIES = frozenset({"guard", "format", "shell", "build", "analyze"})
#: 合法阶段；阶段单一真源在 ``runtime.scope``
VALID_STAGES = frozenset(STAGES)
#: 阶段动作：只校验或回写
VALID_ACTIONS = frozenset({"check", "write"})


class Checker:
    """门禁检查器模板。"""

    #: 已注册的检查器类：短名 → 类。import 时由 ``__init_subclass__`` 填入。
    registry: ClassVar[dict[str, type[Checker]]] = {}

    #: 检查器短名（不带 check- 前缀），与文件名一致
    name: str = ""
    #: 分组：guard / format / build / license / vendor 等
    category: str = "guard"
    #: 一行说明，进门禁清单与 help
    description: str = ""
    #: 参与哪些阶段；dict 形态可给每个阶段指定 action（check / write）
    stages: tuple[str, ...] | dict[str, str] = ()

    def __init_subclass__(cls, **kwargs: object) -> None:
        """子类定义即注册：只有自己声明了 ``name`` 的类才算门禁检查器。"""
        super().__init_subclass__(**kwargs)
        name = cls.__dict__.get("name", "")
        if isinstance(name, str) and name:
            Checker.registry[name] = cls

    def configure(self, parser: argparse.ArgumentParser) -> None:
        """加本检查器的私有参数（公共参数由模板统一加）。"""
        return None

    def check(self, ctx: Context, args: argparse.Namespace) -> Result:
        """跑检查：``ctx`` 是门禁的选面上下文，``args`` 是本检查器的全量参数。"""
        raise NotImplementedError(f"{type(self).__name__}.check 未实现")

    def build_parser(self, prog: str | None = None) -> argparse.ArgumentParser:
        ap = argparse.ArgumentParser(prog=prog, add_help=True, description=self.description)
        add_common_args(ap)
        self.configure(ap)
        return ap

    def main(self, argv: list[str] | None = None) -> int:
        """脚本独立执行：解析公共参数 + 私有参数，跑检查，返回退出码。"""
        args = self.build_parser().parse_args(argv)
        result = self.check(context(args), args)
        if result.message:
            print(f"[{self.name}] {result.message}")
        return result.exit_code


@dataclass(frozen=True)
class CheckerMeta:
    """一条检查器（类本身 + 从类属性读出的元数据）。

    cls          检查器类；调度时实例化
    file         文件名（check-foo.py），门禁按它排日志与展示
    name         短名（foo），与文件名一致
    category     分组
    stages       参与阶段
    actions      阶段 → 动作（stages 写成元组时为空，动作按 check）
    description  一行说明
    has_stages   类体是否自己声明了 stages；没声明的检查器不进门禁调度
    """

    cls: type[Checker]
    file: str
    name: str
    category: str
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


def discover(directory: Path) -> tuple[list[CheckerMeta], list[LoadProblem]]:
    """import 目录下的 ``check-*.py``，返回（已注册检查器, 加载失败清单）。

    只认 ``owner_file`` 落在该目录的类：同一进程里跑多个目录（单测造临时目录）时
    不会把别处的检查器混进来。
    """
    base = Path(directory).resolve()
    problems = load_all(base, "check-*.py", {"__pycache__"})
    metas: list[CheckerMeta] = []
    for cls in Checker.registry.values():
        path = owner_file(cls)
        if path is None or path.parent != base:
            continue
        stages, actions = _stages(cls.stages)
        metas.append(
            CheckerMeta(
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
    return sorted(metas, key=lambda meta: meta.file), problems


def for_stage(metas: list[CheckerMeta], stage: str, meta_stage: str | None = None) -> list[CheckerMeta]:
    """按阶段筛检查器：develop 复用 push 阶段的元数据。"""
    key = meta_stage or ("push" if stage == "develop" else stage)
    return [meta for meta in metas if key in meta.stages]


def orphans(directory: Path) -> list[str]:
    """``check-*.py`` 里出现了 ``Checker`` 字样却没注册类 —— 想当检查器却没注册上。

    典型原因是类没声明 ``name``（``__init_subclass__`` 不认它），或类没继承 ``Checker``。
    纯脚本（不引用 ``Checker`` 的，如 ``check-product-bins.py``）不算。
    """
    base = Path(directory).resolve()
    registered = {owner_file(cls) for cls in Checker.registry.values()}
    found: list[str] = []
    for path in sorted(base.glob("check-*.py")):
        if path.resolve() in registered:
            continue
        if "Checker" in path.read_text(encoding="utf-8", errors="replace"):
            found.append(path.name)
    return found


def issues(metas: list[CheckerMeta]) -> list[str]:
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
