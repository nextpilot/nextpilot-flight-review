#!/usr/bin/env python3
"""最小工作台边界守卫（VSCode 层模型）。

两条硬线：
  1. src/contrib 不许 include/依赖 minimal/workbench/browser（业务不许反向伸手到外壳）；
  2. src/minimal 不许出现 contrib（空壳不许认识任何业务）。

这是"裸壳可被第三方拷走"的机械证据：只靠 review 记不住，必须每次 CI 拦。
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

from check_runtime import add_common_args, context

STAGES = ("push", "ci")

ROOT = Path(__file__).resolve().parents[2]
MINIMAL = ROOT / "src" / "minimal"
CONTRIB = ROOT / "src" / "contrib"
CODE_SUFFIXES = {".h", ".hpp", ".hxx", ".cpp", ".cc", ".cxx", ".inl", ".cmake", ".txt"}

# 已删除的旧装配契约：任何活跃目标（minimal / 入口 / 示例 / report 模块）再出现即拒。
LEGACY_CONTRACTS = (
    "AppContext",
    "IWorkspace.h",
    "IWindow.h",
    "ExtensionRegistration",
    "PS_REGISTER_EXTENSION",
    "plotscope::host",
)
LEGACY_ROOTS = (
    ROOT / "src" / "minimal",
    ROOT / "src" / "code",
    ROOT / "src" / "contrib" / "examples",
    ROOT / "src" / "contrib" / "report",
)


def files_under(root: Path):
    if not root.exists():
        return
    for p in root.rglob("*"):
        if p.is_file() and p.suffix in CODE_SUFFIXES:
            yield p


def scan(root: Path, needle: str) -> list[tuple[Path, int, str]]:
    hits: list[tuple[Path, int, str]] = []
    for path in files_under(root):
        try:
            lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
        except OSError:
            continue
        for no, line in enumerate(lines, 1):
            if needle in line:
                hits.append((path.relative_to(ROOT), no, line.strip()))
    return hits


def main() -> int:
    global ROOT, MINIMAL, CONTRIB
    parser = argparse.ArgumentParser(add_help=True)
    add_common_args(parser)
    args = parser.parse_args()
    ROOT = context(args).root
    MINIMAL = ROOT / "src" / "minimal"
    CONTRIB = ROOT / "src" / "contrib"

    violations: list[str] = []

    for path, no, line in scan(CONTRIB, "minimal/workbench/browser"):
        violations.append(f"{path}:{no}: contrib 反向依赖外壳：{line}")

    # workbench/contrib 是 VSCode 内建贡献点，合法；只有 src/contrib 业务层才是硬线。
    for path, no, line in scan(MINIMAL, "contrib/"):
        text = path.as_posix()
        if "workbench/contrib/" in text or "workbench/contrib" in line:
            continue
        if text.startswith("src/minimal/workbench/") and (
            "../contrib" in line or "${CMAKE_CURRENT_SOURCE_DIR}/../contrib" in line
        ):
            continue
        violations.append(f"{path}:{no}: minimal 出现业务贡献：{line}")

    for root in LEGACY_ROOTS:
        for path, no, line in scan(root, ""):
            for legacy in LEGACY_CONTRACTS:
                if legacy in line:
                    violations.append(f"{path}:{no}: 旧装配契约残留 {legacy}：{line}")
                    break

    if violations:
        print("[minimal-boundary] FAIL")
        for v in violations:
            print("  " + v)
        return 1

    print("[minimal-boundary] OK: contrib 不碰外壳，minimal 不认识 contrib")
    return 0


if __name__ == "__main__":
    sys.exit(main())
