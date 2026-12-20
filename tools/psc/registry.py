"""一级命令注册表 —— 扫描各域 ``tools/<域>/commands/*.py`` 的模块级元数据。

一级命令由**各域贡献**，psc 只做发现与分发：命令文件住在它所属的域里
（``build/commands/build.py``、``ci/commands/check.py``…），psc 不持有任何一个。

每个命令模块自描述两件事：
- 列表元数据 ``NAME`` / ``SUMMARY`` / ``PHASE`` / ``HIDDEN``，用 AST 静态读、不 import；
- 参数定义 ``build_parser(prog) -> argparse.ArgumentParser``，调用时才 import。
参数说明与 help 都从 parser 里出，不另写 ``USAGE`` / ``DETAIL`` / ``FLAGS`` 文本——
手写一份、parser 一份就是两个真源，早晚漂。

因此 ``psc --help``（顶层列表）不装载任何命令实现；``psc <命令> -h`` 才 import
那一个命令模块。新增一级命令 = 在某个域的 ``commands/`` 放一个自描述文件，psc 与
``commands/__init__.py`` 都不用改。漏声明、文件名与 ``NAME`` 不一致、缺
``build_parser`` / ``run``、命令名重名、或命令回流到 ``tools/psc/commands/``，
由 ``tools/ci/check-psc-registry.py`` 在门禁里拦。

对齐 git 的接口哲学：一级即动词、模式用 flag、help 一处生成。
命令名不做深层嵌套；``check`` 占门禁、``doctor`` 占工具链体检（避开重名）。
"""

from __future__ import annotations

import argparse
import ast
import importlib
import sys
from collections.abc import Callable
from dataclasses import dataclass
from pathlib import Path

# 各域贡献命令的根：tools/<域>/commands/。psc 自身只留解析、分发与 help。
TOOLS_DIR = Path(__file__).resolve().parents[1]
COMMANDS_GLOB = "*/commands"

# 静态读的列表元数据字段；参数与详细说明由 build_parser() 提供。
FIELDS = ("NAME", "SUMMARY", "PHASE", "HIDDEN")
REQUIRED = ("NAME", "SUMMARY")

# 与命令同目录、但不是一级命令的模块（共享工具）。
NON_COMMANDS = {"common"}


@dataclass(frozen=True)
class Command:
    """一条一级命令的元数据。

    domain         贡献该命令的域（tools/<域>/commands/<模块>.py 的目录名）
    name           动词名，用户敲的词（来自模块的 NAME）
    summary        一行说明，进 ``psc --help``
    handler        实现入口 ``(argv: list[str], repo_root: Path) -> int``，调用时才 import
    parser_factory 参数定义 ``(prog) -> ArgumentParser``，渲染命令 help 时才 import
    hidden         True 时不进 ``psc --help``（内部接口，如 prepare）
    phase          实现阶段：1 = 本 Phase 已可用；3/4 = 后续期，调用给出提示
    """

    domain: str
    name: str
    summary: str
    handler: Callable[..., int] | None = None
    parser_factory: Callable[..., argparse.ArgumentParser] | None = None
    hidden: bool = False
    phase: int = 1

    def parser(self, prog: str | None = None) -> argparse.ArgumentParser | None:
        """该命令的参数 parser；命令模块没提供 build_parser 时返回 None。"""
        if self.parser_factory is None:
            return None
        return self.parser_factory(prog or f"psc {self.name}")


def read_metadata(path: Path) -> dict[str, object]:
    """读模块顶层常量的字面值。只认简单赋值，不执行文件、不 import。"""
    tree = ast.parse(path.read_text(encoding="utf-8"), filename=str(path))
    values: dict[str, object] = {}
    for node in tree.body:
        if not isinstance(node, ast.Assign) or len(node.targets) != 1:
            continue
        target = node.targets[0]
        if not isinstance(target, ast.Name) or target.id not in FIELDS:
            continue
        try:
            values[target.id] = ast.literal_eval(node.value)
        except ValueError:
            continue
    return values


def command_modules() -> list[tuple[str, Path]]:
    """各域 commands/ 下的命令模块，返回 ``(域, 路径)``（跳过下划线开头与共享工具）。"""
    found: list[tuple[str, Path]] = []
    for directory in sorted(TOOLS_DIR.glob(COMMANDS_GLOB)):
        if not directory.is_dir():
            continue
        domain = directory.parent.name
        for path in sorted(directory.glob("*.py")):
            if path.stem.startswith("_") or path.stem in NON_COMMANDS:
                continue
            found.append((domain, path))
    return found


def _import_domain_module(domain: str, module: str):
    """按 ``<域>.commands.<名>`` 延迟 import（tools 在 sys.path 上，各域是包）。"""
    tools = str(TOOLS_DIR)
    if tools not in sys.path:
        sys.path.insert(0, tools)
    return importlib.import_module(f"{domain}.commands.{module}")


def _handler(domain: str, module: str) -> Callable[..., int]:
    """命令实现延迟 import：help、列表与未命中的分发都不装载命令模块。"""

    def run(argv: list[str], repo_root: Path) -> int:
        mod = _import_domain_module(domain, module)
        return int(mod.run(argv, repo_root))

    run.__name__ = f"{domain}.commands.{module}.run"
    return run


def _parser_factory(domain: str, module: str) -> Callable[..., argparse.ArgumentParser]:
    """参数定义延迟 import：``psc --help`` 不为此装载任何命令模块。"""

    def build_parser(prog: str) -> argparse.ArgumentParser:
        mod = _import_domain_module(domain, module)
        return mod.build_parser(prog)

    return build_parser


def _build() -> dict[str, Command]:
    commands: dict[str, Command] = {}
    for domain, path in command_modules():
        meta = read_metadata(path)
        name = str(meta.get("NAME", ""))
        if not name:
            raise RuntimeError(f"{domain}/commands/{path.name} 没有声明 NAME，无法注册为一级命令")
        if name in commands:
            other = commands[name].domain
            raise RuntimeError(f"一级命令 {name!r} 重复：{other}/commands 与 {domain}/commands 都声明了它")
        phase_raw = meta.get("PHASE", 1)
        commands[name] = Command(
            domain=domain,
            name=name,
            summary=str(meta.get("SUMMARY", "")),
            handler=_handler(domain, path.stem),
            parser_factory=_parser_factory(domain, path.stem),
            hidden=bool(meta.get("HIDDEN", False)),
            phase=phase_raw if isinstance(phase_raw, int) else 1,
        )
    return commands


COMMANDS: dict[str, Command] = _build()


def visible_commands() -> list[Command]:
    """``psc --help`` 里列出的命令（隐藏内部接口）。"""
    return [c for c in COMMANDS.values() if not c.hidden]


def get(name: str) -> Command | None:
    return COMMANDS.get(name)
