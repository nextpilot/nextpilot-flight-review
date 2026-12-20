#!/usr/bin/env python3
"""clang-tidy 增量：配置 compile_commands，逐 .cpp 跑，再按新增行做门禁。

两种模式（--scope 是选择面；diff 选面按新增行判定，其余选面按整文件判定）：
    tools/ci/check-clang-tidy.py --scope origin/main...HEAD
        检查器模式：配置、执行 clang-tidy，并生成日志后判定。
    tools/ci/check-clang-tidy.py --log tidy.log --scope origin/main...HEAD
        纯门禁模式：只解析已有日志，不配置、不执行 clang-tidy。

退出码：0 = 通过；1 = 新增行有 finding；2 = 门禁未运行（无改动 / 基线缺失 / diff 失败）。
"""

from __future__ import annotations

import argparse
import json
import os
import re
import shlex
import subprocess
import sys
import tempfile
from collections import defaultdict
from pathlib import Path

# tools/ 进 sys.path：检查器模板在 runtime 底座里，脚本方式直跑也能 import。
_TOOLS = Path(__file__).resolve().parents[1]
if str(_TOOLS) not in sys.path:
    sys.path.insert(0, str(_TOOLS))

from runtime.checker import Checker  # noqa: E402
from runtime.proc import run  # noqa: E402
from runtime.result import Result, failed, passed, skipped  # noqa: E402
from runtime.scope import Context, git, select  # noqa: E402

HUNK_RE = re.compile(r"^\+\+\+ b/(?P<file>.+)$")
RANGE_RE = re.compile(r"^@@ -\d+(?:,\d+)? \+(\d+)(?:,(\d+))? @@")
WARN_RE = re.compile(r"^(?P<file>.+?):(?P<line>\d+):(?P<col>\d+): (?:warning|error): ")


def added_lines(scope: str, root: Path) -> dict[str, set[int]]:
    """返回 {相对路径: 新增行号集合}，只看 .cpp/.cxx（clang-tidy 的 TU 范围）。

    scope 是 diff 选面的 git 参数串（两点/三点/单 rev 都成立），与门禁取文件的
    那份解析同源，保证这里算的新增行和实际检查的文件对得上。
    """
    tokens = shlex.split(scope) if scope else []
    out = git(
        root,
        "diff",
        "-U0",
        "--diff-filter=d",
        *tokens,
        "--",
        "*.cpp",
        "*.cxx",
    )
    if out.returncode != 0:
        print(f"[tidy] git diff 失败：{out.stderr.strip()}", file=sys.stderr)
        sys.exit(2)

    result: dict[str, set[int]] = defaultdict(set)
    cur: str | None = None
    for line in out.stdout.splitlines():
        m = HUNK_RE.match(line)
        if m:
            cur = m.group("file")
            continue
        m = RANGE_RE.match(line)
        if m and cur:
            start = int(m.group(1))
            count = int(m.group(2)) if m.group(2) is not None else 1
            result[cur].update(range(start, start + count))
    return dict(result)


def findings(log_path: Path, root: Path) -> list[tuple[str, int, str]]:
    """解析 clang-tidy 输出，把绝对路径归一成仓库相对路径。"""
    items: list[tuple[str, int, str]] = []
    root_text = str(root)
    with log_path.open(encoding="utf-8", errors="replace") as fh:
        for line in fh:
            m = WARN_RE.match(line)
            if not m:
                continue
            path = m.group("file")
            if path.startswith(root_text):
                path = os.path.relpath(path, root_text)
            items.append((path, int(m.group("line")), line.strip()))
    return items


def gate(log_path: Path, ctx, max_findings: int) -> Result:
    """只阻断本次变更新增行上的 finding，存量问题不阻断。"""
    if ctx.scope.is_diff:
        touched: dict[str, set[int]] | None = added_lines(" ".join(ctx.scope.tokens), ctx.root)
        if not touched:
            return passed("本次没有新增的 C++ 行，跳过")
    else:
        # staged / worktree / 路径 / all 没有基线，算不出"新增行"：整文件 finding 都算数。
        print(f"[tidy] 选面 {ctx.scope.raw} 无基线，按整文件 finding 判定")
        touched = None

    all_findings = findings(log_path, ctx.root)
    hits = []
    seen: set[tuple[str, int, str]] = set()
    for path, line, raw in all_findings:
        if touched is None or line in touched.get(path, set()):
            key = (path, line, raw.split("warning: ")[-1])
            if key in seen:
                continue
            seen.add(key)
            hits.append(raw)

    total = len(all_findings)
    if not hits:
        return passed(f"存量 finding {total} 条，新增行 0 条")

    print(f"[tidy] 本次新增行上的 clang-tidy finding：{len(hits)} 条（存量 {total} 条不计）")
    for h in hits[:max_findings]:
        print(f"  {h}")
    if len(hits) > max_findings:
        print(f"  ... 其余 {len(hits) - max_findings} 条见 artifact/tidy.log")
    return failed(f"新增行上 {len(hits)} 条 clang-tidy finding")


class ClangTidy(Checker):
    """clang-tidy 增量门禁：按新增行判定 finding。"""

    name = "clang-tidy"
    category = "analyze"
    description = "clang-tidy 增量：配置 compile_commands，逐 .cpp 跑，按新增行门禁"
    stages = ("ci",)

    def configure(self, parser: argparse.ArgumentParser) -> None:
        parser.add_argument("--tmp", type=Path, default=None, help="日志目录，默认 TMPDIR")
        parser.add_argument("--log", type=Path, default=None, help="已有 clang-tidy 日志：只做新增行门禁")
        parser.add_argument("--max", type=int, default=50, help="最多打印多少条 finding")

    def check(self, ctx: Context, args: argparse.Namespace) -> Result:
        if args.log:
            return gate(args.log.expanduser().resolve(), ctx, args.max)

        tmp = args.tmp.expanduser().resolve() if args.tmp else Path(os.environ.get("TMPDIR") or tempfile.gettempdir())
        tmp.mkdir(parents=True, exist_ok=True)

        files = [item for item in select(ctx, "*.cpp") if not item.startswith("src/3rdparty/")]
        if not files:
            return skipped("无 .cpp 改动，tidy 跳过")

        cfg_log = tmp / "ps_tidy_configure.log"
        cdb_path = ctx.work / "compile_commands.json"
        if cdb_path.is_file():
            # 复用已有编译数据库：本地开发时 work 目录是长期存在的，重复 configure
            # 在 Windows 上要跑几分钟（每次还要 vcvars），CI 的 work 目录每次都是空的，
            # 因此这条复用对 CI 行为无影响。
            print(f"[tidy] 复用已有编译数据库：{cdb_path}")
        else:
            rc = run(
                [
                    "cmake",
                    "-S",
                    ".",
                    "-B",
                    str(ctx.work),
                    "-G",
                    "Ninja",
                    # 与 .github/workflows/tidy.yml 的 Generate compile_commands 步骤逐字对齐：
                    # tests 必须 ON，否则 tests/*.cpp 没有编译数据库条目，clang-tidy 用空参数
                    # 兜底会把 doctest/doctest.h 等测试专属 include 报成 file-not-found 伪 finding；
                    # 本 job 只生成数据库不编译，ccache 关掉避免无 .o 时的门禁误红。
                    "-DPS_BUILD_TESTS=ON",
                    "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON",
                    "-DPS_USE_CCACHE=OFF",
                ],
                root=ctx.root,
                log=cfg_log,
            ).returncode
            if rc:
                print(f"tidy configure 失败：{cfg_log}")
                print(cfg_log.read_text(encoding="utf-8", errors="replace")[-3000:])
                if os.name == "nt":
                    # Windows 上 cmake 需要 MSVC 环境（cl 在 PATH），否则连编译器都找不到。
                    print("提示：Windows 本地请先引入 tools/setup 生成的 env.bat（含 vcvars64）再跑本检查器。")
                return failed(f"tidy configure 失败：{cfg_log}")

        log = tmp / "tidy.log"
        log.write_bytes(b"")
        # 二进制对齐 requirements.txt：PS_CLANG_TIDY 指向 venv/CI 解包的锁定版本，
        # 否则回退 PATH。与 check-format 的 PS_CLANG_FORMAT 同源策略。
        tidy_bin = os.environ.get("PS_CLANG_TIDY") or "clang-tidy"
        # wheel 版 clang-tidy 是静态 clang，不带 libstdc++ 头；自动探测 GCC 的 C++ include
        # 注入 CPATH，否则 Qt 头会报 "'type_traits' file not found" 的伪 compiler error。
        # 系统 apt 版 clang-tidy 不受影响（CPATH 只是补充搜索路径）。
        child_env = os.environ.copy()
        if "CPATH" not in child_env:
            # 探测 `c++` 的 include 搜索路径仅在 POSIX 有意义：那是 GCC 的 CPATH 机制，
            # Windows 用 MSVC 头、clang-tidy 直接吃 compile_commands 里的 /external:I，
            # 而且 Windows 上没有 `c++` 这个命令（硬探测会直接抛 FileNotFoundError）。
            try:
                probe = subprocess.run(
                    ["c++", "-std=c++17", "-E", "-x", "c++", "-", "-v"],
                    input="",
                    capture_output=True,
                    text=True,
                    check=False,
                )
            except OSError:
                probe = None
                print("[tidy] 未找到 c++，跳过 GCC include 探测（Windows/MSVC 无需 CPATH）")
            block = probe.stderr if probe is not None else ""
            if "search starts here:" in block:
                includes = block.split("search starts here:", 1)[1].split("End of search list", 1)[0]
                cxx_dirs = [
                    ln.strip() for ln in includes.splitlines() if "/c++/" in ln and "/backward" not in ln and ln.strip()
                ]
                if cxx_dirs:
                    child_env["CPATH"] = ":".join(cxx_dirs)
        # 与 CI（tidy.yml 的 Run clang-tidy step）一致：只 tidy 有编译数据库条目的 TU。
        # PS_WORKBENCH_ONLY=ON 下 `if(NOT PS_WORKBENCH_ONLY)` 的测试没有条目；跳过它们，
        # 否则 clang-tidy 空参数兜底会报伪 "file not found" + "not initialized"。
        cdb_units = set()
        if cdb_path.is_file():
            try:
                cdb_units = {entry["file"] for entry in json.loads(cdb_path.read_text(encoding="utf-8"))}
            except (ValueError, KeyError, OSError):
                cdb_units = set()

        with log.open("ab") as handle:
            for item in files:
                abs_item = str(ctx.root / item)
                if item not in cdb_units and abs_item not in cdb_units:
                    handle.write(f"=== {item} === [skip] no compile_commands entry\n".encode())
                    continue
                handle.write(f"=== {item} ===\n".encode())
                subprocess.run(
                    [tidy_bin, "-p", str(ctx.work), item],
                    cwd=ctx.root,
                    stdout=handle,
                    stderr=subprocess.STDOUT,
                    check=False,
                    env=child_env,
                )
        return gate(log, ctx, args.max)


if __name__ == "__main__":
    raise SystemExit(ClangTidy().main())
