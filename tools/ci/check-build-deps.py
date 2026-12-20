#!/usr/bin/env python3
"""ci 阶段：构建目录里的 Ninja 依赖记录必须非空。

背景：ccache 在 MSVC 下用 `msvc_dep_prefix` 识别依赖行，默认值是英文
`Note: including file:`；中文版 cl 输出的是 `注意: 包含文件:`。两边对不上时 ccache
不把头文件依赖写进缓存条目，命中回放时也不吐 `/showIncludes`，Ninja 于是把这个 obj
的依赖记成 0 条 —— 之后改头文件不触发重编，产出 ABI 不一致的二进制。

Windows 本机实测（2026-12-14）：646 个 obj 里 465 个依赖记录为空，改
`editorService.h` 后 `explorerViewlet.cpp.obj` 不重编，双击打开文件即 0xC0000005。

本检查把"依赖记录为空"直接当硬失败：它是该故障最便宜的可观测指标，比等崩溃再回溯
省事得多。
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
from runtime.result import Result, failed, passed, skipped  # noqa: E402
from runtime.scope import Context  # noqa: E402

CANDIDATES = ("build-preflight-Release", "build-preflight-Debug", "build-local", "build")
DEP_RE = re.compile(r"^(?P<obj>.+?\.obj): #deps (?P<n>\d+)")


def pick_build_dir(root: Path, explicit: str) -> Path | None:
    """显式 --build-dir > PS_BUILD_DIR > 常见构建目录里第一个带 Ninja 记录的。"""
    for raw in (explicit, os.environ.get("PS_BUILD_DIR", "")):
        if raw:
            candidate = Path(raw)
            return candidate if candidate.is_dir() else None
    for name in CANDIDATES:
        candidate = root / name
        if (candidate / ".ninja_deps").exists():
            return candidate
    return None


class BuildDeps(Checker):
    """构建目录的 Ninja 依赖记录必须非空。"""

    name = "build-deps"
    category = "build"
    description = "校验构建目录 Ninja 依赖记录非空"
    stages = ("ci",)

    def configure(self, parser: argparse.ArgumentParser) -> None:
        parser.add_argument("--build-dir", default="", help="要检查的构建目录，缺省自动探测")

    def check(self, ctx: Context, args: argparse.Namespace) -> Result:
        build = pick_build_dir(ctx.root, args.build_dir)
        if build is None:
            return skipped("没有可检查的 Ninja 构建目录（先构建再跑本检查）")

        try:
            proc = subprocess.run(
                ["ninja", "-C", str(build), "-t", "deps"],
                capture_output=True,
                text=True,
                errors="replace",
            )
        except FileNotFoundError:
            return skipped("找不到 ninja")
        if proc.returncode != 0:
            return skipped(f"ninja -t deps 失败：{proc.stderr.strip()[:200]}")

        empty: list[str] = []
        total = 0
        for line in proc.stdout.splitlines():
            matched = DEP_RE.match(line)
            if not matched:
                continue
            total += 1
            if int(matched.group("n")) == 0:
                empty.append(matched.group("obj"))

        if total == 0:
            return skipped("构建目录里还没有依赖记录")
        if not empty:
            return passed(f"依赖记录完整：{total} 个 obj 全部非空（{build.name}）")

        print(f"依赖记录为空：{len(empty)}/{total} 个 obj（{build.name}）")
        for name in empty[:20]:
            print(f"  {name}")
        if len(empty) > 20:
            print(f"  ... 其余 {len(empty) - 20} 个省略")
        print(
            "这些 obj 改头文件不会重编，产物会是 ABI 不一致的二进制。"
            "修法：确认 launcher 带的 CCACHE_MSVC_DEP_PREFIX 与 cl 实际输出一致，"
            "再删掉这些 obj 重新构建（旧缓存条目里没存依赖，必须重新生成）。"
        )
        return failed(f"{len(empty)}/{total} 个 obj 依赖记录为空（{build.name}）")


if __name__ == "__main__":
    raise SystemExit(BuildDeps().main())
