#!/usr/bin/env python3
"""文档/注释漂移守卫：防止「基准路径写错、已删类型复活、豁免登记漂移」。

这是 minimal 1:1 铁律的第三道机器契约（另两道是架构契约 + Workbench 守卫）：
本仓最大的漂移温床不是代码，而是文档/注释里失效的 `vs/<path>:<line>` 引用、
已按铁律删除却被引用的旧类型、以及与豁免表不一致的豁免声明。文档错了，
后续 AI 照着写就必错——故把这些约束固化为机器校验。

三道校验：
1. 已删类型黑名单：活代码（剥注释后）出现已删类型 → FAIL。文档/注释里带
   “已删除/并入/并入自/无对位/曾” 等历史说明语境的引用不算违规（那些是
   解释来龙去脉的合法文字）。
2. 基准路径校验：md + 代码注释里的 `vs/<path>:<line>`，核对基准副本文件存在
   且行号不越界。基准副本通过 `PS_VSCODE_BASE` 指定，默认 `/tmp/vscode-1148/src/vs`；
   CI 无基准副本时降级为 SKIP（只提示，不 FAIL），避免误伤。
3. 豁免登记单一事实源：活代码里 `1TO1-EXEMPT:<标记>` 注释声明的豁免，必须能在
   `docs/design/vscode-alignment.md` 找到该标记，防止代码里私自开豁免而豁免表不登记。

范围：全仓 git 跟踪的 md / h / cpp（与 check-doc-links.py 同一口径，排除 3rdparty/build）。
退出码：0 = 无违规；1 = 有 FAIL；2 = 环境/参数问题。
"""

from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys
from pathlib import Path

# tools/ 进 sys.path：检查器模板在 runtime 底座里，脚本方式直跑也能 import。
_TOOLS = Path(__file__).resolve().parents[1]
if str(_TOOLS) not in sys.path:
    sys.path.insert(0, str(_TOOLS))

from runtime.checker import Checker  # noqa: E402
from runtime.result import Result, failed, passed  # noqa: E402
from runtime.scope import Context  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_VSCODE_BASE = "/tmp/vscode-1148/src/vs"
ALIGNMENT_DOC = "docs/design/vscode-alignment.md"
EXCLUDE_PREFIXES = ("src/3rdparty/", "build", ".git/")

# 已按铁律删除的类型：活代码里不得再作为类型引用。文档/注释的历史说明放行。
REMOVED_TYPES = (
    "ResourceRef",
    "ContributionParser",
    "IThemeTokensService",
    "ViewRegistry",
    "ContributesDoc",
    # 手写文本编辑器整条线退役后的已删类型/死 viewType：活代码复活即违规。
    # 前两个是类型名；最后一个是字符串 viewType（词边界命中字符串字面量，抓死配置回潮）。
    # TextFileEditor 不在此列：它是基准 vs/workbench/contrib/files/browser/editors/textFileEditor.ts
    # 的原名，现由 Scintilla 承载并按基准重建，与退役的手写实现不同源。
    "AbstractTextEditor",
    "TextFileInput",
    "workbench.editor.text",
)
# 历史说明语境词：同一行出现这些词，视为在解释“已删除/并入/曾存在”，不判违规。
HISTORY_CONTEXT = ("已删除", "已按铁律删除", "并入", "曾", "无 VSCode 对位", "无对位", "不再", "遗留")

LINE_COMMENT_RE = re.compile(r"//[^\n]*")
BLOCK_COMMENT_RE = re.compile(r"/\*.*?\*/", re.S)
VS_REF_RE = re.compile(r"(vs/[A-Za-z0-9_./-]+\.(?:ts|cpp|h)):(\d+)")
EXEMPT_MARK_RE = re.compile(r"1TO1-EXEMPT:([A-Za-z0-9_\-]+)")

FAIL = 0


def fail(message: str) -> None:
    global FAIL
    print(f"FAIL: {message}")
    FAIL = 1


def warn(message: str) -> None:
    print(f"WARN: {message}")


def strip_comments(text: str) -> str:
    text = BLOCK_COMMENT_RE.sub("", text)
    return LINE_COMMENT_RE.sub("", text)


def tracked_files(suffixes: tuple[str, ...]) -> list[Path]:
    result = subprocess.run(
        ["git", "-c", "core.quotePath=false", "ls-files", "-z"],
        cwd=ROOT,
        capture_output=True,
        check=False,
    )
    files: list[Path] = []
    for raw in result.stdout.split(b"\0"):
        if not raw:
            continue
        rel = raw.decode("utf-8", "replace")
        if any(rel.startswith(p) for p in EXCLUDE_PREFIXES):
            continue
        if Path(rel).suffix in suffixes:
            path = ROOT / rel
            # 已暂存删除但未提交的文件仍在 git ls-files 里，工作区已无实体：跳过。
            if path.is_file():
                files.append(path)
    return files


def read(path: Path) -> str:
    return path.read_text(encoding="utf-8", errors="replace")


def rel(path: Path) -> str:
    try:
        return path.relative_to(ROOT).as_posix()
    except ValueError:
        return str(path)


def check_removed_types(code_files: list[Path]) -> None:
    """第 1 道：minimal 活代码里不得出现已删类型（作为类型名，非注释）。

    范围只限 src/minimal——铁律的管辖对象是这个通用工作台。contrib 业务层
    的 `registry::ViewRegistry` 是另一套活类型（业务视图注册），不在此列，
    否则误伤测试与业务代码。
    """
    minimal_root = ROOT / "src/minimal"
    for path in code_files:
        if minimal_root not in path.parents:
            continue
        live = strip_comments(read(path))
        for no, line in enumerate(live.splitlines(), 1):
            for typename in REMOVED_TYPES:
                # 词边界匹配，避免命中含该串的标识符；活代码里出现即违规。
                if re.search(rf"\b{re.escape(typename)}\b", line):
                    fail(f"{rel(path)}:{no}: minimal 活代码复活已删类型 {typename}: {line.strip()[:100]}")


def check_vs_refs(doc_files: list[Path], code_files: list[Path], base: Path) -> None:
    """第 2 道：md + 注释里的 vs/<path>:<line> 核对基准；无基准则 SKIP。"""
    if not (base / "base").is_dir():
        warn(f"基准副本不存在（{base}），跳过 vs 路径校验（CI 无副本属正常）；本机审计请设 PS_VSCODE_BASE")
        return

    def scan(path: Path, text: str) -> None:
        for match in VS_REF_RE.finditer(text):
            ref, line_no = match.group(1), int(match.group(2))
            line_at = text.count("\n", 0, match.start()) + 1
            target = base / ref[3:]  # 去掉 'vs/' 前缀
            if not target.is_file():
                fail(f"{rel(path)}:{line_at}: 基准文件不存在：{ref}")
                continue
            total = len(read(target).splitlines())
            if line_no > total:
                fail(f"{rel(path)}:{line_at}: 基准行号越界：{ref}:{line_no}（文件仅 {total} 行）")

    for path in doc_files:
        scan(path, read(path))
    for path in code_files:
        # 只扫注释里的 vs 引用（活代码里的字符串不算）
        text = read(path)
        comment = "\n".join(m.group(0) for m in BLOCK_COMMENT_RE.finditer(text))
        comment += "\n" + "\n".join(m.group(0) for m in LINE_COMMENT_RE.finditer(text))
        scan(path, comment)


def check_exempt_registry(code_files: list[Path], alignment: Path) -> None:
    """第 3 道：代码里的 1TO1-EXEMPT 标记必须在豁免表登记。"""
    if not alignment.is_file():
        warn(f"豁免表不存在：{rel(alignment)}，跳过豁免登记校验")
        return
    doc_text = read(alignment)
    declared = set(EXEMPT_MARK_RE.findall(doc_text))
    for path in code_files:
        for no, line in enumerate(read(path).splitlines(), 1):
            for mark in EXEMPT_MARK_RE.findall(line):
                if mark not in declared:
                    fail(f"{rel(path)}:{no}: 豁免标记 1TO1-EXEMPT:{mark} 未在 {ALIGNMENT_DOC} 登记")


class DocDrift(Checker):
    """基准路径、已删类型复活、豁免登记三道漂移校验。"""

    name = "doc-drift"
    category = "guard"
    description = "文档/注释漂移守卫：基准路径、已删类型复活、豁免登记漂移"
    stages = ("develop", "push", "ci")

    def check(self, ctx: Context, args: argparse.Namespace) -> Result:
        global ROOT, FAIL
        ROOT = ctx.root
        FAIL = 0

        print("=== 文档/注释漂移守卫（check-doc-drift）===")
        doc_files = tracked_files((".md",))
        code_files = tracked_files((".h", ".hpp", ".cpp", ".cc", ".cxx", ".inl"))
        base = Path(os.environ.get("PS_VSCODE_BASE", DEFAULT_VSCODE_BASE)).expanduser()

        check_removed_types(code_files)
        check_vs_refs(doc_files, code_files, base)
        check_exempt_registry(code_files, ROOT / ALIGNMENT_DOC)

        if FAIL:
            return failed("有已删类型复活 / 基准引用失效 / 豁免未登记")
        return passed("无已删类型复活 / 豁免登记一致")


if __name__ == "__main__":
    raise SystemExit(DocDrift().main())
