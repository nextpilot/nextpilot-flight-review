"""检查结果三态 + 旧脚本退出码映射 —— 检查器与门禁共用的出参契约。

原在 ``tools/ci/ci_protocol.py``。检查器（命令级）与门禁调度器都要用它，
属于平级底座的契约，不归门禁私有。

``Result`` 只有三态 pass / fail / skip，门禁不靠 exit code 2/3 猜语义；
仍用 argparse 脚本形态的检查器由 :func:`result_from_exit` 统一映射。

语言说明：本模块纯 Python，无对应 C++ 对位概念；stdlib dataclass 是底座，
不算三方依赖，故无需豁免注释。
"""

from __future__ import annotations

from dataclasses import dataclass, field
from typing import Literal

Status = Literal["pass", "fail", "skip"]

# 旧脚本退出码约定（保持历史语义不变）：
#   0  = 通过
#   2  = 检查器自报"本次无事可做 / 环境不满足" → skip
#   3  = 配置错误（台账/索引写错）→ fail，不按跳过处理
#   其余 = 失败
# argparse 自己的参数错误也是 2，靠 USAGE_ERROR_MARKERS 在门面里识别后按 fail 处理，
# 这一层只做「退出码 → 三态」的纯映射，参数错误由调用方先判掉。
EXIT_PASS = 0
EXIT_SKIP = 2
EXIT_CONFIG_ERROR = 3


@dataclass(frozen=True)
class Result:
    """一次检查的结果。

    status   pass / fail / skip 三态之一
    message  一行摘要，进门面的 [ok] / [FAIL] / [skip] 输出
    details  多行细节（失败时的日志尾部、跳过的理由等）
    """

    status: Status
    message: str = ""
    details: tuple[str, ...] = field(default_factory=tuple)

    @property
    def passed(self) -> bool:
        return self.status == "pass"

    @property
    def skipped(self) -> bool:
        return self.status == "skip"

    @property
    def failed(self) -> bool:
        return self.status == "fail"

    @property
    def exit_code(self) -> int:
        """独立执行时的退出码（pass 0 / skip 2 / fail 1）。"""
        if self.status == "pass":
            return EXIT_PASS
        return EXIT_SKIP if self.status == "skip" else 1


def passed(message: str = "", details: tuple[str, ...] = ()) -> Result:
    return Result("pass", message, details)


def failed(message: str = "", details: tuple[str, ...] = ()) -> Result:
    return Result("fail", message, details)


def skipped(message: str = "", details: tuple[str, ...] = ()) -> Result:
    return Result("skip", message, details)


def result_from_exit(rc: int, *, message: str = "", details: tuple[str, ...] = ()) -> Result:
    """旧脚本退出码 → Result（保持历史语义）。

    rc == 0                  → pass
    rc == 2                  → skip（调用方须先用 USAGE_ERROR_MARKERS 排除参数错误）
    rc == 3                  → fail（配置错误，不按跳过）
    rc == 127 / 124          → fail（缺命令 / 超时）
    其余                     → fail
    """
    if rc == EXIT_PASS:
        return passed(message, details)
    if rc == EXIT_SKIP:
        return skipped(message or "检查器自报跳过", details)
    return failed(message, details)
