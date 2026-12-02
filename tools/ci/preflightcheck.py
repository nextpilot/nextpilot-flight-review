#!/usr/bin/env python3
"""CI / 提交检查入口：准备通用环境，扫描本目录的检查器并逐个执行。

检查器在模块级声明 `STAGES`；`STAGES` 可以是阶段元组，也可以是
`{"commit": "write", "push": "check", "ci": "check"}` 这样的阶段到动作映射。
调度器按当前阶段选择检查器，并用 `--stage` / `--action` 把阶段和动作传下去。
新增检查器只需在本目录放一个 .py，不再维护中心清单。
"""

from __future__ import annotations

import argparse
import ast
import os
import shutil
import subprocess
import sys
from dataclasses import dataclass, field
from pathlib import Path

from check_runtime import STAGES, bootstrap, git, jobs, normalize_scope, normalize_stage, tmpdir

ROOT = Path(__file__).resolve().parents[2]
CHECKERS_DIR = Path(__file__).resolve().parent
SKIP_CHECKERS = {"preflightcheck.py", "check_runtime.py", "product_bins.py", "architecture_contract.py"}

bootstrap()
PYTHON = os.environ.get("PS_PYTHON") or sys.executable
JOBS = str(int(os.environ.get("PS_JOBS") or jobs()))
TMP = Path(os.environ.get("PS_TMPDIR") or tmpdir())
SCOPE = "worktree"
BASE = ""
INCLUDE: tuple[str, ...] = ()
IGNORE: tuple[str, ...] = ()
ENV_OVERRIDES: tuple[str, ...] = ()
ENV = {"PYTHONUTF8": "1", "PYTHONIOENCODING": "utf-8"}


@dataclass(frozen=True)
class CheckSpec:
    group: str
    name: str
    script: str
    args: tuple[str, ...] = ()
    env: dict[str, str] = field(default_factory=dict)
    ok: str = ""
    fail: str = ""
    skip: str = ""
    log: Path | str = ""
    timeout: int | None = None
    kind: str = "check"
    action: str = "check"


def common_args(stage: str, action: str, scope: str, base: str) -> tuple[str, ...]:
    scope_arg = f"branch:{base}" if scope == "branch" and base else scope
    args: list[str] = ["--root", "{root}", "--scope", scope_arg, "--work", "{work}"]
    if stage:
        args.extend(("--stage", stage))
    if action:
        args.extend(("--action", action))
    for flag, values in (("--include", INCLUDE), ("--ignore", IGNORE), ("--env", ENV_OVERRIDES)):
        for value in values:
            args.extend((flag, value))
    return tuple(args)


def checker_meta(path: Path) -> tuple[tuple[str, ...], dict[str, str]]:
    stages: tuple[str, ...] = ("push", "ci")
    actions: dict[str, str] = {}
    try:
        tree = ast.parse(path.read_text(encoding="utf-8"))
    except (OSError, SyntaxError) as exc:
        print(f"[skip] {path.name}: 无法读取 STAGES（{exc}）", file=sys.stderr)
        return (), {}
    for node in tree.body:
        if not isinstance(node, ast.Assign) or not isinstance(node.targets[0], ast.Name):
            continue
        if node.targets[0].id != "STAGES":
            continue
        try:
            value = ast.literal_eval(node.value)
        except (ValueError, SyntaxError):
            continue
        if isinstance(value, tuple):
            stages = value
        elif isinstance(value, dict):
            stages = tuple(str(key) for key in value)
            actions = {str(key): str(action) for key, action in value.items()}
    return stages, actions


def discover(stage: str) -> list[CheckSpec]:
    specs: list[CheckSpec] = []
    meta_stage = "push" if stage == "develop" else stage
    for path in sorted(CHECKERS_DIR.glob("*.py")):
        if path.name in SKIP_CHECKERS:
            continue
        stages, actions = checker_meta(path)
        if meta_stage not in stages:
            continue
        if stage == "commit":
            scope, action, base = "staged", actions.get("commit", "check"), ""
        elif stage in {"push", "ci"}:
            scope, action, base = "branch", actions.get(meta_stage, "check"), BASE
        else:
            scope = SCOPE
            action = actions.get(meta_stage, "check")
            base = BASE if scope == "branch" else ""
        args = common_args(stage if stage in STAGES else "", action, scope, base)
        specs.append(
            CheckSpec(
                "检查器",
                path.stem,
                str(path.relative_to(ROOT)),
                args=args,
                env=ENV,
                log=TMP / f"preflight-{path.stem}.log",
                action=action,
            )
        )
    return specs


def expand(arg: str) -> list[str]:
    if arg == "{base}":
        return [BASE]
    if arg == "{root}":
        return [str(ROOT)]
    if arg == "{work}":
        return [str(ROOT / "build-check")]
    if arg == "{tmp}":
        return [str(TMP)]
    if arg == "{python}":
        return [PYTHON]
    if arg == "{jobs}":
        return [JOBS]
    return [arg]


def _command(script: str) -> list[str]:
    path = Path(script)
    if not path.is_absolute():
        path = ROOT / path
    if not path.is_file():
        found = shutil.which(script)
        path = Path(found) if found else path
    if path.is_file():
        if path.suffix.lower() == ".py":
            return [PYTHON, str(path)]
        if path.suffix.lower() == ".sh":
            return ["bash", str(path)]
        if path.suffix.lower() == ".ps1":
            return ["pwsh", "-NoProfile", "-File", str(path)]
        if path.suffix.lower() in {".cmd", ".bat"}:
            return ["cmd.exe", "/d", "/c", str(path)]
        return [str(path)]
    return [script]


def _tail(log: Path) -> str:
    if not log.is_file():
        return ""
    lines = log.read_text(encoding="utf-8", errors="replace").splitlines()
    return "\n".join(lines[-30:])


def run_check(check: CheckSpec) -> str:
    if check.skip:
        print(f"  [skip] {check.skip}")
        return "skip"

    cmd = [*_command(check.script), *[value for arg in check.args for value in expand(arg)]]
    env = os.environ.copy()
    env.update(check.env)
    log = Path(check.log) if check.log else None

    if log is not None:
        log.parent.mkdir(parents=True, exist_ok=True)
        with log.open("wb") as handle:
            try:
                rc = subprocess.run(
                    cmd,
                    cwd=ROOT,
                    env=env,
                    stdout=handle,
                    stderr=subprocess.STDOUT,
                    timeout=check.timeout,
                    check=False,
                ).returncode
            except FileNotFoundError:
                handle.write(f"缺少命令：{cmd[0]}\n".encode())
                rc = 127
            except subprocess.TimeoutExpired:
                handle.write(f"超时：{check.timeout}s\n".encode())
                rc = 124
    else:
        try:
            result = subprocess.run(
                cmd,
                cwd=ROOT,
                env=env,
                capture_output=True,
                text=True,
                encoding="utf-8",
                errors="replace",
                timeout=check.timeout,
                check=False,
            )
            rc = result.returncode
            if rc:
                out = (result.stdout + result.stderr).strip().splitlines()
                if out:
                    print("\n".join(out[-30:]))
        except FileNotFoundError:
            rc = 127
        except subprocess.TimeoutExpired:
            rc = 124

    if rc == 0:
        print(f"  [ok] {check.ok or check.name}")
        return "ok"
    if rc == 2:
        print(f"  [skip] {check.script} 自报跳过")
        return "skip"
    print(f"  [FAIL] {check.fail or check.name}")
    if log is not None:
        print(f"    log: {log}")
        tail = _tail(log)
        if tail:
            print(tail)
    return "fail"


def run_checks(checks: list[CheckSpec]) -> tuple[int, int]:
    group = ""
    failed = skipped = 0
    for check in checks:
        if check.group != group:
            group = check.group
            print(f"\n\033[1m== {group} ==\033[0m")
        status = run_check(check)
        if status == "fail":
            failed += 1
        elif status == "skip":
            skipped += 1
    return failed, skipped


def run_staged() -> int:
    failed, skipped = run_checks(discover("commit"))
    if failed:
        print(f"[commit] 有 {failed} 项告警/失败，按 commit 只修不拦放行")
    elif skipped:
        print(f"[commit] 跳过 {skipped} 项")
    return 0


def list_checkers() -> int:
    print("develop（scope=worktree, action=check）")
    for check in discover("develop"):
        print(f"  {check.name}{fmt_action(check.action)}")
    print("\ncommit（scope=staged, action=write）")
    for check in discover("commit"):
        print(f"  {check.name}{fmt_action(check.action)}")
    print("\npush（scope=branch, action=check）")
    for check in discover("push"):
        print(f"  {check.name}{fmt_action(check.action)}")
    print("\nci（scope=branch, action=check）")
    for check in discover("ci"):
        print(f"  {check.name}{fmt_action(check.action)}")
    return 0


def fmt_action(action: str) -> str:
    return f" [{action}]" if action != "check" else ""


def resolve_ref(ref: str) -> str:
    if not ref:
        return ""
    if git(ROOT, "rev-parse", "--verify", "--quiet", f"{ref}^{{commit}}").returncode == 0:
        return ref
    if "/" not in ref and git(ROOT, "rev-parse", "--verify", "--quiet", f"origin/{ref}^{{commit}}").returncode == 0:
        return f"origin/{ref}"
    return ""


def branch_base(stage: str, explicit: str) -> str:
    if explicit:
        return resolve_ref(explicit)
    ref = ""
    if stage != "ci":
        ref = git(ROOT, "rev-parse", "--abbrev-ref", "--symbolic-full-name", "@{upstream}").stdout.strip()
    elif stage == "ci":
        for name in ("PS_BASE", "GITHUB_BASE_REF", "CI_MERGE_REQUEST_TARGET_BRANCH_NAME"):
            ref = os.environ.get(name, "").strip()
            if ref:
                break
    return resolve_ref(ref)


def main() -> int:
    global SCOPE, BASE, INCLUDE, IGNORE, ENV_OVERRIDES
    parser = argparse.ArgumentParser(add_help=True)
    parser.add_argument(
        "--scope",
        help="worktree/changed/head、staged、all、branch、branch:<rev>、<rev>（HEAD^、hash、origin/main）",
    )
    parser.add_argument(
        "--stage",
        choices=STAGES,
        help="执行阶段：develop / commit / push / ci",
    )
    parser.add_argument("--include", action="append", default=(), help="只处理匹配的文件或目录")
    parser.add_argument("--ignore", action="append", default=(), help="忽略匹配的文件或目录")
    parser.add_argument("--env", action="append", default=(), metavar="KEY=VALUE", help="覆盖环境变量")
    parser.add_argument("--list", action="store_true", help="列出各阶段会跑的检查器")
    args = parser.parse_args()

    INCLUDE = tuple(args.include)
    IGNORE = tuple(args.ignore)
    ENV_OVERRIDES = tuple(args.env)

    bootstrap()
    os.environ.setdefault("PYTHONUTF8", "1")
    os.environ.setdefault("PYTHONIOENCODING", "utf-8")

    if args.list:
        return list_checkers()

    stage = normalize_stage(args.stage) or "develop"
    if stage == "commit":
        return run_staged()

    if stage in {"push", "ci"}:
        explicit = args.scope or ""
        if explicit and explicit != "branch" and not explicit.startswith("branch:"):
            print(f"{stage} 只允许 scope=branch 或 branch:<rev>，收到 {explicit}", file=sys.stderr)
            return 1
        SCOPE = "branch"
        if explicit.startswith("branch:"):
            BASE = resolve_ref(explicit.split(":", 1)[1])
        else:
            BASE = branch_base(stage, "")
        if not BASE:
            print(f"{stage}: 当前分支没有可用的 upstream/CI base", file=sys.stderr)
            return 1
    else:
        raw_scope = args.scope or "worktree"
        if raw_scope.startswith("branch:"):
            SCOPE = "branch"
            BASE = resolve_ref(raw_scope.split(":", 1)[1])
            if not BASE:
                print(f"scope={raw_scope} 的基线不是有效 revision", file=sys.stderr)
                return 1
        else:
            SCOPE = normalize_scope(raw_scope)
            if SCOPE == "branch":
                BASE = branch_base("push", "")
                if not BASE:
                    print("scope=branch 需要 branch:<rev> 或当前分支 upstream", file=sys.stderr)
                    return 1
            elif SCOPE in {"worktree", "staged", "all"}:
                BASE = ""
            else:
                BASE = resolve_ref(SCOPE)
                if not BASE:
                    print(f"scope={SCOPE} 不是有效 revision", file=sys.stderr)
                    return 1

    print("\n\033[1m== 0) 文件集 ==\033[0m")
    if SCOPE == "branch":
        print(
            f"  scope = branch，base = {BASE}（{git(ROOT, 'rev-parse', '--short', BASE).stdout.strip()}），"
            f"head = {git(ROOT, 'rev-parse', '--short', 'HEAD').stdout.strip()}"
        )
        ancestor = git(ROOT, "merge-base", "--is-ancestor", BASE, "HEAD").returncode == 0
        if ancestor:
            print("  [ok] 已包含 base")
        else:
            print(f"  [FAIL] 未包含 base {BASE}：先 git fetch origin && git rebase {BASE}")
    else:
        ancestor = True
        print(f"  scope = {SCOPE}")

    checks = discover(stage)
    failed, skipped = run_checks(checks)
    if not ancestor:
        failed += 1

    print(f"\n== 汇总：FAIL={failed} SKIP={skipped}（scope={SCOPE}）==")
    if failed:
        print("有失败项：修完再执行")
        return 1
    print("通过")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
