#!/usr/bin/env python3
"""文档与注释写法守卫（AGENTS.md「文档与注释的写法（硬性）」前五条的机器侧）。

人的记忆靠不住，规则写进 AGENTS.md 之后仍会慢慢失效：改一次代码顺手补一句
「见某文档第几节」、把任务批次写进注释、把"以前是怎么错的"写进文档。这类文字
一旦进仓库就开始腐烂——节号随结构失效、批次代号在公开渠道查不到、历史叙事与
当前状态打架，后来者照着读就照着写错。

六条可机器判定的规则：

1. 不写章节号引用：出现 `§` 即失败。规则自身所在的文档（AGENTS.md、.claude/ 下）
   与检查器本身豁免，它们需要举反例。
2. 不引裸 PR 号：`PR497`、`PR #534` 这类写法在 main 上查不到上下文，一律失败。
3. 不留括号批次代号：`[W23b]`、`(D6)`、`（A4a）` 这种"一两个字母 + 数字"的括注是
   私有批次标记。`/W4` 这类编译选项带斜杠前缀，不算括注。
4. 不留裸 W 系列代号：`W7`、`W11`、`W53-G`；同样排除 `/W4` 形式的编译选项。
5. 不写历史叙事：`此前`、`曾经`、`踩过坑`、`第N仗`、`原写`。
6. 不留行首批次代号：注释行以 `D8：`、`BJ5：` 开头，等于把批次号写成段落标题。

命中即报 `文件:行: 规则` 并退出 1；全绿打印扫描规模退出 0。

用法：
    tools/ci/check-writing-hygiene.py                    # 全仓 git 跟踪的 md/源码/CMake
    tools/ci/check-writing-hygiene.py --include docs     # 只看某个子树

退出码：0 = 无违规；1 = 有违规；2 = 参数/环境问题。
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

# tools/ 进 sys.path：检查器模板在 runtime 底座里，脚本方式直跑也能 import。
_TOOLS = Path(__file__).resolve().parents[1]
if str(_TOOLS) not in sys.path:
    sys.path.insert(0, str(_TOOLS))

from runtime.checker import Checker  # noqa: E402
from runtime.result import Result, failed, passed  # noqa: E402
from runtime.scope import Context, select  # noqa: E402

# 规则文档需要写反例，检查器自己也要写模式串。
RULE_FILES = (
    "AGENTS.md",
    ".claude/rules/",
    ".claude/skills/",
    "tools/ci/check-writing-hygiene.py",
)

EXCLUDE = (
    "src/3rdparty/",
    "build/",
    "build-",
)

PATTERNS = (
    # 文件后缀 -> 参与扫描的 git ls-files 模式
    "*.md",
    "*.h",
    "*.hpp",
    "*.cpp",
    "*.cc",
    "*.rs",
    "*.cmake",
    # git pathspec 里裸 "CMakeLists.txt" 只匹配仓库根那一份，子目录要单独给通配。
    "CMakeLists.txt",
    "**/CMakeLists.txt",
    "*.py",
    "*.toml",
)

RULES: tuple[tuple[str, re.Pattern[str]], ...] = (
    ("章节号引用", re.compile(r"§")),
    ("裸 PR 号", re.compile(r"\bPR\s?#?\d{2,}\b")),
    (
        "括号批次代号",
        # 左边不许紧贴标识符：`if(WIN32)` 这类 CMake 调用不是括注。
        re.compile(r"(?<![A-Za-z_])[\[(（]\s*(?P<alias>[A-Z]{1,2}\d{1,2}[a-z]?)\s*[\])）]"),
    ),
    ("W 系列代号", re.compile(r"(?<![/\w])W\d{1,2}(?:-[A-Z0-9]{1,6})?\b")),
    ("历史叙事", re.compile(r"此前|曾经|踩过坑|第[一二三四五六]仗|原写")),
    (
        "行首批次代号",
        # 注释行以 "D8：""BJ5：" 开头，把批次号写成了段落标题。
        re.compile(r"^[\s/!*#-]*(?P<alias>[A-Z]{1,2}\d{1,2}[a-z]?)[：:]"),
    ),
)

# 括号里的真实术语，不算批次代号：F1..F24 这类按键名。
ALIAS_ALLOW = frozenset(f"F{index}" for index in range(1, 25))

# 行首代号里同样是术语的：P95 是分位点，PJ3/PJ4 是对照产品名。
LEAD_ALLOW = frozenset({"P95", "PJ3", "PJ4"})


def violation(path: str, lineno: int, rule: str, text: str) -> str:
    return f"{path}:{lineno}: {rule}｜{text.strip()[:120]}"


def exempt(path: str) -> bool:
    return path == RULE_FILES[0] or any(path.startswith(prefix) for prefix in RULE_FILES[1:])


def scan(path: Path, rel: str) -> list[str]:
    if not path.is_file():
        # 本次改动删除的文件没有可校验的文本。
        return []
    try:
        lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
    except OSError as exc:
        return [f"{rel}: 读取失败（{exc}）"]
    found: list[str] = []
    for lineno, line in enumerate(lines, 1):
        for name, pattern in RULES:
            match = pattern.search(line)
            if not match:
                continue
            if name == "行首批次代号" and match.group("alias") in LEAD_ALLOW:
                continue
            if name == "括号批次代号":
                alias = match.group("alias")
                if alias in ALIAS_ALLOW:
                    continue
                # 允许 "W11" 这种本身要被第 4 条抓的写法进括号：第 4 条会报，不重复计。
                if re.fullmatch(r"W\d{1,2}[a-z]?", alias):
                    continue
            found.append(violation(rel, lineno, name, line))
    return found


class WritingHygiene(Checker):
    """文档与注释的写法铁律（机器可判定的六条）。"""

    name = "writing-hygiene"
    category = "guard"
    description = "文档与注释写法守卫（写法铁律前五条的机器侧）"
    stages = ("develop", "push", "ci")

    def check(self, ctx: Context, args: argparse.Namespace) -> Result:
        files = select(ctx, *PATTERNS, exclude=EXCLUDE, fallback_all=True)
        files = [f for f in files if not exempt(f)]
        bad: list[str] = []
        for rel in files:
            bad.extend(scan(ctx.root / rel, rel))

        if bad:
            print(f"[writing-hygiene] {len(bad)} 处违反写法规则：", file=sys.stderr)
            for item in bad:
                print(f"  {item}", file=sys.stderr)
            print(
                "规则见根 AGENTS.md「文档与注释的写法」：章节号/批次代号/裸 PR 号/历史叙事都不进仓库，"
                "要指路就写机器真源路径或真实 issue/PR 链接。",
                file=sys.stderr,
            )
            return failed(f"{len(bad)} 处违反写法规则")
        return passed(f"{len(files)} 个文件，写法规则全部通过")


if __name__ == "__main__":
    raise SystemExit(WritingHygiene().main())
