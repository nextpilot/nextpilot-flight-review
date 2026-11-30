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
import subprocess
import sys
import urllib.parse
from collections.abc import Sequence
from pathlib import Path

from check_runtime import add_common_args, context, matches

STAGES = ("push", "ci")

ROOT = Path(__file__).resolve().parents[2]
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


def md_files(argv: Sequence[str]) -> list[Path]:
    try:
        # Windows 下 text=True 按 locale（GBK）解码 git 的 UTF-8 输出，
        # 遇到中文/特殊字符路径直接 UnicodeDecodeError，stdout 变成 None。
        # 必须显式钉 UTF-8；errors=replace 只兜底异常字节。
        out = subprocess.run(
            ["git", "-c", "core.quotePath=false", "ls-files", "*.md"],
            cwd=ROOT,
            check=True,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
        ).stdout
        out = out or ""
    except (subprocess.CalledProcessError, FileNotFoundError) as exc:  # pragma: no cover
        print(f"[doc-links] 无法列出 markdown：{exc}", file=sys.stderr)
        raise SystemExit(2) from exc
    # core.quotePath=false 让中文文件名保持原样；仍可能带双引号，去掉。
    files = [ROOT / line.strip().strip('"') for line in out.splitlines() if line.strip()]
    files = [f for f in files if not excluded(f.relative_to(ROOT).as_posix())]
    if argv:
        bases: list[Path] = []
        for a in argv:
            if any(ch in a for ch in "*?["):
                found = [p for p in ROOT.glob(a) if p.is_dir()]
            else:
                found = [ROOT / a]
            if not found:
                print(f"[doc-links] 不是目录：{a}", file=sys.stderr)
                raise SystemExit(2)
            bases.extend(p.resolve() for p in found)
        files = [f for f in files if any(f.resolve().is_relative_to(base) for base in bases)]
        if not files:
            print(f"[doc-links] 指定范围内没有 markdown：{' '.join(argv)}", file=sys.stderr)
            raise SystemExit(2)
    return sorted(files)


def check(path: Path, root: Path | None = None) -> list[str]:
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


def main() -> int:
    global ROOT
    parser = argparse.ArgumentParser(add_help=True)
    add_common_args(parser)
    args = parser.parse_args()
    ctx = context(args)
    ROOT = ctx.root

    files = [f for f in md_files(ctx.dirs) if matches(f.relative_to(ctx.root).as_posix(), ctx)]
    bad: list[str] = []
    for f in files:
        bad.extend(check(f))
    if bad:
        print(f"[doc-links] {len(bad)} 处断链：", file=sys.stderr)
        for b in bad:
            print(f"  {b}", file=sys.stderr)
        return 1
    print(f"[doc-links] {len(files)} 个 markdown，相对链接全部可解析")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
