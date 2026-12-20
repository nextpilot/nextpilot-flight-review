#!/usr/bin/env python3
"""校验仓库内 markdown 的相对链接都能落到真实文件。

markdownlint 管排版，不管链接死活；文档一搬家，`[xx](../develop/yyy.md)` 就静默失效，
而读者只会觉得「点不开」。这里只查仓库内相对路径，外链（http/mailto）与页内锚点不联网校验。

口径：
- 先剥掉围栏代码块与行内代码（等长空白替换，行号不漂），避免把代码里的 `](...)`
  当成链接（`persistence.md` 里 `[self](const QJsonObject &doc)` 曾因此误报）；
- 目标按 URL 解码（`%20` 空格）、去掉 `#锚点` 后按「相对当前 md 所在目录」解析；
- 目录型链接（`../develop/`）只要目录存在就算通过；
- 文件集合取 `git ls-files '*.md'`，与 CI 干净检出同一集合（构建目录、deps 不参与）。

用法：
    tools/ci/check-doc-links.py            # 全仓
    tools/ci/check-doc-links.py docs/      # 只查一个子目录（不存在或没有 md 时退出 2）

退出码：0 = 全部可解析；1 = 存在断链；2 = 参数/环境问题。
"""

from __future__ import annotations

import argparse
import re
import sys
import urllib.parse
from pathlib import Path

# tools/ 进 sys.path：检查器模板在 runtime 底座里，脚本方式直跑也能 import。
if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from runtime.checker import (  # noqa: E402
    CheckContext,
    CheckerBase,  # noqa: E402
    Result,
    make_failed,
    make_passed,
    select,
)
from runtime.env import REPO  # noqa: E402

ROOT = REPO.root
LINK_RE = re.compile(r"!?\[[^\]]*\]\(\s*(<[^>]+>|[^)\s]+)(?:\s+\"[^\"]*\")?\s*\)")
# vendored 上游文档是被裁剪过的第三方代码，其断链属上游问题（markdownlint 同样排除该目录）
EXCLUDE_PREFIXES = ("src/3rdparty/",)

FENCE_RE = re.compile(r"```[\s\S]*?```|~~~[\s\S]*?~~~")
CODE_SPAN_RE = re.compile(r"`[^`\n]*`")
# 通用 URI scheme：`https:`、`plotscope://x`、`data:` 都不是相对路径。
# Windows 盘符（`C:\x`）形式上也像 scheme，单独排除——它是路径，该照常解析。
URI_SCHEME_RE = re.compile(r"^(?:[A-Za-z][A-Za-z0-9+.\-]*:|//|#)")
WINDOWS_DRIVE_RE = re.compile(r"^[A-Za-z]:[\\/]")


def _blank(match: re.Match[str]) -> str:
    """等长空白替换，保留换行——行号必须和原文一致，否则报的位置全是错的。"""
    return "".join("\n" if ch == "\n" else " " for ch in match.group(0))


def strip_code(text: str) -> str:
    text = FENCE_RE.sub(_blank, text)
    return CODE_SPAN_RE.sub(_blank, text)


def excluded(rel: str) -> bool:
    """vendored 目录（posix 相对路径）不参与检查。"""
    return any(rel.startswith(prefix) for prefix in EXCLUDE_PREFIXES)


def scan_file(path: Path, root: Path | None = None) -> list[str]:
    """返回该 markdown 的断链清单；root 只影响提示里的相对路径，便于单测临时目录。"""
    root = root or ROOT
    problems: list[str] = []

    def shown() -> str:
        try:
            return path.relative_to(root).as_posix()
        except ValueError:  # pragma: no cover
            return str(path)

    try:
        lines = strip_code(path.read_text(encoding="utf-8")).splitlines()
    except (OSError, UnicodeDecodeError) as exc:  # pragma: no cover
        return [f"{shown()}: 读取失败（{exc}）"]
    for no, line in enumerate(lines, start=1):
        for m in LINK_RE.finditer(line):
            raw = m.group(1).strip()
            if raw.startswith("<") and raw.endswith(">"):
                raw = raw[1:-1]
            if URI_SCHEME_RE.match(raw) and not WINDOWS_DRIVE_RE.match(raw):
                continue
            target = urllib.parse.unquote(raw.split("#", 1)[0].strip())
            if not target or target.startswith("//"):
                continue
            resolved = (path.parent / target).resolve()
            if resolved.exists():
                continue
            problems.append(f"{shown()}:{no}: {raw}")
    return problems


class DocLinks(CheckerBase):
    """仓库内 markdown 的相对链接必须落到真实文件。"""

    name = "doc-links"
    category = "guard"
    description = "校验仓库内 markdown 相对链接都能落到真实文件"
    stages = ("push", "ci")

    def check(self, ctx: CheckContext, args: argparse.Namespace) -> Result:
        # 未显式给 --scope 时按全仓算（保持原有覆盖面），显式给选面时按选面收窄。
        files = [ctx.root / rel for rel in select(ctx, "*.md", fallback_all=True) if not excluded(rel)]
        # scope 会把本次删除的 md 也列进来（工作树里已不存在）；它们没有链接可查，
        # 跳过而不报"读取失败"，否则任何删文档的 PR 都会被自己的删除动作判红。
        files = [f for f in files if f.exists()]
        bad: list[str] = []
        for f in files:
            bad.extend(scan_file(f, ctx.root))
        if bad:
            print(f"[doc-links] {len(bad)} 处断链：", file=sys.stderr)
            for b in bad:
                print(f"  {b}", file=sys.stderr)
            return make_failed(f"{len(bad)} 处断链")
        return make_passed(f"{len(files)} 个 markdown，相对链接全部可解析")


if __name__ == "__main__":
    raise SystemExit(DocLinks().main())
