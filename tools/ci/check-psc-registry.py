#!/usr/bin/env python3
"""psc 一级命令注册守卫：命令归各域 commands/、自描述齐全、命令名唯一。

一级命令由各域贡献（``tools/<域>/commands/<名>.py``），psc 只做发现与分发。
本守卫静态读 AST，不 import 命令模块，拦住四类退步：
命令回流 ``tools/psc/commands/``、元数据漏声明、文件名与 ``NAME`` 不一致、
命令名重复（重复会让注册表覆盖，用户敲到哪份实现取决于目录顺序），
以及缺 ``build_parser`` / ``run`` 两个契约（命令 help 与分发都靠它们）。

手写 ``USAGE`` / ``DETAIL`` / ``FLAGS`` 文本也算违规：参数说明由
``build_parser()`` 提供，另写一份就是两个真源。
"""

from __future__ import annotations

import argparse
import ast
import sys
from pathlib import Path

from ci_gate import add_common_args, context

CATEGORY = "guard"
DESCRIPTION = "psc 一级命令注册守卫：各域 commands/ 自描述齐全、名字唯一、psc 不持有命令"
STAGES = ("commit", "push", "ci")

REQUIRED_TEXT = ("NAME", "SUMMARY")
OPTIONAL_TYPED = {"PHASE": int, "HIDDEN": bool}
# 已废弃的手写 help 字段：参数说明只认 build_parser()。
RETIRED = ("USAGE", "DETAIL", "FLAGS")
NON_COMMANDS = {"common"}
FORBIDDEN_DIR = Path("tools") / "psc" / "commands"


def read_module(path: Path) -> tuple[dict[str, object], bool, bool]:
    """读模块顶层字面量赋值，并判断是否声明了 ``run`` 与 ``build_parser``。"""
    tree = ast.parse(path.read_text(encoding="utf-8"), filename=str(path))
    meta: dict[str, object] = {}
    has_run = False
    has_parser = False
    for node in tree.body:
        if isinstance(node, ast.Assign) and len(node.targets) == 1:
            target = node.targets[0]
            if isinstance(target, ast.Name):
                try:
                    meta[target.id] = ast.literal_eval(node.value)
                except ValueError:
                    continue
        elif isinstance(node, ast.FunctionDef) and node.name == "run":
            positional = len(node.args.posonlyargs) + len(node.args.args)
            has_run = positional >= 2
        elif isinstance(node, ast.FunctionDef) and node.name == "build_parser":
            has_parser = True
    return meta, has_run, has_parser


def main() -> int:
    parser = argparse.ArgumentParser(add_help=True)
    add_common_args(parser)
    args = parser.parse_args()
    ctx = context(args)

    root = ctx.root
    problems: list[str] = []

    legacy = root / FORBIDDEN_DIR
    if legacy.is_dir():
        problems.append(f"{FORBIDDEN_DIR.as_posix()}：一级命令不许回流 psc 自身，命令归各自域的 commands/")

    seen: dict[str, str] = {}
    total = 0
    for commands_dir in sorted((root / "tools").glob("*/commands")):
        if not commands_dir.is_dir():
            continue
        if not (commands_dir / "__init__.py").is_file():
            problems.append(f"{commands_dir.relative_to(root).as_posix()}：缺少 __init__.py，域不成包")
        for path in sorted(commands_dir.glob("*.py")):
            if path.stem.startswith("_") or path.stem in NON_COMMANDS:
                continue
            total += 1
            rel = path.relative_to(root).as_posix()
            meta, has_run, has_parser = read_module(path)
            for field in REQUIRED_TEXT:
                if not str(meta.get(field, "")).strip():
                    problems.append(f"{rel}：缺少 {field}")
            for field in RETIRED:
                if field in meta:
                    problems.append(f"{rel}：{field} 已废弃，参数说明由 build_parser() 提供")
            name = str(meta.get("NAME", "")).strip()
            if name:
                if path.stem != name:
                    problems.append(f"{rel}：文件名 {path.stem}.py 与 NAME={name!r} 不一致")
                if name in seen:
                    problems.append(f"{rel}：命令名 {name!r} 与 {seen[name]} 重复")
                else:
                    seen[name] = rel
            for field, kind in OPTIONAL_TYPED.items():
                if field in meta and not isinstance(meta[field], kind):
                    problems.append(f"{rel}：{field} 类型不对")
            if not has_run:
                problems.append(f"{rel}：缺少 def run(argv, repo_root)")
            if not has_parser:
                problems.append(f"{rel}：缺少 def build_parser(prog)")

    if problems:
        for problem in problems:
            print(f"[FAIL] {problem}")
        return 1
    domains = sorted({rel.split("/")[1] for rel in seen.values()})
    print(f"一级命令注册合规：{len(seen)} 个命令（扫描 {total} 个模块），来自 {', '.join(domains)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
