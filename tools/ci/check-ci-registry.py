#!/usr/bin/env python3
"""ci 检查器注册守卫：``Checker`` 子类的元数据完整性。

检查器继承 ``runtime.checker.Checker`` 即注册（``__init_subclass__``），注册表
``Checker.registry`` 是唯一真源。本守卫 import 一遍 ``check-*.py``，校验：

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

_TOOLS = Path(__file__).resolve().parents[1]
if str(_TOOLS) not in sys.path:
    sys.path.insert(0, str(_TOOLS))

from ci_registry import CI_DIR, PROBLEMS, discover, issues, orphans  # noqa: E402
from runtime.checker import Checker  # noqa: E402
from runtime.result import Result, failed, passed  # noqa: E402
from runtime.scope import Context  # noqa: E402


class CIRegistry(Checker):
    """检查器类的自描述与阶段声明完整性。"""

    name = "ci-registry"
    category = "guard"
    description = "ci 检查器注册守卫：Checker 子类元数据齐全、短名与文件名一致、阶段合法"
    stages = ("commit", "push", "ci")

    def check(self, ctx: Context, args: argparse.Namespace) -> Result:
        metas = discover(CI_DIR)
        problems = list(issues(metas))
        for name in orphans(CI_DIR):
            problems.append(f"{name}: 引用了 Checker 却没有注册的检查器类（缺 name 或没继承 Checker）")
        for problem in PROBLEMS:
            problems.append(f"{problem.path.name}: 加载失败 {problem.error}")

        if problems:
            for problem in problems:
                print(f"[FAIL] {problem}")
            return failed(f"{len(problems)} 处注册问题")
        return passed(f"{len(metas)} 个检查器，元数据/短名/去向齐全")


if __name__ == "__main__":
    raise SystemExit(CIRegistry().main())
