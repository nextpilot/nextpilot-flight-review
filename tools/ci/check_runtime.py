#!/usr/bin/env python3
"""检查器公共运行时：导入即准备 PS_* 环境，并提供路径、基准、过滤、环境覆盖与 git 入口。"""

from __future__ import annotations

import fnmatch
import os
import shlex
import shutil
import subprocess
import sys
import tempfile
from dataclasses import dataclass, field
from pathlib import Path

STAGES = ("develop", "commit", "push", "ci")

# scope 是 git diff 的参数串（原样透传给 git diff），例如：
#   HEAD             工作区相对 HEAD
#   HEAD~1           工作区相对 HEAD~1
#   main...HEAD      分支增量（三点）
#   HEAD^ HEAD       两个提交之间
#   --cached         暂存区
# 各 stage 在未指定 scope 时填入默认参数串（见 stage_default_scope）。


def stage_default_scope(stage: str, base: str) -> str:
    """stage 未指定 scope 时的默认 git diff 参数串。"""
    if stage == "commit":
        return "--cached"
    if stage in {"push", "ci"}:
        return f"{base}...HEAD" if base else "HEAD"
    return "HEAD"


def scope_base(scope: str, root: Path) -> str:
    """从 git diff 参数串里提取基线 rev，供 clang-tidy/clang-format 算新增行。

    base = 参数串里的第一个 rev（与 git diff 的参照端一致）：
      main...HEAD / main..HEAD  → main
      HEAD^ HEAD                → HEAD^
      HEAD / HEAD~1             → 它本身
      --cached                  → HEAD
    解析失败返回空串（调用方有 fail-closed 回退）。
    """
    parts = shlex.split(scope) if scope else []
    revs = [p for p in parts if not p.startswith("-")]
    if not revs:
        return "HEAD" if "--cached" in parts or "--staged" in parts else ""
    first = revs[0]
    if "..." in first:
        first = first.split("...", 1)[0]
    elif ".." in first:
        first = first.split("..", 1)[0]
    return _resolve_ref(root, first) or first


def normalize_stage(stage: str | None) -> str:
    if not stage:
        return ""
    if stage not in STAGES:
        raise SystemExit(f"未知 stage：{stage}（develop / commit / push / ci）")
    return stage


def platform() -> str:
    if os.name == "nt" or sys.platform.startswith("win"):
        return "windows"
    if sys.platform == "darwin":
        return "darwin"
    if sys.platform.startswith("linux"):
        return "linux"
    return "other"


def is_windows() -> bool:
    return platform() == "windows"


def deps_root() -> Path:
    value = os.environ.get("PS_DEPS_ROOT")
    if value:
        return Path(value).expanduser()
    if is_windows():
        return Path(os.environ.get("USERPROFILE") or Path.home()) / ".ps-deps"
    return Path(os.environ.get("HOME") or "/tmp") / ".ps-deps"


def _is_executable(path: Path) -> bool:
    if not path.is_file():
        return False
    if path.suffix.lower() in {".exe", ".cmd", ".bat"}:
        return True
    return os.access(path, os.X_OK)


def find_file(*candidates: str | Path | None) -> str | None:
    for candidate in candidates:
        if not candidate:
            continue
        path = Path(candidate).expanduser()
        if _is_executable(path):
            return str(path)
    return None


def find_tool(name: str, *candidates: str | Path | None) -> str | None:
    found = shutil.which(name)
    if found:
        return found
    return find_file(*candidates)


def python() -> str | None:
    root = deps_root()
    if is_windows():
        managed = find_file(
            root / "toolchain/python/venv/Scripts/python.exe",
            root / "toolchain/python/venv/bin/python",
        )
    else:
        managed = find_file(
            root / "toolchain/python/venv/bin/python",
            root / "toolchain/python/venv/Scripts/python.exe",
        )
    if managed:
        return managed
    return find_tool("python3") or find_tool("python") or find_tool("py")


def jobs() -> int:
    value = os.environ.get("NUMBER_OF_PROCESSORS")
    if value and value.isdigit():
        return int(value)
    return os.cpu_count() or 4


def tmpdir() -> Path:
    return Path(os.environ.get("TMPDIR") or tempfile.gettempdir())


def qt_dir() -> Path:
    value = os.environ.get("PS_QT_DIR")
    if value:
        return Path(value)
    return deps_root() / "toolchain/qt/6.8.3/gcc_64"


def git_dir() -> Path | None:
    if shutil.which("git"):
        return None
    candidates = (
        Path("C:/Program Files/Git/cmd"),
        Path("C:/Program Files/Git/bin"),
        Path.home() / "scoop/apps/git/current/cmd",
    )
    for path in candidates:
        if (path / ("git.exe" if is_windows() else "git")).is_file():
            return path
    return None


def bootstrap() -> dict[str, str]:
    git_path = git_dir()
    if git_path is not None:
        current = os.environ.get("PATH", "")
        os.environ["PATH"] = str(git_path) + os.pathsep + current
    values = {
        "PS_PLATFORM": platform(),
        "PS_DEPS_ROOT": str(deps_root()),
        "PS_DEPS_BIN": str(deps_root() / "bin"),
        "PS_QT_DIR": str(qt_dir()),
        "PS_PYTHON": python() or "",
        "PS_JOBS": str(jobs()),
        "PS_TMPDIR": str(tmpdir()),
    }
    for key, value in values.items():
        if value:
            os.environ.setdefault(key, value)
    return values


bootstrap()


@dataclass(frozen=True)
class Context:
    root: Path
    scope: str
    base: str
    work: Path
    include: tuple[str, ...] = ()
    files: tuple[str, ...] = ()
    dirs: tuple[str, ...] = ()
    ignore: tuple[str, ...] = ()
    env: dict[str, str] = field(default_factory=dict)


def add_common_args(parser) -> None:
    parser.add_argument("--root", type=Path, default=Path.cwd(), help="仓库根，默认当前目录")
    parser.add_argument(
        "--scope",
        default=None,
        help="git diff 参数串（原样透传）：HEAD、HEAD~1、main...HEAD、HEAD^ HEAD、--cached；不含则以 stage 默认填充",
    )
    parser.add_argument("--work", type=Path, default=None, help="构建/临时目录")
    parser.add_argument(
        "--stage",
        choices=STAGES,
        default=None,
        help="当前执行阶段：develop / commit / push / ci",
    )
    parser.add_argument("--action", choices=("check", "write"), default=None, help="当前阶段动作：检查或修正")
    parser.add_argument("--include", action="append", default=(), help="只处理匹配的文件或目录，支持通配符")
    parser.add_argument("--files", nargs="*", default=(), help="只处理匹配的文件，支持通配符")
    parser.add_argument("--dirs", nargs="*", default=(), help="只处理匹配的目录，支持通配符")
    parser.add_argument("--ignore", action="append", default=(), help="忽略匹配的文件或目录，支持通配符")
    parser.add_argument("--env", action="append", default=(), metavar="KEY=VALUE", help="覆盖环境变量")


def _patterns(values) -> tuple[str, ...]:
    parts: list[str] = []
    for value in values or ():
        parts.extend(item for item in str(value).replace("\\", "/").split(",") if item)
    return tuple(parts)


def _apply_env(values) -> dict[str, str]:
    env: dict[str, str] = {}
    for value in values or ():
        if "=" not in value:
            raise SystemExit(f"--env 需要 KEY=VALUE：{value}")
        key, item = value.split("=", 1)
        env[key] = item
    os.environ.update(env)
    return env


def _rev_ok(root: Path, ref: str) -> bool:
    if not ref:
        return False
    return (
        subprocess.run(
            ["git", "-c", "core.quotePath=false", "rev-parse", "--verify", "--quiet", f"{ref}^{{commit}}"],
            cwd=root,
            capture_output=True,
            check=False,
        ).returncode
        == 0
    )


def _upstream(root: Path) -> str:
    result = subprocess.run(
        ["git", "rev-parse", "--abbrev-ref", "--symbolic-full-name", "@{upstream}"],
        cwd=root,
        capture_output=True,
        text=True,
        check=False,
    )
    return result.stdout.strip() if result.returncode == 0 else ""


def _ci_base() -> str:
    for name in ("PS_BASE", "GITHUB_BASE_REF", "CI_MERGE_REQUEST_TARGET_BRANCH_NAME"):
        value = os.environ.get(name, "").strip()
        if value:
            return value
    return ""


def _resolve_ref(root: Path, ref: str) -> str:
    if not ref:
        return ""
    if _rev_ok(root, ref):
        return ref
    if "/" not in ref and _rev_ok(root, f"origin/{ref}"):
        return f"origin/{ref}"
    return ""


def context(args) -> Context:
    root = args.root.expanduser().resolve()
    work = args.work.expanduser().resolve() if args.work else root / "build" / "check"
    stage = normalize_stage(getattr(args, "stage", None))
    scope_arg = getattr(args, "scope", None) or ""
    action = getattr(args, "action", None)

    if stage == "commit":
        # commit 强制暂存区 + 写盘；scope 只能是 --cached 或不写。
        if scope_arg and scope_arg not in ("--cached", "--staged"):
            raise SystemExit(f"commit 只允许 scope=--cached，收到 {scope_arg}")
        scope = "--cached"
        action = "write"
    elif stage in {"push", "ci"}:
        # push/ci 是门禁：scope 必须是分支增量语义（含 ... 或 ..），
        # 不允许 worktree/单 rev 这类绕过门禁。不写则用 stage 默认（upstream/CI base ... HEAD）。
        if scope_arg and "..." not in scope_arg and ".." not in scope_arg:
            raise SystemExit(
                f"{stage}: scope 必须是 git diff 增量参数（含 ... 或 ..），收到 {scope_arg}；"
                "自由处理请用 --stage develop"
            )
        scope = scope_arg or ""
        action = "check"
    else:
        # develop 完全自由：scope 原样透传，不写用默认 HEAD。
        scope = scope_arg or "HEAD"
        action = action or "check"

    # 未指定 scope 时按 stage 填默认。push/ci 的基线取 upstream / CI 环境变量。
    if not scope:
        base = _resolve_ref(root, _ci_base() if stage == "ci" else _upstream(root))
        if not base:
            raise SystemExit(f"{stage}: 缺少可用 upstream/CI base，请用 --scope <base>...HEAD 指定")
        scope = stage_default_scope(stage, base)

    # base 从参数串里提取，供 clang-tidy/clang-format 算新增行。
    base = scope_base(scope, root)

    args.scope = scope
    args.action = action
    args.base = base
    return Context(
        root=root,
        scope=scope,
        base=base,
        work=work,
        include=_patterns(getattr(args, "include", ())),
        files=_patterns(getattr(args, "files", ())),
        dirs=_patterns(getattr(args, "dirs", ())),
        ignore=_patterns(getattr(args, "ignore", ())),
        env=_apply_env(getattr(args, "env", ())),
    )


def _norm(path: str) -> str:
    return path.replace("\\", "/")


def matches(path: str, ctx: Context) -> bool:
    value = _norm(path)
    include = ctx.include + ctx.files + ctx.dirs
    if include and not any(
        fnmatch.fnmatch(value, pattern)
        or value.startswith(pattern.rstrip("/") + "/")
        or fnmatch.fnmatch(value, pattern.rstrip("/") + "/*")
        for pattern in include
    ):
        return False
    if ctx.ignore and any(
        fnmatch.fnmatch(value, pattern) or value.startswith(pattern.rstrip("/") + "/") for pattern in ctx.ignore
    ):
        return False
    return True


def git(root: Path, *args: str, text: bool = True) -> subprocess.CompletedProcess:
    return subprocess.run(
        ["git", "-c", "core.quotePath=false", *args], cwd=root, capture_output=True, text=text, check=False
    )


def run(
    cmd: list[str],
    *,
    root: Path | None = None,
    log: Path | None = None,
    timeout: int | None = None,
    env: dict[str, str] | None = None,
    capture_output: bool = False,
    text: bool = True,
    check: bool = False,
    **kwargs,
) -> subprocess.CompletedProcess:
    cwd = root or Path.cwd()
    if log is not None:
        log.parent.mkdir(parents=True, exist_ok=True)
        with log.open("wb") as handle:
            try:
                return subprocess.run(
                    cmd,
                    cwd=cwd,
                    env=env,
                    stdout=handle,
                    stderr=subprocess.STDOUT,
                    timeout=timeout,
                    check=check,
                    **kwargs,
                )
            except FileNotFoundError:
                handle.write(f"缺少命令：{cmd[0]}\n".encode())
                return subprocess.CompletedProcess(cmd, 127)
            except subprocess.TimeoutExpired:
                handle.write(f"超时：{timeout}s\n".encode())
                return subprocess.CompletedProcess(cmd, 124)

    try:
        result = subprocess.run(
            cmd,
            cwd=cwd,
            env=env,
            capture_output=capture_output,
            text=text,
            timeout=timeout,
            check=check,
            **kwargs,
        )
    except FileNotFoundError:
        print(f"缺少命令：{cmd[0]}", file=sys.stderr)
        return subprocess.CompletedProcess(cmd, 127)
    except subprocess.TimeoutExpired:
        print(f"超时：{timeout}s", file=sys.stderr)
        return subprocess.CompletedProcess(cmd, 124)
    if result.returncode and not capture_output:
        output = (result.stdout or "") + (result.stderr or "")
        lines = output.strip().splitlines()
        if lines:
            print("\n".join(lines[-30:]))
    return result


def _names(root: Path, args: list[str], patterns: tuple[str, ...]) -> list[str]:
    result = subprocess.run(
        ["git", "-c", "core.quotePath=false", *args, "-z", "--", *patterns],
        cwd=root,
        capture_output=True,
        text=False,
        check=False,
    )
    # fail-closed：git diff/ls-files 失败（如无效 rev rc=128）不能静默当"无改动"放行，
    # 否则错误 scope 会绕过整道门禁。直接报错退出，让调用方看到真实原因。
    if result.returncode != 0:
        detail = result.stderr.decode("utf-8", "replace").strip()
        raise SystemExit(f"[gate] git {' '.join(args)} 失败（rc={result.returncode}）：{detail}")
    return [item.decode("utf-8") for item in result.stdout.split(b"\0") if item]


def _excluded(path: str, patterns: tuple[str, ...]) -> bool:
    value = _norm(path)
    return any(fnmatch.fnmatch(value, pattern) or value.startswith(pattern.rstrip("/") + "/") for pattern in patterns)


def _scope_tokens(scope: str) -> list[str]:
    """scope 参数串切成 git diff 的 token。"""
    return shlex.split(scope) if scope else []


def diff_args(ctx: Context) -> list[str]:
    """scope 原样透传给 git diff。"""
    return ["diff", *_scope_tokens(ctx.scope)]


def changed(
    root: Path,
    scope: str,
    base: str,
    *patterns: str,
    ctx: Context | None = None,
    exclude: tuple[str, ...] = (),
) -> list[str]:
    tokens = _scope_tokens(scope)
    items = _names(root, ["diff", *tokens, "--name-only", "--diff-filter=ACMR"], patterns)
    # 工作区相对某个 rev 的单参数 diff（如 HEAD、HEAD~1）需要补未跟踪文件。
    # 三点/两点（提交间）和无 diff 参数的 --cached 不补。
    revs = [t for t in tokens if not t.startswith("-")]
    if len(revs) == 1 and "..." not in scope and ".." not in scope:
        items += _names(root, ["ls-files", "--others", "--exclude-standard"], patterns)
    return [item for item in items if (ctx is None or matches(item, ctx)) and not _excluded(item, exclude)]


def all_files(ctx: Context, *patterns: str, exclude: tuple[str, ...] = ()) -> list[str]:
    """全仓受管文件（git ls-files）——git diff 无法表达"全仓"，用独立 helper。"""
    items = _names(ctx.root, ["ls-files"], patterns)
    return [item for item in items if matches(item, ctx) and not _excluded(item, exclude)]


def select(
    ctx: Context,
    *patterns: str,
    explicit=(),
    scope: str | None = None,
    base: str | None = None,
    exclude: tuple[str, ...] = (),
) -> list[str]:
    scope = scope or ctx.scope
    base = ctx.base if base is None else base
    items = list(explicit) if explicit else changed(ctx.root, scope, base, *patterns, ctx=ctx, exclude=exclude)
    return [item for item in items if matches(item, ctx) and not _excluded(item, exclude)]
