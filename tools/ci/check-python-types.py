#!/usr/bin/env python3
"""Python 类型守卫：mypy 按 `mypy.ini` 声明的范围检查，与 CI 的 python (mypy) 同一条腿。

    tools/ci/check-python-types.py                按 mypy.ini 全量检查
    psc check-python-types                        同上；`psc check --stage ci` 也会跑到它

为什么进门禁：mypy 只挂在 CI 上时，本地 push 阶段全绿也可能红在 CI，失败点还离改动很远。
本检查器只做「跑 mypy + 归一结论」，范围与配置不在这里：`mypy.ini` 是唯一真源
（`src/3rdparty` 里的第三方脚本不在门禁内，也在那份配置里写）。

退出码：0 通过；2 没装 mypy（自报跳过，环境问题不算类型错误）；3 类型错误。
"""

from __future__ import annotations

import argparse
import os
import sys
from pathlib import Path

# tools/ 进 sys.path：检查器模板在 runtime 底座里，脚本方式直跑也能 import。
if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from runtime import proc  # noqa: E402
from runtime.checker import (  # noqa: E402
    CheckContext,
    CheckerBase,
    Result,
    make_failed,
    make_passed,
    make_skipped,
)
from runtime.env import find_command, get_python  # noqa: E402

#: 类型检查的预算：全仓 95 个文件、增量缓存下亚十秒，冷启动也就几十秒。
TIMEOUT = 600

#: 结论里带几行 mypy 输出：够看出是什么错，又不把整份报告糊到门禁日志里。
TAIL_LINES = 30


def find_mypy() -> list[str]:
    """mypy 的定位顺序：``PS_MYPY`` → PATH → 受管解释器的 ``-m mypy``。

    与 ``check-format`` 找 ruff 同一条口径：受管 venv 里的那份由 which 命中，
    命中不到时退回解释器模块方式，不猜安装位。
    """
    value = os.environ.get("PS_MYPY", "").strip()
    if value and Path(value).is_file():
        return [value]
    found = find_command("mypy")
    if found:
        return [found]
    interpreter = get_python()
    if interpreter:
        probe = proc.run([interpreter, "-m", "mypy", "--version"], capture_output=True, text=True)
        if probe.returncode == 0:
            return [interpreter, "-m", "mypy"]
    return []


class PythonTypes(CheckerBase):
    """mypy 门禁：范围与开关全在 mypy.ini，这里不自带一份参数清单。"""

    name = "python-types"
    category = "analyze"
    description = "Python 类型守卫：mypy 按 mypy.ini 全量检查（与 CI 的 python (mypy) 同一口径）"
    stages = ("ci",)

    def check(self, ctx: CheckContext, args: argparse.Namespace) -> Result:
        cmd = find_mypy()
        if not cmd:
            return make_skipped("没有 mypy：psc install python 装受管 venv（requirements.txt 里钉了版本）")
        result = proc.run(
            cmd,
            root=ctx.root,
            capture_output=True,
            text=True,
            timeout=TIMEOUT,
        )
        output = f"{result.stdout}\n{result.stderr}".strip()
        if result.returncode == 0:
            return make_passed(output.splitlines()[-1] if output else "类型检查通过")
        lines = output.splitlines()
        if lines:
            print("\n".join(lines[-TAIL_LINES:]))
        return make_failed(f"mypy 报错（exit={result.returncode}），完整输出见上方尾 {TAIL_LINES} 行")


if __name__ == "__main__":
    raise SystemExit(PythonTypes().main())
