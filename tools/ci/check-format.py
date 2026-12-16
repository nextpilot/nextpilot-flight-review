#!/usr/bin/env python3
"""统一格式化 / 校验入口：C/C++、Markdown、Python 三类。

用法：
    tools/ci/check-format.py --scope=--cached --action write  修复暂存区改动（commit 阶段调用）
    tools/ci/check-format.py --scope HEAD^                   校验改动相对 revision
    tools/ci/check-format.py --scope main...HEAD             校验分支增量（push/ci 默认）
    tools/ci/check-format.py --all                           全量格式化 md + py
    tools/ci/check-format.py --all --cpp                     全量格式化 md + py + C/C++
    --only md|py|cpp                                   只处理某一类
    --root <dir>                                       仓库根，默认当前目录

--scope 是 git diff 参数串，原样透传给 git diff（HEAD、HEAD~1、main...HEAD、HEAD^ HEAD、--cached）。
"""

from __future__ import annotations

import argparse
import os
import shutil
import sys
from pathlib import Path

from check_runtime import add_common_args, all_files, bootstrap, context, git, run, select

# 只留 commit（暂存区就地格式化）与 ci（全量/增量校验）。push 阶段不跑：
# 一次改动行的 clang-format + prettier + ruff 要十几秒，CI 的 lint 门禁口径相同。
STAGES = {
    "commit": "write",
    "ci": "check",
}

bootstrap()
ROOT = Path.cwd()
PRETTIER_VERSION_DEFAULT = "3.10.1"
PRETTIER_VERSION = os.environ.get("PRETTIER_VERSION", PRETTIER_VERSION_DEFAULT)


def python_tool() -> str | None:
    value = os.environ.get("PS_PYTHON")
    if value and Path(value).is_file():
        return value
    return shutil.which("python3") or shutil.which("python") or shutil.which("py")


def managed(path: str) -> str | None:
    root = Path(os.environ.get("PS_DEPS_ROOT") or Path.home() / ".ps-deps")
    for candidate in (
        root / "toolchain/python/venv" / path,
        root / "toolchain/python/venv" / "Scripts" / path,
        root / "toolchain/python/venv" / "bin" / path,
    ):
        if candidate.is_file():
            return str(candidate)
    return None


def ruff_tool() -> str | None:
    value = os.environ.get("PS_RUFF")
    if value and Path(value).is_file():
        return value
    return shutil.which("ruff") or managed("ruff.exe") or managed("ruff")


def clang_tool(name: str, env: str) -> str | None:
    value = os.environ.get(env)
    if value and Path(value).is_file():
        return value
    found = shutil.which(name)
    if found:
        return found
    root = Path(os.environ.get("PS_DEPS_ROOT") or Path.home() / ".ps-deps")
    return next(
        (
            str(candidate)
            for candidate in (
                root / "toolchain/llvm/bin" / f"{name}.exe",
                root / "toolchain/llvm/bin" / name,
                Path("C:/Program Files/LLVM/bin") / f"{name}.exe",
                Path("C:/Program Files/LLVM/bin") / name,
            )
            if candidate.is_file()
        ),
        None,
    )


def find_dist() -> list[str]:
    found = shutil.which("prettier")
    if found:
        version = run([found, "--version"], capture_output=True, text=True, check=False).stdout.strip()
        if version != PRETTIER_VERSION:
            print(
                f"format: 警告：本地 prettier 是 {version or '未知'}，仓库钉的是 {PRETTIER_VERSION}",
                file=sys.stderr,
            )
        return [found]
    if shutil.which("npx"):
        return ["npx", "--yes", f"prettier@{PRETTIER_VERSION}"]
    return []


def find_ruff() -> list[str]:
    found = ruff_tool()
    if found:
        return [found]
    python = python_tool()
    if python:
        probe = run(
            [python, "-m", "ruff", "--version"],
            capture_output=True,
            text=True,
            check=False,
        )
        if probe.returncode == 0:
            return [python, "-m", "ruff"]
    return []


def gcf(args: list[str]) -> int:
    if not GCF:
        print("format: git-clang-format 未找到", file=sys.stderr)
        return 1
    if os.access(GCF, os.X_OK):
        return run([GCF, *args], check=False).returncode
    if PYTHON:
        return run([PYTHON, GCF, *args], check=False).returncode
    print("format: git-clang-format 无法执行（无执行位且找不到 python）", file=sys.stderr)
    return 1


def missing(tool: str, hint: str) -> int:
    if MODE == "cached":
        print(
            f"format: 未找到 {tool}，跳过该类型（{hint}；CI 仍会检查）",
            file=sys.stderr,
        )
        return 0
    print(f"format: 未找到 {tool}，无法校验（{hint}）", file=sys.stderr)
    return 1


def want(kind: str) -> bool:
    return ONLY in {"all", kind}


def collect(files: list[str], suffix: str) -> list[str]:
    return [item for item in files if item.endswith(suffix) and not item.startswith("src/3rdparty/")]


def md_write(files: list[str]) -> int:
    if not files:
        return 0
    print(f"format: markdown {len(files)} 个文件")
    return run([*PRETTIER, "--write", "--", *files], check=False).returncode


def md_check(files: list[str]) -> int:
    if not files:
        return 0
    print(f"format: markdown {len(files)} 个文件")
    return run(
        [*PRETTIER, "--check", "--end-of-line", "auto", "--", *files],
        check=False,
    ).returncode


def py_write(files: list[str]) -> int:
    if not files:
        return 0
    print(f"format: python {len(files)} 个文件")
    rc = run([*RUFF, "format", "--quiet", "--", *files], check=False).returncode
    if rc:
        return rc
    return run([*RUFF, "check", "--fix", "--quiet", "--", *files], check=False).returncode


def py_check(files: list[str]) -> int:
    if not files:
        return 0
    print(f"format: python {len(files)} 个文件")
    rc = run([*RUFF, "format", "--check", "--", *files], check=False).returncode
    if rc:
        return rc
    return run([*RUFF, "check", "--quiet", "--", *files], check=False).returncode


THIRD_PARTY = ("src/3rdparty",)

MODE: str = "check"
SCOPE: str = "HEAD"
BASE: str = ""
ONLY: str = "all"
ALLOW_CPP_ALL: bool = False
PYTHON: str | None = None
PRETTIER: list[str] = []
RUFF: list[str] = []
CF: str = ""
GCF: str = ""


def cpp_check(ctx, scope: str, base: str) -> int:
    files = select(ctx, "*.cpp", "*.cc", "*.cxx", "*.h", "*.hpp", scope=scope, base=base, exclude=THIRD_PARTY)
    if not files:
        print("format: 本次改动没有 C/C++ 变更")
        return 0
    print(f"format: C/C++ 变更行（scope={scope}）")
    return gcf(["--binary", CF, "--diff", base, "--", *files])


def cpp_write_staged(ctx) -> int:
    files = select(ctx, "*.cpp", "*.cc", "*.cxx", "*.h", "*.hpp", scope="--cached", base="", exclude=THIRD_PARTY)
    if not files:
        return 0
    gcf(["--binary", CF, "--staged", "--", *files])
    return run(["git", "add", "--", *files], check=False).returncode


def parse_args():
    parser = argparse.ArgumentParser(
        add_help=True,
        description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    add_common_args(parser)
    parser.add_argument("--all", action="store_true", help="全量格式化 md + py")
    parser.add_argument("--check", nargs="?", const="", default=None, metavar="BASE", help="校验改动相对 BASE")
    parser.add_argument("--only", choices=("all", "md", "py", "cpp"), default="all", help="只处理某一类")
    parser.add_argument("--cpp", action="store_true", help="--all 时也整树重排 C/C++")
    return parser.parse_args()


def main() -> int:
    global MODE, SCOPE, BASE, ONLY, ALLOW_CPP_ALL, ROOT
    global PYTHON, PRETTIER, RUFF, CF, GCF

    args = parse_args()
    ctx = context(args)
    ROOT = ctx.root
    SCOPE = ctx.scope
    BASE = ctx.base
    ONLY = args.only
    ALLOW_CPP_ALL = args.cpp

    if args.all:
        MODE = "whole"  # 全量格式化 md + py（--all 是 check-format 自己的入口，非 scope）
    elif args.check is not None:
        # --check [BASE] 兼容入口：构造三点增量 git diff 参数串。
        base = args.check or "HEAD~1"
        SCOPE = f"{base}...HEAD"
        BASE = base
        MODE = "check"
    elif ctx.scope in ("--cached", "--staged") and args.action == "write":
        MODE = "cached"
    else:
        MODE = "check"
    os.chdir(ROOT)

    PYTHON = python_tool()
    PRETTIER = find_dist()
    RUFF = find_ruff()
    CF = clang_tool("clang-format", "PS_CLANG_FORMAT") or ""
    GCF = clang_tool("git-clang-format", "PS_GIT_CLANG_FORMAT") or ""
    RC = 0

    if MODE == "cached":
        if want("cpp"):
            if not CF or not GCF:
                RC |= missing("clang-format / git-clang-format", "见 docs/develop/building.md")
            else:
                RC |= cpp_write_staged(ctx)
        if want("md"):
            if not PRETTIER:
                RC |= missing(
                    "prettier（需要 Node/npx）",
                    f"npm i -g prettier@{PRETTIER_VERSION}",
                )
            else:
                files = select(ctx, "*.md", scope="--cached", base="", exclude=THIRD_PARTY)
                rc = md_write(files)
                RC |= rc
                if rc == 0 and files:
                    run(["git", "add", "--", *files], check=False)
        if want("py"):
            if not RUFF:
                RC |= missing("ruff", "pip install 'ruff==0.14.6'")
            else:
                files = select(ctx, "*.py", scope="--cached", base="", exclude=THIRD_PARTY)
                rc = py_write(files)
                RC |= rc
                if rc == 0 and files:
                    run(["git", "add", "--", *files], check=False)
    elif MODE == "check":
        if "..." in SCOPE or ".." in SCOPE:
            if BASE and git(ROOT, "rev-parse", "--verify", "--quiet", f"{BASE}^{{commit}}").returncode:
                # 无效基线不能静默换成 HEAD~1——那会让用户以为查的是指定基线，实际查了别的。
                print(f"format: --check 的 BASE {BASE!r} 不是有效 revision", file=sys.stderr)
                return 2
            print(f"format: scope={SCOPE}，base = {BASE or 'HEAD~1'}")
        else:
            print(f"format: scope={SCOPE}")
        if want("cpp"):
            cpp_files = select(
                ctx, "*.cpp", "*.cc", "*.cxx", "*.h", "*.hpp", scope=SCOPE, base=BASE, exclude=THIRD_PARTY
            )
            if cpp_files:
                if not CF or not GCF:
                    RC |= missing("clang-format / git-clang-format", "见 docs/develop/building.md")
                else:
                    RC |= cpp_check(ctx, SCOPE, BASE)
        if want("md"):
            files = collect(
                select(ctx, "*.md", scope=SCOPE, base=BASE, exclude=THIRD_PARTY),
                ".md",
            )
            if files:
                if not PRETTIER:
                    RC |= missing(
                        "prettier（需要 Node/npx）",
                        f"npm i -g prettier@{PRETTIER_VERSION}",
                    )
                else:
                    RC |= md_check(files)
        if want("py"):
            files = collect(
                select(ctx, "*.py", scope=SCOPE, base=BASE, exclude=THIRD_PARTY),
                ".py",
            )
            if files:
                if not RUFF:
                    RC |= missing("ruff", "pip install 'ruff==0.14.6'")
                else:
                    RC |= py_check(files)
    elif MODE == "whole":
        if want("md"):
            if not PRETTIER:
                RC |= missing(
                    "prettier（需要 Node/npx）",
                    f"npm i -g prettier@{PRETTIER_VERSION}",
                )
            else:
                RC |= md_write(all_files(ctx, "*.md", exclude=THIRD_PARTY))
        if want("py"):
            if not RUFF:
                RC |= missing("ruff", "pip install 'ruff==0.14.6'")
            else:
                RC |= py_write(all_files(ctx, "*.py", exclude=THIRD_PARTY))
        if want("cpp"):
            if not ALLOW_CPP_ALL:
                print("format: 跳过 C/C++ 整树格式化（仓库不做 bulk reformat；确需执行请加 --cpp）")
            elif not CF:
                RC |= missing("clang-format", "见 docs/develop/building.md")
            else:
                files = all_files(ctx, "*.cpp", "*.cc", "*.cxx", "*.h", "*.hpp", exclude=THIRD_PARTY)
                RC |= run([CF, "-i", *files], check=False).returncode
                print("format: C/C++ 整树已重排，提交后请登记到 .git-blame-ignore-revs")
    return RC


if __name__ == "__main__":
    raise SystemExit(main())
