#!/usr/bin/env python3
"""psc 一级命令注册守卫：命令是继承 ``Command`` 的类，住在各自域里。

一级命令由各域贡献（命令类就写在它干活的脚本里），psc 只做发现与分发。
本守卫查 ``Command.registry`` 这套运行时真对象（类在 import 时自注册），拦住这几类退步：

- 命令回流 ``tools/psc/commands/``（psc 不持有任何一级命令）；
- 类缺 ``name`` / ``summary``，或 ``phase`` / ``hidden`` 类型不对；
- 命令名重复（重复会让注册表覆盖，用户敲到哪份实现取决于 import 顺序）；
- 类没实现 ``run(argv, repo_root)``，或既没 override ``parser`` 也没 ``configure``
  （``-h`` 的正文就是空壳）；
- 类体又写回 ``USAGE`` / ``DETAIL`` / ``FLAGS`` 这类手写 help：参数说明只认 parser。

判据是"和模板类比过之后是否换了实现"，所以混入、多层继承都由 Python 自己兜住，
不需要守卫猜哪些方法算继承来的。
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

_TOOLS = Path(__file__).resolve().parents[1]
if str(_TOOLS) not in sys.path:
    sys.path.insert(0, str(_TOOLS))

from runtime.checker import Checker  # noqa: E402
from runtime.command import Command  # noqa: E402
from runtime.result import Result, failed, passed  # noqa: E402
from runtime.scope import Context  # noqa: E402

# 已废弃的手写 help 字段：参数说明只认命令自己的 parser。
RETIRED = ("USAGE", "DETAIL", "FLAGS")
FORBIDDEN_DIR = Path("tools") / "psc" / "commands"


class PscRegistry(Checker):
    """一级命令类的自描述与契约完整性。"""

    name = "psc-registry"
    category = "guard"
    description = "psc 一级命令注册守卫：Command 子类自描述齐全、名字唯一、psc 不持有命令"
    stages = ("commit", "push", "ci")

    def check(self, ctx: Context, args: argparse.Namespace) -> Result:
        root = ctx.root
        problems: list[str] = []

        legacy = root / FORBIDDEN_DIR
        if legacy.is_dir():
            problems.append(f"{FORBIDDEN_DIR.as_posix()}：一级命令不许回流 psc 自身，命令类写在各自域的脚本里")

        # 守卫用与 psc 门面同一条发现路径：import 一遍，模板类自注册。
        from psc.registry import COMMANDS, PROBLEMS

        for problem in PROBLEMS:
            problems.append(f"{problem.path.name}：加载失败 {problem.error}")

        for name, cls in Command.registry.items():
            rel = _rel(root, cls)
            summary = str(getattr(cls, "summary", "") or "").strip()
            if not summary:
                problems.append(f"{rel}：{cls.__qualname__} 缺少 summary")
            if "phase" in cls.__dict__ and not isinstance(cls.__dict__["phase"], int):
                problems.append(f"{rel}：{cls.__qualname__} 的 phase 应为 int")
            if "hidden" in cls.__dict__ and not isinstance(cls.__dict__["hidden"], bool):
                problems.append(f"{rel}：{cls.__qualname__} 的 hidden 应为 bool")
            for field in RETIRED:
                if field in cls.__dict__:
                    problems.append(f"{rel}：{cls.__qualname__} 的 {field} 已废弃，参数说明由 parser 提供")
            if cls.run is Command.run:
                problems.append(f"{rel}：{cls.__qualname__} 缺少 run(argv, repo_root)")
            if cls.parser is Command.parser and cls.configure is Command.configure:
                problems.append(f"{rel}：{cls.__qualname__} 缺少 parser 或 configure（-h 会是空壳）")

        for name, first, second in Command.conflicts:
            problems.append(f"命令名 {name!r} 重复：{first.__qualname__} 与 {second.__qualname__}")

        if problems:
            for problem in problems:
                print(f"[FAIL] {problem}")
            return failed(f"{len(problems)} 处注册问题")
        domains = sorted({_rel(root, cls).split("/")[1] for cls in Command.registry.values()})
        return passed(f"{len(COMMANDS)} 个命令，来自 {', '.join(domains)}")


def _rel(root: Path, cls: type) -> str:
    file = sys.modules.get(cls.__module__)
    path = getattr(file, "__file__", "") or f"{cls.__qualname__}"
    try:
        return Path(path).resolve().relative_to(root).as_posix()
    except ValueError:
        return Path(path).name


if __name__ == "__main__":
    raise SystemExit(PscRegistry().main())
