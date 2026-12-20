"""门禁检查器的模板类 —— 继承 + 声明 name/stages + 实现 check(ctx) 即被发现。

一个检查器同时是两样东西，都靠"继承即注册"：

- **门禁调度的一项**：``CheckerBase`` 子类（读 ``Command.registry`` 按 ``issubclass`` 挑）按 ``stages`` 决定这一阶段跑哪些；
- **psc 的一条一级命令**：``check-<短名>``，继承 ``Command`` 即进 ``Command.registry``，
  ``psc check-format --scope=worktree`` 与 ``python tools/ci/check-format.py`` 走同一份实现。

约定（守卫 ``tools/ci/check-ci-registry.py`` 拦）：
- 类属性 ``name`` 必填，与文件名一致（``check-foo.py`` ↔ ``name = "foo"``）；
- ``stages`` 决定哪些阶段跑（``("push", "ci")`` 或 ``{"commit": "write", ...}``）；
- ``category`` / ``description`` 进门禁 help 与分组；``description`` 同时就是命令摘要；
- ``configure(parser)`` 加私有参数（可选）；``check(ctx, args)`` 返回 ``Result``（必填）；
- ``main(argv)`` 给脚本独立执行（``if __name__ == "__main__": raise SystemExit(...)``）。
"""

from __future__ import annotations

import argparse
from dataclasses import dataclass
from pathlib import Path

from ..command import Command
from ..discovery import LoadProblem, load_all, owner_file
from .args import STAGES, add_context_args, add_selection_args
from .result import Result
from .scope import CheckContext, make_context

#: 检查器分组：进门禁清单与 help 的分组
VALID_CATEGORIES = frozenset({"guard", "format", "shell", "build", "analyze"})
#: 合法阶段；阶段单一真源在 ``checker.args``（``--stage`` 的取值域）
VALID_STAGES = frozenset(STAGES)
#: 阶段动作：只校验或回写
VALID_ACTIONS = frozenset({"check", "write"})


class CheckerBase(Command):
    """门禁检查器模板，同时是 psc 一级命令 ``check-<name>``。"""

    #: 检查器表就是 ``Command.registry``：命令名 ``check-<短名>`` 在 import 时已登记，
    #: 这里不另存一份字典（两份表迟早漂移），读的时候按 ``issubclass`` 挑检查器。

    #: 检查器短名（不带 check- 前缀），与文件名一致
    name: str = ""
    #: 分组：guard / format / shell / build / analyze
    category: str = "guard"
    #: 一行说明，进门禁清单、help 与 ``psc --help``
    description: str = ""
    #: 参与哪些阶段；dict 形态可给每个阶段指定 action（check / write）
    stages: tuple[str, ...] | dict[str, str] = ()

    @classmethod
    def get_command_name(cls) -> str:
        """psc 里的命令名：``check-<短名>``，短名与文件名同一份。"""
        return f"check-{cls.name}" if isinstance(cls.name, str) and cls.name else ""

    def __init_subclass__(cls, **kwargs: object) -> None:
        """子类定义即注册：命令名由 ``Command`` 登记（``check-<短名>``），这里只补摘要。"""
        description = cls.__dict__.get("description", "")
        if "summary" not in cls.__dict__ and isinstance(description, str) and description:
            # 一行说明只有 description 一处：命令摘要直接沿用它，不另写一份。
            cls.summary = description
        super().__init_subclass__(**kwargs)

    def configure(self, parser: argparse.ArgumentParser) -> None:
        """加本检查器的私有参数（公共参数由模板统一加）。"""
        return None

    def check(self, ctx: CheckContext, args: argparse.Namespace) -> Result:
        """跑检查：``ctx`` 是门禁的选面上下文，``args`` 是本检查器的全量参数。"""
        raise NotImplementedError(f"{type(self).__name__}.check 未实现")

    def build_parser(self, prog: str | None = None) -> argparse.ArgumentParser:
        ap = argparse.ArgumentParser(prog=prog, add_help=True, description=self.description)
        # 公共参数只声明一次：上下文三个 + 选面五个都在 checker/args.py。
        add_context_args(ap)
        add_selection_args(ap)
        self.configure(ap)
        return ap

    def parser(self, prog: str | None = None) -> argparse.ArgumentParser:
        """psc 渲染 ``psc check-xxx -h`` 用：就是本检查器自己的 parser。"""
        return self.build_parser(prog)

    def run(self, argv: list[str], repo_root: Path) -> int:
        """psc 分发入口：与脚本直跑同一份 ``main``。"""
        return self.main(argv)

    def main(self, argv: list[str] | None = None) -> int:
        """脚本独立执行：解析公共参数 + 私有参数，跑检查，返回退出码。"""
        args = self.build_parser().parse_args(argv)
        result = self.check(make_context(args), args)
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

    cls: type[CheckerBase]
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

    def get_action_for(self, stage: str) -> str:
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
    for candidate in Command.registry.values():
        if not issubclass(candidate, CheckerBase):
            continue
        cls = candidate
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


def find_orphans(directory: Path) -> list[str]:
    """``check-*.py`` 里出现了 ``CheckerBase`` 字样却没注册类 —— 想当检查器却没注册上。

    典型原因是类没声明 ``name``（``__init_subclass__`` 不认它），或类没继承 ``CheckerBase``。
    纯脚本（不引用 ``CheckerBase`` 的）不算。
    """
    base = Path(directory).resolve()
    registered = {owner_file(cls) for cls in Command.registry.values() if issubclass(cls, CheckerBase)}
    found: list[str] = []
    for path in sorted(base.glob("check-*.py")):
        if path.resolve() in registered:
            continue
        if "CheckerBase" in path.read_text(encoding="utf-8", errors="replace"):
            found.append(path.name)
    return found


def find_issues(metas: list[CheckerMeta]) -> list[str]:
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
