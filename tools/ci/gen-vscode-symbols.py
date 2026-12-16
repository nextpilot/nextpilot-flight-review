#!/usr/bin/env python3
"""生成 VSCode 基准符号清单（vendored，供 check-vscode-alignment.py 的符号对位使用）。

只导出「名字」，不含任何 VSCode 源码行：目的是让守卫能在不 clone VSCode 的前提下回答
「本仓这个类名/命令 id 在基准里到底存不存在」。清单内容分两类：

- `symbol <kind> <name>`：类、接口、函数、枚举、命名空间、类型别名、顶层常量的名字。
  收集 VSCode 自己的写法（export 与非 export 的模块级声明都收），因为 VSCode 里
  `class ConfigurationRegistry` 这类实现类并不 export，只收 export 会误判成自造名词。
- `cmd <id>`：命令 id。来源是注册点（registerCommand / registerAction / registerEditorCommand）、
  `id:` 字段（Action2 / EditorCommand）、`command:` 菜单引用、`*_ID` 常量，以及文件名
  含 Commands / Actions 的文件里的点分字面量。取宽不取窄——基准集窄了只会误报。

用法（在 VSCode 1.148.0 副本里执行，CI 与本地日常都不需要副本）：

    git clone --filter=blob:none --no-checkout --depth 1 --branch 1.148.0 https://github.com/microsoft/vscode.git vs
    git -C vs sparse-checkout init --cone
    git -C vs sparse-checkout set src/vs
    git -C vs read-tree -mu HEAD
    python3 tools/ci/gen-vscode-symbols.py --tree vs --out tools/ci/vscode-symbols-1.148.0.txt

维护规则：升级基准时整文件重新生成，禁止手工增删单行；重生成后必须重跑
check-vscode-alignment.py 并复核 tools/ci/vscode-symbol-baseline.txt。
"""

from __future__ import annotations

import argparse
import re
import sys
from collections import Counter
from pathlib import Path

BASELINE_COMMIT = "661626d0e72f97806550790a98fb87116c9db825"
BASELINE_VERSION = "1.148.0"

RE_DECLS = (
    ("class", re.compile(r"^(?:export\s+)?(?:declare\s+)?(?:abstract\s+)?class\s+([A-Za-z_$][\w$]*)")),
    ("interface", re.compile(r"^(?:export\s+)?interface\s+([A-Za-z_$][\w$]*)")),
    ("function", re.compile(r"^(?:export\s+)?(?:async\s+)?function\s+([A-Za-z_$][\w$]*)")),
    ("enum", re.compile(r"^(?:export\s+)?(?:const\s+)?enum\s+([A-Za-z_$][\w$]*)")),
    ("namespace", re.compile(r"^(?:export\s+)?(?:const\s+)?namespace\s+([A-Za-z_$][\w$]*)")),
    ("type", re.compile(r"^(?:export\s+)?(?:const\s+)?type\s+([A-Za-z_$][\w$]*)\s*=")),
    ("const", re.compile(r"^(?:export\s+)?const\s+([A-Za-z_$][\w$]*)")),
)

RE_CMD_REGISTER = re.compile(r"register\w*(?:Command|Action)\w*\(\s*['\"]([^'\"]+)['\"]")
RE_CMD_ID_FIELD = re.compile(r"\bid:\s*['\"]([a-z][\w-]*(?:\.[\w-]+)+)['\"]")
RE_CMD_CONST = re.compile(
    r"^\s*(?:export\s+)?const\s+[\w$]*(?:ID|ID_\w*|COMMAND\w*|CMD\w*|CommandI[Dd])\s*(?::[^=]+)?=\s*['\"]([a-z][\w-]*(?:\.[\w-]+)+)['\"]"
)
RE_CMD_MENU_REF = re.compile(r"\bcommand:\s*['\"]([a-z][\w-]*(?:\.[\w-]+)+)['\"]")
# 对象字面量里“名字: '点分 id'”的写法，VSCode 常用来列命令 id（如 FIND_IDS）。
RE_CMD_OBJ_PROP = re.compile(r"^\s*(?:readonly\s+)?[\w$]+\s*:\s*['\"]([a-z][\w-]*(?:\.[\w-]+)+)['\"]\s*,?\s*$")
RE_ANY_DOTTED = re.compile(r"['\"]([a-z][\w-]*(?:\.[\w-]+)+)['\"]")
COMMANDISH_FILE = re.compile(r"(?:Commands|Actions|Action)\.ts$")


def iter_sources(root: Path):
    for path in sorted(root.rglob("*.ts")):
        rel = path.relative_to(root).as_posix()
        if "/test/" in f"/{rel}" or rel.endswith(".test.ts") or rel.endswith(".d.ts"):
            continue
        yield path, rel


def main() -> int:
    parser = argparse.ArgumentParser(description="生成 VSCode 基准符号清单")
    parser.add_argument("--tree", required=True, help="VSCode 工作副本根目录（含 src/vs）")
    parser.add_argument("--out", required=True, help="输出清单路径")
    args = parser.parse_args()

    vsroot = Path(args.tree) / "src" / "vs"
    if not vsroot.is_dir():
        print(f"ERROR: 找不到 {vsroot}", file=sys.stderr)
        return 2

    symbols: set[tuple[str, str]] = set()
    commands: set[str] = set()
    files = 0
    for path, rel in iter_sources(vsroot):
        files += 1
        text = path.read_text(encoding="utf-8", errors="replace")
        has_action2 = "Action2" in text or "Command" in text
        commandish = bool(COMMANDISH_FILE.search(rel)) and "contribution" not in rel.lower()
        for line in text.splitlines():
            for kind, regex in RE_DECLS:
                match = regex.match(line)
                if match:
                    symbols.add((kind, match.group(1)))
            for regex in (RE_CMD_REGISTER, RE_CMD_CONST, RE_CMD_MENU_REF, RE_CMD_OBJ_PROP):
                for match in regex.finditer(line):
                    commands.add(match.group(1))
            if commandish:
                for match in RE_ANY_DOTTED.finditer(line):
                    commands.add(match.group(1))
            if has_action2:
                for match in RE_CMD_ID_FIELD.finditer(line):
                    commands.add(match.group(1))

    counts = Counter(kind for kind, _ in symbols)
    header = [
        "# VSCode 基准符号清单（vendored，供 check-vscode-alignment.py 的符号对位使用）",
        "#",
        f"# 基准提交：{BASELINE_COMMIT}",
        f"# 基准版本：{BASELINE_VERSION}（tag 1.148.0，与 AGENTS.md 的 VSCode 参考基线一节一致）",
        "# 内容：仅名字，不含任何 VSCode 源码行（microsoft/vscode 为 MIT；本文件是名字清单）。",
        f"# 覆盖：src/vs 全量 {files} 个 .ts；符号 {len(symbols)} 条、命令 id {len(commands)} 条。",
        "#   符号按 kind 分布：" + "、".join(f"{kind} {counts[kind]}" for kind, _ in sorted(counts.items())),
        "# 收录口径：模块级声明（export 与非 export 都收，VSCode 的实现类常不 export）；",
        "#   排除 test/ 目录、*.test.ts、*.d.ts。",
        "# 判据见 docs/design/vscode-alignment.md：本仓新增类名/命令 id 必须能在本清单找到同名物，",
        "#   否则要么改名归位，要么登记 tools/ci/vscode-symbol-baseline.txt。",
        "#",
        "# 生成命令（在 VSCode 副本内执行；CI 与本地日常都不需要副本）：",
        "#   git clone --filter=blob:none --no-checkout --depth 1 --branch 1.148.0 https://github.com/microsoft/vscode.git vs",
        "#   git -C vs sparse-checkout init --cone && git -C vs sparse-checkout set src/vs",
        "#   git -C vs read-tree -mu HEAD",
        "#   python3 tools/ci/gen-vscode-symbols.py --tree vs --out tools/ci/vscode-symbols-1.148.0.txt",
        "#",
        "# 维护规则：升级基准时整文件重新生成、禁止手工增删单行；重生成后必须重跑",
        "# check-vscode-alignment.py 并复核 tools/ci/vscode-symbol-baseline.txt。",
    ]
    body = [f"symbol\t{kind}\t{name}" for kind, name in sorted(symbols)]
    body += [f"cmd\t{cmd}" for cmd in sorted(commands)]

    out = Path(args.out)
    out.write_text("\n".join(header + body) + "\n", encoding="utf-8", newline="\n")
    print(f"符号 {len(symbols)} 条、命令 {len(commands)} 条 → {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
