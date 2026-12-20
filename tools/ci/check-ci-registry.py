#!/usr/bin/env python3
"""ci 检查器注册守卫：``CheckerBase`` 子类的元数据完整性。

检查器继承 ``runtime.checker.CheckerBase`` 即注册（``__init_subclass__``），注册表
``CheckerBase.registry`` 是唯一真源。本守卫 import 一遍 ``check-*.py``，校验：

- ``name`` 与文件名一致（``check-foo.py`` ↔ ``name = "foo"``）且不重名；
- ``category`` 属于 guard / format / shell / build / analyze；
- ``description`` 不为空（进 ``psc check --list``）；
- ``stages`` 的阶段名与动作合法；
- 检查器 import 不起来（语法错、依赖缺）本身就算失败——门禁缺项比跑错更危险。
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from runtime.checker import (  # noqa: E402
    CheckContext,
    CheckerBase,
    Result,
    discover,
    find_issues,
    find_orphans,
    make_failed,
    make_passed,
)

CI_DIR = Path(__file__).resolve().parent


class CIRegistry(CheckerBase):
    """检查器类的自描述与阶段声明完整性。"""

    name = "ci-registry"
    category = "guard"
    description = "ci 检查器注册守卫：CheckerBase 子类元数据齐全、短名与文件名一致、阶段合法"
    stages = ("commit", "push", "ci")

    def check(self, ctx: CheckContext, args: argparse.Namespace) -> Result:
        metas, load_problems = discover(CI_DIR)
        problems = list(find_issues(metas)) + [f"{p.path.name}: 加载失败 {p.error}" for p in load_problems]
        for name in find_orphans(CI_DIR):
            problems.append(f"{name}: 引用了 CheckerBase 却没有注册的检查器类（缺 name 或没继承 CheckerBase）")

        if problems:
            for problem in problems:
                print(f"[FAIL] {problem}")
            return make_failed(f"{len(problems)} 处注册问题")
        return make_passed(f"{len(metas)} 个检查器，元数据/短名/去向齐全")


if __name__ == "__main__":
    raise SystemExit(CIRegistry().main())
