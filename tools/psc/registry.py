"""一级命令注册表 —— 各域里的 ``Command`` 子类 import 即注册。

一级命令由**各域贡献**，psc 只做发现与分发：命令就是一个继承
``runtime.command.Command`` 的类，住在它干活的脚本里（每个 ``ci/check-*.py`` 的检查器、
``build/commands.py`` 的 ``Build``…），psc 不持有任何一个。

发现 = 把 ``tools`` 下的脚本 import 一遍，模板类的 ``__init_subclass__`` 在 import
时把子类收进 ``Command.registry``；psc 只是把这张表按名字排序后当门面用。
``runtime`` 是契约层、不是域，不进扫描面：它贡献的命令（六个工具链动词、``check``
门禁导演）由本模块显式 import 一次。
新增一级命令 = 在某个域写一个 ``Command`` 子类，psc、help、注册表都不用改。

缺 ``name`` / ``summary``、命令名重名、或缺 ``parser`` / ``run``，由
``tools/ci/check-psc-registry.py`` 在门禁里拦。

对齐 git 的接口哲学：一级即动词、模式用 flag、help 一处生成（来自类自己的 parser）。
命令名不做深层嵌套；``check`` 占门禁、``doctor`` 占工具链体检（避开重名）。
"""

from __future__ import annotations

import argparse
import sys
from dataclasses import dataclass
from pathlib import Path

# 各域贡献命令的根。psc 自身只留解析、分发与 help。
TOOLS_DIR = Path(__file__).resolve().parents[1]
if str(TOOLS_DIR) not in sys.path:
    sys.path.insert(0, str(TOOLS_DIR))

from runtime.command import Command  # noqa: E402
from runtime.discovery import LoadProblem, load_all  # noqa: E402

# 不参与命令发现的目录：单测里的测试类、psc 自身（门面不持有命令）、
# runtime 底座与实验残留。留在里面的都是"域"，域里的 Command 子类自己注册。
SKIP_DIRS = {"tests", "__pycache__", "psc", "runtime"}

#: 加载失败的脚本。命令表缺项时据此解释原因，不静默吞掉。
PROBLEMS: tuple[LoadProblem, ...] = ()


@dataclass(frozen=True)
class CommandInfo:
    """一条一级命令（持有类本身，字段直接读类属性）。

    cls      命令类；``psc <name>`` 时才实例化
    name     动词名，用户敲的词（类的 ``name``）
    summary  一行说明，进 ``psc --help``
    hidden   True 时不进 ``psc --help``（内部接口，如 prepare）
    """

    cls: type[Command]
    name: str
    summary: str
    hidden: bool = False

    def instance(self) -> Command:
        """实例化命令类（类在 import 时已就绪，这里只是建对象）。"""
        return self.cls()

    def parser(self, prog: str | None = None) -> argparse.ArgumentParser:
        """命令的参数 parser —— 由命令类自己提供（参数说明只有这一份）。"""
        return self.instance().parser(prog or f"psc {self.name}")


def _build() -> dict[str, CommandInfo]:
    global PROBLEMS
    PROBLEMS = tuple(load_all(TOOLS_DIR, "*.py", SKIP_DIRS))

    # 契约命令住在 runtime（契约层，不参与目录扫描）：显式 import 一次让它进表。
    from runtime.checker import preflight as _preflight  # noqa: F401,PLC0415
    from runtime.toolchain import commands as _commands  # noqa: F401,PLC0415

    if Command.conflicts:
        detail = "; ".join(
            f"{name}: {first.__module__}.{first.__qualname__} 与 {second.__module__}.{second.__qualname__}"
            for name, first, second in Command.conflicts
        )
        raise RuntimeError(f"一级命令重名：{detail}")

    commands: dict[str, CommandInfo] = {}
    for name, cls in Command.registry.items():
        commands[name] = CommandInfo(
            cls=cls,
            name=name,
            summary=str(cls.summary or ""),
            hidden=bool(cls.hidden),
        )
    return commands


COMMANDS: dict[str, CommandInfo] = _build()


def visible_commands() -> list[CommandInfo]:
    """``psc --help`` 里列出的命令（隐藏内部接口，按命令名排序）。

    排序不靠 import 顺序：命令表的插入序取决于各域模块被 import 的先后，
    那个顺序随时会随耦合变化，help 必须稳定。
    """
    listed = (c for c in COMMANDS.values() if not c.hidden)
    return sorted(listed, key=lambda c: c.name)


def get(name: str) -> CommandInfo | None:
    return COMMANDS.get(name)
