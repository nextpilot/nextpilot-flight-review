#!/usr/bin/env python3
"""setup 组件注册守卫：``ToolBase`` 子类的自描述与清单对齐。

组件继承 ``runtime.toolchain.core.ToolBase`` 即在 ``tools/setup`` 里被发现（``ToolRegistry.load``
把目录 import 一遍），没有注册表文件要维护。本守卫校验：

- ``setup/`` 下每个 py（除骨架 ``__init__.py``）定义一个 ``ToolBase`` 子类，文件名 ↔ 组件一一对应；
- ``name`` 与文件名一致且不重名；
- ``stage`` 取 ``STAGES`` 之一、``category`` 取 ``CATEGORIES`` 之一，空表示不参与（系统组件、挂载类）；
- 露面的组件（``visible``）在 ``toolchain.json`` 里有版本项，清单里的每个键也都有组件；
- 私有开关（``cli_flags``）以 ``--`` 开头且全局不重名——重名会让门面里后挂的覆盖前面的。
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from runtime.checker import CheckContext, CheckerBase, Result, make_failed, make_passed  # noqa: E402
from runtime.toolchain.core import CATEGORIES, STAGES, ToolBase, ToolRegistry  # noqa: E402
from runtime.toolchain.manifest import DepsManifest  # noqa: E402

SETUP_DIR = Path(__file__).resolve().parents[1] / "setup"

#: 只走系统包管理器的下载源：版本由发行版决定，不钉在 toolchain.json 里。
SYSTEM_SOURCE_KINDS = frozenset({"apt"})


class ToolchainRegistry(CheckerBase):
    """组件类与 toolchain.json 的对齐守卫。"""

    name = "toolchain-registry"
    category = "guard"
    description = "setup 组件注册守卫：ToolBase 子类自描述齐全、文件名与组件名一致、清单与组件互相对齐"
    stages = ("commit", "push", "ci")

    def check(self, ctx: CheckContext, args: argparse.Namespace) -> Result:
        problems = self.problems()
        if problems:
            for problem in problems:
                print(f"[FAIL] {problem}")
            return make_failed(f"{len(problems)} 处组件注册问题")
        tools = self.tools()
        return make_passed(f"{len(tools)} 个组件，自描述/文件名/清单对齐齐全")

    @staticmethod
    def tools() -> dict[str, type[ToolBase]]:
        """先把 setup/ 下的组件 import 一遍，再按注册表取全部直系子类。"""
        ToolRegistry.load(SETUP_DIR)
        return {t.name: t for t in ToolBase.__subclasses__()}

    def problems(self) -> list[str]:
        out: list[str] = []
        for problem in ToolRegistry.load(SETUP_DIR):
            out.append(f"{problem.path.name}: 加载失败 {problem.error}")

        tools = self.tools()
        owners: dict[str, list[str]] = {}
        for cls in ToolBase.__subclasses__():
            owners.setdefault(cls.name, []).append(cls.__module__)

        for name, modules in owners.items():
            if len(modules) > 1:
                out.append(f"{name}: 组件名重复（{', '.join(sorted(modules))}）")

        declared = {path.stem for path in SETUP_DIR.glob("*.py") if path.name != "__init__.py"}
        for stem in sorted(declared - set(tools)):
            out.append(f"{stem}.py: 没有 ToolBase 子类（漏继承基类，或组件名与文件名不一致）")
        for name in sorted(set(tools) - declared):
            out.append(f"{name}: 组件不在 setup/ 下的同名文件里（{tools[name].__module__}）")

        for name, cls in sorted(tools.items()):
            if cls.stage and cls.stage not in STAGES:
                out.append(f"{name}.stage={cls.stage!r}: 不在 STAGES {STAGES} 里")
            if cls.category and cls.category not in CATEGORIES:
                out.append(f"{name}.category={cls.category!r}: 不在 CATEGORIES {CATEGORIES} 里")

        out.extend(self.find_manifest_problems(tools))

        flags: dict[str, str] = {}
        for name, cls in sorted(tools.items()):
            for flag, _text, _env in getattr(cls, "cli_flags", ()):
                if not flag.startswith("--"):
                    out.append(f"{name}.cli_flags: {flag!r} 不是 -- 开头的长开关")
                seen = flags.get(flag)
                if seen:
                    out.append(f"{name}.cli_flags: {flag} 与 {seen} 重名")
                flags[flag] = name
        return out

    @staticmethod
    def find_manifest_problems(tools: dict[str, type[ToolBase]]) -> list[str]:
        """清单与组件两边对齐：清单里的每个键要有实现，受管下载的组件要有清单项。

        豁免只有一类：声明了 ``apt`` 下载源的组件走发行版源、不钉版本（apt 自己就是包管理器），
        清单天然没有它的版本项。系统组件（gcc/git/msvc）不声明下载源，也不要求清单项。
        """
        out: list[str] = []
        try:
            entries = DepsManifest.get_toolchains()
        except RuntimeError as exc:
            return [f"toolchain.json: {exc}"]
        for name in sorted(set(entries) - set(tools)):
            out.append(f"toolchain.json 的 {name}: 没有对应的组件类")
        for name, cls in sorted(tools.items()):
            kinds = set(getattr(cls.download_sources, "urls", {}))
            managed = kinds - SYSTEM_SOURCE_KINDS
            if managed and name not in entries:
                out.append(f"{name}: 声明了下载源 {sorted(managed)} 但 toolchain.json 没有版本项")
        return out


if __name__ == "__main__":
    raise SystemExit(ToolchainRegistry().main())
