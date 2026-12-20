#!/usr/bin/env python3
"""统一格式化 / 校验入口：C/C++、Markdown、Python 三类。

用法：
    tools/ci/check-format.py                                  按 stage 默认选面校验
    tools/ci/check-format.py --scope staged --action write     修复暂存区（commit 阶段）
    tools/ci/check-format.py --scope worktree                  校验整个工作区
    tools/ci/check-format.py --scope all                       校验全仓
    tools/ci/check-format.py --scope src/editor/*.cpp          校验指定文件或目录
    tools/ci/check-format.py --scope origin/main...HEAD        校验分支增量
    --only md|py|cpp                                   只处理某一类
    --root <dir>                                       仓库根，默认当前目录

--scope 是选择面：staged / unstaged / untracked / tracked / worktree / all /
<路径或通配> / <git diff 串>。C/C++ 走行级校验（git-clang-format）需要有基线，
选面不带基线时退化为整文件校验。
"""

from __future__ import annotations

import argparse
import json
import os
import shutil
import sys
from pathlib import Path

# tools/ 进 sys.path：检查器模板在 runtime 底座里，脚本方式直跑也能 import。
_TOOLS = Path(__file__).resolve().parents[1]
if str(_TOOLS) not in sys.path:
    sys.path.insert(0, str(_TOOLS))

from runtime.checker import Checker  # noqa: E402
from runtime.env import apply, python  # noqa: E402
from runtime.proc import run  # noqa: E402
from runtime.result import Result, failed, passed  # noqa: E402
from runtime.scope import Context, select  # noqa: E402

ROOT = Path.cwd()


def pinned_prettier_version() -> str:
    """prettier 版本只有一个来源：`toolchain.json` 的 `toolchains.prettier.require`。

    CI 用 `.github/scripts/toolchain-ver.cjs prettier` 读同一份，本地由
    `setup.py install prettier` 装同一版；`PRETTIER_VERSION` 环境变量只作临时覆盖。
    """
    override = os.environ.get("PRETTIER_VERSION", "").strip()
    if override:
        return override
    manifest = Path(__file__).resolve().parents[2] / "toolchain.json"
    try:
        data = json.loads(manifest.read_text(encoding="utf-8"))
        expr = str(data["toolchains"]["prettier"]["require"]).strip()
    except (OSError, KeyError, TypeError, json.JSONDecodeError) as e:
        raise SystemExit(f"format: 读不到 prettier 版本（{manifest}）：{e}") from e
    return expr.lstrip("=<> ").strip()


PRETTIER_VERSION = pinned_prettier_version()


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
    # 受管 venv（pip 装的 clang-format / git-clang-format）与 ruff 同源兜底；
    # 再退 LLVM 独立工具链与系统安装位。
    return next(
        (
            str(candidate)
            for candidate in (
                managed(f"{name}.exe"),
                managed(name),
                root / "toolchain/llvm/bin" / f"{name}.exe",
                root / "toolchain/llvm/bin" / name,
                Path("C:/Program Files/LLVM/bin") / f"{name}.exe",
                Path("C:/Program Files/LLVM/bin") / name,
            )
            if candidate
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
    interpreter = python()
    if interpreter:
        probe = run(
            [interpreter, "-m", "ruff", "--version"],
            capture_output=True,
            text=True,
            check=False,
        )
        if probe.returncode == 0:
            return [interpreter, "-m", "ruff"]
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


def missing(tool: str, hint: str, *, soft: bool = False) -> int:
    if soft:
        print(f"format: 未找到 {tool}，跳过该类型（{hint}）", file=sys.stderr)
        return 0
    print(f"format: 未找到 {tool}，无法校验（{hint}）", file=sys.stderr)
    return 1


def want(kind: str) -> bool:
    return ONLY in {"all", kind}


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
CPP = ("*.cpp", "*.cc", "*.cxx", "*.h", "*.hpp")

ONLY: str = "all"
PYTHON: str | None = None
PRETTIER: list[str] = []
RUFF: list[str] = []
CF: str = ""
GCF: str = ""


def cpp_check(ctx) -> int:
    files = select(ctx, *CPP, exclude=THIRD_PARTY)
    if not files:
        print("format: 选面里没有 C/C++ 文件")
        return 0
    if ctx.scope.is_diff and ctx.base:
        print(f"format: C/C++ 变更行（scope={ctx.scope.raw}，base={ctx.base}）")
        return gcf(["--binary", CF, "--diff", ctx.base, "--", *files])
    print(f"format: C/C++ 整文件校验（scope={ctx.scope.raw}，无基线）")
    return run([CF, "--dry-run", "--Werror", "--", *files], check=False).returncode


def cpp_write(ctx) -> int:
    files = select(ctx, *CPP, exclude=THIRD_PARTY)
    if not files:
        return 0
    if ctx.scope.kind == "staged":
        gcf(["--binary", CF, "--staged", "--", *files])
        return run(["git", "add", "--", *files], check=False).returncode
    # 非暂存区选面：只改工作区文件，不替用户动索引。
    print(f"format: C/C++ 整文件重排 {len(files)} 个（scope={ctx.scope.raw}）")
    return run([CF, "-i", "--", *files], check=False).returncode


class Format(Checker):
    """统一格式化/校验入口：C/C++、Markdown、Python 三类。"""

    name = "format"
    category = "format"
    description = "统一格式化/校验入口：C/C++、Markdown、Python 三类"
    stages = {
        "commit": "write",
        "push": "check",
        "ci": "check",
    }

    def configure(self, parser: argparse.ArgumentParser) -> None:
        parser.add_argument("--only", choices=("all", "md", "py", "cpp"), default="all", help="只处理某一类")

    def check(self, ctx: Context, args: argparse.Namespace) -> Result:
        global ROOT, ONLY, PYTHON, PRETTIER, RUFF, CF, GCF

        ROOT = ctx.root
        ONLY = args.only
        write = args.action == "write"
        os.chdir(ROOT)
        apply()

        PYTHON = python()
        PRETTIER = find_dist()
        RUFF = find_ruff()
        CF = clang_tool("clang-format", "PS_CLANG_FORMAT") or ""
        GCF = clang_tool("git-clang-format", "PS_GIT_CLANG_FORMAT") or ""

        staged = ctx.scope.kind == "staged"
        line_mode = ctx.scope.is_diff and bool(ctx.base) and not write
        print(f"format: {'写盘' if write else '校验'}，scope = {ctx.scope.raw}")
        RC = 0

        if want("cpp"):
            cpp_files = select(ctx, *CPP, exclude=THIRD_PARTY)
            if not CF or ((line_mode or staged) and not GCF):
                RC |= missing(
                    "clang-format / git-clang-format",
                    "见 docs/develop/building.md",
                    soft=staged,
                )
            elif write and ctx.scope.kind in {"all", "tracked"} and ONLY == "all":
                # 仓库不做 bulk reformat：整树重排 C/C++ 必须点名 --only cpp。
                print("format: 全仓 C/C++ 整树重排需显式 --only cpp，跳过")
            elif cpp_files:
                rc = cpp_write(ctx) if write else cpp_check(ctx)
                RC |= rc
                if rc == 0 and staged and write:
                    run(["git", "add", "--", *cpp_files], check=False)

        if want("md"):
            files = select(ctx, "*.md", exclude=THIRD_PARTY)
            if files:
                if not PRETTIER:
                    RC |= missing(
                        "prettier（受管安装：tools/setup/setup.py install prettier）",
                        "",
                        soft=staged,
                    )
                elif write:
                    rc = md_write(files)
                    RC |= rc
                    if rc == 0 and staged:
                        run(["git", "add", "--", *files], check=False)
                else:
                    RC |= md_check(files)

        if want("py"):
            files = select(ctx, "*.py", exclude=THIRD_PARTY)
            if files:
                if not RUFF:
                    RC |= missing("ruff", "tools/setup/setup.py install ruff", soft=staged)
                elif write:
                    rc = py_write(files)
                    RC |= rc
                    if rc == 0 and staged:
                        run(["git", "add", "--", *files], check=False)
                else:
                    RC |= py_check(files)

        if RC == 0 and not want("cpp") + want("md") + want("py"):
            return passed("没有任何类别被选中")
        return passed("格式全部通过") if RC == 0 else failed("格式校验未通过")


if __name__ == "__main__":
    raise SystemExit(Format().main())

