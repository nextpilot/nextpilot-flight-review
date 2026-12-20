"""一级命令注册表 —— 扫描各域 ``tools/<域>/commands/*.py`` 的模块级元数据。

一级命令由**各域贡献**，psc 只做发现与分发：命令文件住在它所属的域里
（``build/commands/build.py``、``ci/commands/check.py``…），psc 不持有任何一个。

每个命令模块自描述：``NAME`` / ``SUMMARY`` / ``USAGE`` / ``DETAIL`` / ``FLAGS`` /
``PHASE`` / ``HIDDEN``。注册表用 AST 静态读这些常量，不 import 模块本体——
``psc --help`` 不装载任何命令实现，也没有导入副作用；真正调用时才按名字取模块。

新增一个一级命令 = 在某个域的 ``commands/`` 放一个自描述文件，psc 与
``commands/__init__.py`` 都不用改。漏声明、文件名与 ``NAME`` 不一致、``run`` 缺失、
命令名重名、或命令回流到 ``tools/psc/commands/``，由 ``tools/ci/check-psc-registry.py``
在门禁里拦。

对齐 git 的接口哲学：一级即动词、模式用 flag、help 一处生成。
命令名不做深层嵌套；``check`` 占门禁、``doctor`` 占工具链体检（避开重名）。
"""

from __future__ import annotations

import ast
import importlib
import sys
from collections.abc import Callable
from dataclasses import dataclass, field
from pathlib import Path

# 各域贡献命令的根：tools/<域>/commands/。psc 自身只留解析、分发与 help。
TOOLS_DIR = Path(__file__).resolve().parents[1]
COMMANDS_GLOB = "*/commands"

# 命令模块自描述的字段；缺失即注册表报错，门禁里也会单独拦。
FIELDS = ("NAME", "SUMMARY", "USAGE", "DETAIL", "FLAGS", "PHASE", "HIDDEN")
REQUIRED = ("NAME", "SUMMARY", "USAGE", "DETAIL")

# 与命令同目录、但不是一级命令的模块（共享工具）。
NON_COMMANDS = {"common"}


@dataclass(frozen=True)
class Command:
    """一条一级命令的元数据。

    domain     贡献该命令的域（tools/<域>/commands/<模块>.py 的目录名）
    name       动词名，用户敲的词（来自模块的 NAME）
    summary    一行说明，进 ``psc --help``
    usage      带参数的用法示例，进 ``psc help <name>``
    detail     命令级 help 正文（多行）
    handler    实现入口 ``(argv: list[str], repo_root: Path) -> int``，调用时才 import
    hidden     True 时不进 ``psc --help``（内部接口，如 prepare）
    phase      实现阶段：1 = 本 Phase 已可用；3/4 = 后续期，调用给出提示
    flags      该命令支持的 flag 摘要，进命令级 help
    """

    domain: str
    name: str
    summary: str
    usage: str
    detail: str
    handler: Callable[..., int] | None = None
    hidden: bool = False
    phase: int = 1
    flags: tuple[str, ...] = field(default_factory=tuple)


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


def _handler(domain: str, module: str) -> Callable[..., int]:
    """命令实现延迟 import：help、列表与未命中的分发都不装载命令模块。"""

    def run(argv: list[str], repo_root: Path) -> int:
        tools = str(TOOLS_DIR)
        if tools not in sys.path:
            sys.path.insert(0, tools)
        mod = importlib.import_module(f"{domain}.commands.{module}")
        return int(mod.run(argv, repo_root))

    run.__name__ = f"{domain}.commands.{module}.run"
    return run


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
        commands[name] = Command(
            domain=domain,
            name=name,
            summary=str(meta.get("SUMMARY", "")),
            usage=str(meta.get("USAGE", "")),
            detail=str(meta.get("DETAIL", "")),
            handler=_handler(domain, path.stem),
            hidden=bool(meta.get("HIDDEN", False)),
            phase=int(meta.get("PHASE", 1)),  # type: ignore[arg-type]
            flags=tuple(meta.get("FLAGS", ())),  # type: ignore[arg-type]
        )
    return commands


COMMANDS: dict[str, Command] = _build()


def visible_commands() -> list[Command]:
    """``psc --help`` 里列出的命令（隐藏内部接口）。"""
    return [c for c in COMMANDS.values() if not c.hidden]


def get(name: str) -> Command | None:
    return COMMANDS.get(name)
