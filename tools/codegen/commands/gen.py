"""gen 命令 —— 生成脚本在本域（tools/codegen/），统一入口待脚本协议一致后接入。"""

from __future__ import annotations

from pathlib import Path

from runtime.log import get_logger

NAME = "gen"
SUMMARY = "代码生成（seed-flights / metadata 等）"
USAGE = "psc gen <target> [--kind …]"
DETAIL = (
    "按目标生成代码或元数据；生成脚本已在 tools/codegen/（seed-flights、\n"
    "nmea/ubx/mavlink-metadata），统一入口待这些脚本协议一致后接入。"
)
FLAGS = ("--kind …",)
PHASE = 3

HINT = "python3 tools/codegen/gen-seed-flights.py 或 tools/codegen/*-metadata.py"

log = get_logger("gen")


def run(argv: list[str], repo_root: Path) -> int:
    log.error(f"``psc gen`` 的统一入口计划在 Phase {PHASE} 迁入；当前可用：{HINT}。")
    return 2
