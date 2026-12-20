#!/usr/bin/env python3
"""检查器公共运行时：门禁语义（阶段、选择面、文件筛选）与 runtime 底座的再导出。

工具链解析、PS_* 环境推导与子进程执行在 ``tools/runtime``（平级底座）；本模块只保留
门禁自己的语义。import 不再改环境：需要就绪的入口（``git`` / ``context``）惰性调用
``runtime.env.ensure()``。
"""

from __future__ import annotations

import fnmatch
import os
import shlex
import subprocess
import sys
from dataclasses import dataclass, field
from pathlib import Path

# tools/ 进 sys.path：本目录脚本（sys.path[0]=tools/ci）与包方式都能 import runtime。
_TOOLS = Path(__file__).resolve().parents[1]
if str(_TOOLS) not in sys.path:
    sys.path.insert(0, str(_TOOLS))

from runtime.env import (  # noqa: E402
    apply,
    deps_root,
    ensure,
    find_file,
    find_tool,
    git_dir,
    is_windows,
    jobs,
    platform,
    python,
    qt_dir,
    tmpdir,
)
from runtime.proc import run  # noqa: E402

# 兼容旧名：``from check_runtime import bootstrap`` 仍是「显式写环境」，只是不再自动执行。
bootstrap = apply

# 环境与执行的取值由 runtime 提供，这里再导出给本目录检查器（import 面保持不变）。
__all__ = [
    "SELECTORS",
    "STAGES",
    "Context",
    "Scope",
    "add_common_args",
    "apply",
    "bootstrap",
    "context",
    "default_scope",
    "deps_root",
    "diff_tokens",
    "ensure",
    "find_file",
    "find_tool",
    "git",
    "git_dir",
    "is_windows",
    "jobs",
    "matches",
    "normalize_stage",
    "parse_scope",
    "platform",
    "python",
    "qt_dir",
    "run",
    "scope_base",
    "select",
    "tmpdir",
]

STAGES = ("develop", "commit", "push", "ci")

# scope 是"选择面"，写法即语义，只有八种：
#   staged      已 git add 的
#   unstaged    改了没 add 的
#   untracked   工作区新文件
#   tracked     索引里的全部文件
#   worktree    staged + unstaged + untracked
#   all         tracked + untracked（排除 .gitignore）
#   <路径/通配>  指定文件或目录，逗号分隔多值，通配交 git pathspec
#   <diff 串>   origin/main...HEAD、HEAD~1、HEAD^ HEAD，原样透传给 git diff
# 取值不收 `-` 开头的 git 选项（暂存区请写 staged），免得被当成另一个参数。

SELECTORS = ("staged", "unstaged", "untracked", "tracked", "worktree", "all")


def default_scope(stage: str) -> str:
    """stage 未指定 scope 时的默认选择面（push/ci 的增量由 upstream/CI base 拼）。"""
    return "staged" if stage == "commit" else "worktree"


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


@dataclass(frozen=True)
class Scope:
    """一次运行的选择面：kind 是六个选择器之一，或 "paths"，或 "diff"。

    forced 区分"用户显式指定"与"按 stage 自动填的默认"——前者是覆盖，
    后者只是该阶段的默认值。
    """

    kind: str = "worktree"
    raw: str = ""
    forced: bool = False
    tokens: tuple[str, ...] = ()
    base: str = ""
    paths: tuple[str, ...] = ()

    @property
    def is_diff(self) -> bool:
        return self.kind == "diff"


@dataclass(frozen=True)
class Context:
    root: Path
    scope: Scope
    base: str
    work: Path
    include: tuple[str, ...] = ()
    ignore: tuple[str, ...] = ()
    env: dict[str, str] = field(default_factory=dict)
    selected: tuple[str, ...] = ()


def add_common_args(parser) -> None:
    parser.add_argument("--root", type=Path, default=Path.cwd(), help="仓库根，默认当前目录")
    parser.add_argument(
        "--scope",
        default=None,
        help=(
            "选择面：staged / unstaged / untracked / tracked / worktree / all"
            " / <路径或通配>（逗号分隔）/ <git diff 串，如 origin/main...HEAD、HEAD~1>；"
            "不写则用 stage 默认"
        ),
    )
    parser.add_argument("--work", type=Path, default=None, help="构建/临时目录")
    parser.add_argument(
        "--stage",
        choices=STAGES,
        default=None,
        help="当前执行阶段：develop / commit / push / ci",
    )
    parser.add_argument("--action", choices=("check", "write"), default=None, help="当前阶段动作：检查或修正")
    parser.add_argument("--include", action="append", default=[], help="只处理匹配的文件或目录，支持通配符")
    parser.add_argument("--ignore", action="append", default=[], help="忽略匹配的文件或目录，支持通配符")
    parser.add_argument("--env", action="append", default=[], metavar="KEY=VALUE", help="覆盖环境变量")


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


def _rev_like(text: str, root: Path) -> bool:
    """判断一个取值是不是 git diff 的 revision 形态。"""
    if ".." in text or "^" in text or "~" in text or "@{" in text:
        return True
    first = shlex.split(text)[0] if text else ""
    return bool(first) and _rev_ok(root, first)


def parse_scope(value: str | None, stage: str, root: Path) -> Scope:
    """把 --scope 的值解析成选择面；不写则填该 stage 的默认。"""
    text = (value or "").strip()
    if not text:
        if stage in {"push", "ci"}:
            base = _resolve_ref(root, _ci_base() if stage == "ci" else _upstream(root))
            if not base:
                raise SystemExit(f"{stage}: 缺少可用 upstream/CI base，请用 --scope <base>...HEAD 指定")
            text = f"{base}...HEAD"
        else:
            text = default_scope(stage)
    if text in SELECTORS:
        return Scope(kind=text, raw=text, forced=bool(value))
    if text.startswith("-"):
        raise SystemExit(
            f"--scope 不收 git 选项（{text}）：暂存区写 staged，工作区写 worktree，"
            "其余用 revision（origin/main...HEAD、HEAD~1）"
        )
    if _rev_like(text, root):
        return Scope(
            kind="diff",
            raw=text,
            forced=bool(value),
            tokens=tuple(shlex.split(text)),
            base=scope_base(text, root),
        )
    paths = tuple(part.strip() for part in text.replace("\\", "/").split(",") if part.strip())
    if not paths:
        raise SystemExit(f"--scope {text!r} 解析不出路径")
    return Scope(kind="paths", raw=text, forced=bool(value), paths=paths)


def _resolve_selected(root: Path, scope: Scope) -> tuple[str, ...]:
    """按选择面列出文件（仓库相对路径）；不套 --include/--ignore。"""
    kind = scope.kind
    if kind == "staged":
        items = _names(root, ["diff", "--cached", "--name-only", "--diff-filter=ACMR"], ())
    elif kind == "unstaged":
        items = _names(root, ["diff", "--name-only", "--diff-filter=ACMR"], ())
    elif kind == "untracked":
        items = _names(root, ["ls-files", "--others", "--exclude-standard"], ())
    elif kind == "tracked":
        items = _names(root, ["ls-files", "--cached"], ())
    elif kind == "worktree":
        items = _names(root, ["diff", "HEAD", "--name-only", "--diff-filter=ACMR"], ())
        items += _names(root, ["ls-files", "--others", "--exclude-standard"], ())
    elif kind == "all":
        items = _names(root, ["ls-files", "-co", "--exclude-standard"], ())
    elif kind == "paths":
        items = _names(root, ["ls-files", "-co", "--exclude-standard"], scope.paths)
    else:  # diff
        items = _names(root, ["diff", *scope.tokens, "--name-only", "--diff-filter=ACMR"], ())
        # 单 rev 的 diff（HEAD、HEAD~1）要补未跟踪文件；三点/两点是提交间比较，不补。
        revs = [token for token in scope.tokens if not token.startswith("-")]
        if len(revs) == 1 and "..." not in scope.raw and ".." not in scope.raw:
            items += _names(root, ["ls-files", "--others", "--exclude-standard"], ())

    selected = tuple(dict.fromkeys(items))
    # 这几个面命中 0 个文件说明输入写错了；其余面 0 个是"确实没改动"。
    if not selected and kind in {"all", "tracked", "paths"}:
        raise SystemExit(f"[scope] {scope.raw} 命中 0 个文件：路径写错了，或文件既不在库里也不在工作区")
    return selected


def context(args) -> Context:
    ensure()
    root = args.root.expanduser().resolve()
    work = args.work.expanduser().resolve() if args.work else root / "build" / "check"
    stage = normalize_stage(getattr(args, "stage", None))
    scope = parse_scope(getattr(args, "scope", None), stage, root)
    action = getattr(args, "action", None) or ("write" if stage == "commit" else "check")

    args.scope = scope.raw
    args.action = action
    args.base = scope.base
    return Context(
        root=root,
        scope=scope,
        base=scope.base,
        work=work,
        include=_patterns(getattr(args, "include", ())),
        ignore=_patterns(getattr(args, "ignore", ())),
        env=_apply_env(getattr(args, "env", ())),
        selected=_resolve_selected(root, scope),
    )


def _norm(path: str) -> str:
    return path.replace("\\", "/")


def matches(path: str, ctx: Context) -> bool:
    value = _norm(path)
    if ctx.include and not _match_any(value, ctx.include):
        return False
    if ctx.ignore and _match_any(value, ctx.ignore):
        return False
    return True


def _match_any(value: str, patterns: tuple[str, ...]) -> bool:
    """路径匹配：整条路径、文件名、或目录前缀任一命中即算。"""
    base = value.rsplit("/", 1)[-1]
    for pattern in patterns:
        item = pattern.replace("\\", "/")
        if fnmatch.fnmatch(value, item) or fnmatch.fnmatch(base, item):
            return True
        if value.startswith(item.rstrip("/") + "/"):
            return True
    return False


def git(root: Path, *args: str, text: bool = True) -> subprocess.CompletedProcess:
    ensure()
    return subprocess.run(
        ["git", "-c", "core.quotePath=false", *args], cwd=root, capture_output=True, text=text, check=False
    )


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


def diff_tokens(ctx: Context) -> list[str]:
    """diff 形态的 git 参数串；其余形态没有基线，调用方须自行降级。"""
    return list(ctx.scope.tokens)


def select(
    ctx: Context,
    *patterns: str,
    exclude: tuple[str, ...] = (),
    fallback_all: bool = False,
) -> list[str]:
    """按选择面取文件。

    fallback_all：全仓型守卫（文档链接、写法铁律、workflow 输出契约）用它保住
    原有覆盖面——只有点名式选面（路径 / all / tracked）才算用户要收窄；
    diff / staged / worktree 表达的是"看改动"，不构成收窄。
    """
    items = ctx.selected
    if fallback_all and ctx.scope.kind not in {"paths", "all", "tracked"}:
        items = tuple(_names(ctx.root, ["ls-files", "-c"], ()))
    return [
        item for item in items if _match_any(item, patterns) and matches(item, ctx) and not _excluded(item, exclude)
    ]
