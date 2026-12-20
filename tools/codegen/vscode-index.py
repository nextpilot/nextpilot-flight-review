#!/usr/bin/env python3
"""重算 VSCode 基准逐文件索引：目录集 + 每个 .ts 声明的符号与命令 id（基准 1.148.0）。

只在升级基准时执行；门禁审计（``check-vscode-alignment.py``）只读产物，不碰这里的正则。
索引里只有目录名、名字与名字所在文件，不含 VSCode 源码行（microsoft/vscode 为 MIT）。

跑法（在一个 1.148.0 的 VSCode 副本里）：

    git clone --filter=blob:none --no-checkout --depth 1 --branch 1.148.0 \
        https://github.com/microsoft/vscode.git vs
    git -C vs sparse-checkout init --cone && git -C vs sparse-checkout set src/vs
    git -C vs read-tree -mu HEAD
    psc gen vscode-index --tree vs

收录口径：模块级 ``class/interface/function/enum/namespace/type/const`` 声明，export 与
非 export 都收；命令 id 取注册点、``id:`` 字段、``command:`` 菜单引用、``*_ID`` 常量、
对象字面量点分 id 与 Commands/Actions 文件名里的点分字面量；排除 ``test/``、
``*.test.ts``、``*.d.ts``。整份一次重生成，禁止手改单行。
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from collections import Counter
from pathlib import Path

#: 基准树在索引里的根，与 src/minimal 的对位子树同一套路径
VSCODE_ROOT = "src/vs"
#: 索引产物：门禁从这里读，重生成也默认写这里
INDEX_FILE = "tools/ci/vscode-alignment-index-1.148.0.json"

# 基准身份：索引里记下这份产物对应哪棵树，门禁报错时能说清「为什么按这版比」

INDEX_SCHEMA = 1
BASELINE_REPO = "microsoft/vscode"
BASELINE_COMMIT = "661626d0e72f97806550790a98fb87116c9db825"
BASELINE_VERSION = "1.148.0"
BASELINE_ROOT = VSCODE_ROOT

RE_TS_DECL = (
    ("class", re.compile(r"^(?:export\s+)?(?:declare\s+)?(?:abstract\s+)?class\s+([A-Za-z_$][\w$]*)")),
    ("interface", re.compile(r"^(?:export\s+)?interface\s+([A-Za-z_$][\w$]*)")),
    ("function", re.compile(r"^(?:export\s+)?(?:async\s+)?function\s+([A-Za-z_$][\w$]*)")),
    ("enum", re.compile(r"^(?:export\s+)?(?:const\s+)?enum\s+([A-Za-z_$][\w$]*)")),
    ("namespace", re.compile(r"^(?:export\s+)?(?:const\s+)?namespace\s+([A-Za-z_$][\w$]*)")),
    ("type", re.compile(r"^(?:export\s+)?(?:const\s+)?type\s+([A-Za-z_$][\w$]*)\s*=")),
    ("const", re.compile(r"^(?:export\s+)?const\s+([A-Za-z_$][\w$]*)")),
)
RE_TS_CMD_REGISTER = re.compile(r"register\w*(?:Command|Action)\w*\(\s*['\"]([^'\"]+)['\"]")
RE_TS_CMD_ID_FIELD = re.compile(r"\bid:\s*['\"]([a-z][\w-]*(?:\.[\w-]+)+)['\"]")
RE_TS_CMD_CONST = re.compile(
    r"^\s*(?:export\s+)?const\s+[\w$]*(?:ID|ID_\w*|COMMAND\w*|CMD\w*|CommandI[Dd])\s*(?::[^=]+)?=\s*['\"]([a-z][\w-]*(?:\.[\w-]+)+)['\"]"
)
RE_TS_CMD_MENU_REF = re.compile(r"\bcommand:\s*['\"]([a-z][\w-]*(?:\.[\w-]+)+)['\"]")
# 对象字面量里“名字: '点分 id'”的写法，VSCode 常用来列命令 id（如 FIND_IDS）。
RE_TS_CMD_OBJ_PROP = re.compile(r"^\s*(?:readonly\s+)?[\w$]+\s*:\s*['\"]([a-z][\w-]*(?:\.[\w-]+)+)['\"]\s*,?\s*$")
RE_TS_ANY_DOTTED = re.compile(r"['\"]([a-z][\w-]*(?:\.[\w-]+)+)['\"]")
COMMANDISH_FILE = re.compile(r"(?:Commands|Actions|Action)\.ts$")


def iter_ts_sources(vsroot: Path):
    for path in sorted(vsroot.rglob("*.ts")):
        rel = path.relative_to(vsroot).as_posix()
        if "/test/" in f"/{rel}" or rel.endswith(".test.ts") or rel.endswith(".d.ts"):
            continue
        yield path, rel


def scan_ts_file(path: Path, rel: str) -> tuple[dict[str, list[str]], list[str]]:
    """扫一个基准 .ts，返回（按 kind 的声明名，命令 id）。"""
    text = path.read_text(encoding="utf-8", errors="replace")
    has_action2 = "Action2" in text or "Command" in text
    commandish = bool(COMMANDISH_FILE.search(rel)) and "contribution" not in rel.lower()
    symbols: dict[str, set[str]] = {}
    commands: set[str] = set()
    for line in text.splitlines():
        for kind, regex in RE_TS_DECL:
            match = regex.match(line)
            if match:
                symbols.setdefault(kind, set()).add(match.group(1))
        for regex in (RE_TS_CMD_REGISTER, RE_TS_CMD_CONST, RE_TS_CMD_MENU_REF, RE_TS_CMD_OBJ_PROP):
            for match in regex.finditer(line):
                commands.add(match.group(1))
        if commandish:
            for match in RE_TS_ANY_DOTTED.finditer(line):
                commands.add(match.group(1))
        if has_action2:
            for match in RE_TS_CMD_ID_FIELD.finditer(line):
                commands.add(match.group(1))
    return {kind: sorted(names) for kind, names in symbols.items()}, sorted(commands)


def dump_index(payload: dict, files: dict[str, dict]) -> str:
    """按「一个基准文件一行」输出：JSON 合法，同时保持逐文件可读、可 diff。"""
    lines = ["{"]
    for key in ("schema", "baseline", "counts", "note"):
        lines.append(f"  {json.dumps(key)}: {json.dumps(payload[key], ensure_ascii=False, sort_keys=True)},")
    lines.append('  "dirs": [')
    entries_dirs = payload["dirs"]
    for index, item in enumerate(entries_dirs):
        tail = "" if index == len(entries_dirs) - 1 else ","
        lines.append(f"    {json.dumps(item, ensure_ascii=False)}{tail}")
    lines.append("  ],")
    lines.append('  "files": {')
    entries = list(files.items())
    for index, (rel, body) in enumerate(entries):
        tail = "" if index == len(entries) - 1 else ","
        lines.append(
            f"    {json.dumps(rel, ensure_ascii=False)}: {json.dumps(body, ensure_ascii=False, sort_keys=True)}{tail}"
        )
    lines.append("  }")
    lines.append("}")
    return "\n".join(lines) + "\n"


def run_gen(tree: str, out: str) -> int:
    """从 VSCode 副本重算逐文件索引 JSON；基准目录不存在即环境问题（退 2）。"""
    vsroot = Path(tree) / BASELINE_ROOT
    if not vsroot.is_dir():
        print(f"ERROR: 找不到 {vsroot}（--tree 应指向含 {BASELINE_ROOT} 的 VSCode 副本根目录）", file=sys.stderr)
        return 2

    files: dict[str, dict] = {}
    all_names: set[str] = set()
    all_commands: set[str] = set()
    kinds: Counter = Counter()
    for path, rel in iter_ts_sources(vsroot):
        symbols, commands = scan_ts_file(path, rel)
        body: dict[str, object] = {}
        if commands:
            body["commands"] = commands
        if symbols:
            body["symbols"] = symbols
        files[f"{BASELINE_ROOT}/{rel}"] = body
        for kind, names in symbols.items():
            all_names.update(names)
            kinds[kind] += len(names)
        all_commands.update(commands)

    dirs = sorted(
        {f"{BASELINE_ROOT}/{path.relative_to(vsroot).as_posix()}" for path in vsroot.rglob("*") if path.is_dir()}
    )

    payload = {
        "schema": INDEX_SCHEMA,
        "baseline": {
            "commit": BASELINE_COMMIT,
            "repo": BASELINE_REPO,
            "root": BASELINE_ROOT,
            "tag": BASELINE_VERSION,
        },
        "counts": {
            "by_kind": {kind: kinds[kind] for kind in sorted(kinds)},
            "commands": len(all_commands),
            "dirs": len(dirs),
            "files": len(files),
            "symbols": len(all_names),
        },
        "dirs": dirs,
        "note": (
            "生成物，禁止手工编辑：重生成命令见 tools/codegen/vscode-index.py 文档串与 "
            "docs/develop/push-gate.md。内容仅目录、名字与名字所在文件，不含 VSCode 源码行"
            "（microsoft/vscode 为 MIT）。"
        ),
    }

    target = Path(out)
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text(dump_index(payload, files), encoding="utf-8", newline="\n")
    print(
        f"基准目录 {len(dirs)} 个、.ts {len(files)} 个、名字 {len(all_names)} 条（"
        + "、".join(f"{kind} {kinds[kind]}" for kind in sorted(kinds))
        + f"）、命令 id {len(all_commands)} 条 → {target}"
    )

    return 0


def main(argv: list[str] | None = None) -> int:
    """命令行入口：``--tree`` 是 VSCode 副本根（含 src/vs），``--out`` 缺省写回仓库索引。"""
    ap = argparse.ArgumentParser(description="重算 VSCode 基准逐文件索引")
    ap.add_argument("--tree", required=True, help="VSCode 工作副本根目录（含 src/vs）")
    ap.add_argument("--out", default=INDEX_FILE, help=f"索引输出路径（默认 {INDEX_FILE}）")
    args = ap.parse_args(argv)
    return run_gen(args.tree, args.out)


if __name__ == "__main__":
    raise SystemExit(main())
