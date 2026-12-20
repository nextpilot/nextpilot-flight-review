#!/usr/bin/env python3
"""门禁导演：就绪 runtime 底座，发现 ``tools/ci`` 的检查器并逐个执行。

检查器是继承 ``runtime.checker.CheckerBase`` 的类，类体声明 `stages`；`stages` 可以是
阶段元组，也可以是 `{"commit": "write", "push": "check", "ci": "check"}` 这样的
阶段到动作映射。调度器按当前阶段选择检查器，并用 `--stage` / `--action` 把阶段和
动作传下去；`--only` 可只跑指定检查器（workflow 按 job 并行时用）；`--` 之后的参数
原样透传给那一个检查器，单跑不注入门禁的阶段/选面，与直调检查器脚本等价。
新增检查器只需在 ``tools/ci`` 放一个继承 ``CheckerBase`` 的 .py，注册在 import 时完成。

一次运行的参数就绪后收进 ``Gate`` 这一个只读对象，往下逐层显式传递：本模块没有
模块级可变状态，两次 ``execute`` 不会互相污染。

住在 runtime 是因为它是机制（挑、跑、汇总、折算退出码），不是检查项本身：检查器都
在 ``tools/ci``，本模块不认识任何一个检查器的名字。唯一入口是 ``psc check``——
``psc/registry.py`` 显式 import 本模块，让 ``Check`` 命令进注册表。
"""

from __future__ import annotations

import argparse
import os
import sys
from dataclasses import dataclass, field
from pathlib import Path

from runtime import proc
from runtime.checker import (
    EXIT_SKIP,
    STAGES,
    add_selection_args,
    normalize_stage,
    parse_scope,
    result_from_exit,
)
from runtime.checker import discover as find_checker_metas
from runtime.command import Command
from runtime.env import ensure_env, find_command, get_jobs, get_tmpdir
from runtime.git import git

from .scope import Scope

ROOT = Path(__file__).resolve().parents[3]
TOOLS = Path(__file__).resolve().parents[2]
CHECKERS_DIR = TOOLS / "ci"

# argparse 自己的报错退出码也是 2，和检查器「声明跳过」的 2 撞车。这几条串能认出是参数问题。
USAGE_ERROR_MARKERS = (
    "unrecognized arguments",
    "the following arguments are required",
    "error: argument ",
)

#: 传给检查器的固定环境：控制台按 UTF-8 出，子进程日志里不出现乱码。
CHILD_ENV = {"PYTHONUTF8": "1", "PYTHONIOENCODING": "utf-8"}


@dataclass(frozen=True)
class Gate:
    """一次门禁运行的全部输入：已解析的选面 + 就绪的解释器 / 并发度 / 日志目录。

    ``scope`` 是解析后的选择面；``raw_scope`` 是用户原样给的值（空串表示"按 stage
    默认"），透传给检查器，让它们在"阶段默认"与"手填"之间仍能区分。
    """

    scope: Scope
    raw_scope: str
    python: str
    jobs: str
    tmp: Path
    include: tuple[str, ...] = ()
    ignore: tuple[str, ...] = ()
    env_overrides: tuple[str, ...] = ()
    only: tuple[str, ...] = ()
    passthrough: tuple[str, ...] = ()

    @property
    def base(self) -> str:
        return self.scope.base

    @property
    def single(self) -> bool:
        """``--only`` 恰好一个：这是"原样跑这个检查器"，不注入门禁的阶段与选面。"""
        return len(self.only) == 1


def make_gate(args: argparse.Namespace, passthrough: list[str]) -> Gate:
    """把命令行参数 + 环境结论收成 ``Gate``；import 本模块不改环境，这里才 ``ensure_env``。"""
    ensure_env()
    stage = normalize_stage(args.stage) or "develop"
    only = tuple(args.only)
    single = len(only) == 1
    # 单跑不向检查器注入选面，门禁自己的文件集也就不该卡 CI base：按 all 展示。
    scope = parse_scope(args.scope or ("all" if single else None), stage, ROOT)
    return Gate(
        scope=scope,
        raw_scope=(args.scope or "").strip(),
        python=os.environ.get("PS_PYTHON") or sys.executable,
        jobs=str(int(os.environ.get("PS_JOBS") or get_jobs())),
        tmp=Path(os.environ.get("PS_TMPDIR") or get_tmpdir()),
        include=tuple(args.include),
        ignore=tuple(args.ignore),
        env_overrides=tuple(args.env),
        only=only,
        passthrough=tuple(passthrough),
    )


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


def add_common_args(gate: Gate, stage: str, action: str) -> tuple[str, ...]:
    # scope 是选面（staged / worktree / all / 路径 / "<base>...HEAD"），原样透传给检查器。
    # 值一律用 `=` 连接：免得以 `-` 开头的值被 argparse 当成另一个选项。
    args: list[str] = ["--root={root}", f"--scope={gate.raw_scope}", "--work", "{work}"]
    if stage:
        args.extend(("--stage", stage))
    if action:
        args.extend(("--action", action))
    for flag, values in (("--include", gate.include), ("--ignore", gate.ignore), ("--env", gate.env_overrides)):
        for value in values:
            args.append(f"{flag}={value}")
    return tuple(args)


def _picked(gate: Gate, meta) -> bool:
    """``--only`` 可写全名（check-doc-links）或元数据短名（doc-links）。"""
    return meta.file.removesuffix(".py") in gate.only or meta.name in gate.only


def check_only_names(gate: Gate) -> None:
    """``--only`` 写错名字立即报错：静默跑 0 个等于放行整道门禁。"""
    if not gate.only:
        return
    metas, _ = find_checker_metas(CHECKERS_DIR)
    known = {m.file.removesuffix(".py") for m in metas} | {m.name for m in metas}
    unknown = [name for name in gate.only if name not in known]
    if unknown:
        available = ", ".join(sorted(m.file.removesuffix(".py") for m in metas))
        raise SystemExit(f"--only 未知检查器：{', '.join(unknown)}；可用：{available}")


def find_checks(gate: Gate, stage: str) -> list[CheckSpec]:
    """检查器集合来自 ``CheckerBase`` 的子类（import 即注册），只返回带 stages 的。

    注册表不含调度器自身、公共运行时与产品探测工具：它们没有继承 ``CheckerBase``，
    所以不需要一份排除名单。
    """
    specs: list[CheckSpec] = []
    meta_stage = "push" if stage == "develop" else stage
    metas, _ = find_checker_metas(CHECKERS_DIR)
    for meta in metas:
        if meta_stage not in meta.stages:
            continue
        if gate.only and not _picked(gate, meta):
            continue
        action = meta.get_action_for("commit" if stage == "commit" else meta_stage)
        # 单跑（--only 恰好一个）不注入门禁的阶段/选面：它要的就是"原样跑这个检查器"，
        # 与 workflow 直调 tools/ci/check-*.py 逐字等价；多跑与全量才统一注入。
        args = (
            ("--root={root}", *gate.passthrough)
            if gate.single
            else add_common_args(gate, stage if stage in STAGES else "", action)
        )
        name = meta.file.removesuffix(".py")
        specs.append(
            CheckSpec(
                "检查器",
                name,
                str(meta.path.relative_to(ROOT)),
                args=args,
                env=CHILD_ENV,
                log=gate.tmp / f"preflight-{name}.log",
                action=action,
            )
        )
    return specs


def expand(gate: Gate, arg: str) -> list[str]:
    """占位符可以出现在参数中间（`--root={root}`），所以按子串替换，不做整串相等判断。"""
    values = {
        "{base}": gate.base,
        "{root}": str(ROOT),
        "{work}": str(ROOT / "build" / "check"),
        "{tmp}": str(gate.tmp),
        "{python}": gate.python,
        "{jobs}": gate.jobs,
    }
    for key, value in values.items():
        arg = arg.replace(key, value)
    return [arg]


def _command(gate: Gate, script: str) -> list[str]:
    path = Path(script)
    if not path.is_absolute():
        path = ROOT / path
    if not path.is_file():
        found = find_command(script)
        path = Path(found) if found else path
    if path.is_file():
        if path.suffix.lower() == ".py":
            return [gate.python, str(path)]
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


def run_check(gate: Gate, check: CheckSpec) -> str:
    if check.skip:
        print(f"  [skip] {check.skip}")
        return "skip"

    cmd = [*_command(gate, check.script), *[value for arg in check.args for value in expand(gate, arg)]]
    env = proc.make_child_env()
    env.update(check.env)
    log = Path(check.log) if check.log else None

    if log is not None:
        # 退出码归一（127 / 124）与落盘都在 proc 里，调度器只读结论。
        rc = proc.run_logged(cmd, root=ROOT, env=env, log=log, timeout=check.timeout).returncode
        output = _tail(log)
    else:
        result = proc.run(cmd, root=ROOT, env=env, capture_output=True, text=True, timeout=check.timeout, check=False)
        rc = result.returncode
        output = result.stdout + result.stderr
        if rc:
            out = output.strip().splitlines()
            if out:
                print("\n".join(out[-30:]))

    # argparse 参数错误也是 exit 2，和检查器「声明跳过」撞车：先用输出特征判掉，
    # 再交给协议的 result_from_exit 做纯「退出码 → 三态」映射（0/2/3/其余）。
    usage_error = rc == EXIT_SKIP and any(marker in output for marker in USAGE_ERROR_MARKERS)
    verdict = result_from_exit(rc, message=check.ok or check.name)

    if verdict.passed:
        print(f"  [ok] {check.ok or check.name}")
        return "ok"
    if verdict.skipped and not usage_error:
        print(f"  [skip] {check.script} 自报跳过（检查器声明本次无事可做，或环境不满足）")
        return "skip"
    if usage_error:
        print(f"  [FAIL] {check.name} 参数不被接受（检查器收到自己不认识的参数，按违规处理）")
    elif rc == 3:
        print(f"  [FAIL] {check.name} 配置错误（exit 3：台账/索引写错，不按跳过处理）")
    else:
        print(f"  [FAIL] {check.fail or check.name}")
    if log is not None:
        print(f"    log: {log}")
        tail = _tail(log)
        if tail:
            print(tail)
    return "fail"


def run_checks(gate: Gate, checks: list[CheckSpec]) -> tuple[int, int]:
    group = ""
    failed = skipped = 0
    for check in checks:
        if check.group != group:
            group = check.group
            print(f"\n\033[1m== {group} ==\033[0m")
        status = run_check(gate, check)
        if status == "fail":
            failed += 1
        elif status == "skip":
            skipped += 1
    return failed, skipped


def run_staged(gate: Gate) -> int:
    failed, skipped = run_checks(gate, find_checks(gate, "commit"))
    if failed:
        print(f"[commit] 有 {failed} 项告警/失败，按 commit 只修不拦放行")
    elif skipped:
        print(f"[commit] 跳过 {skipped} 项")
    return 0


def list_checkers(gate: Gate) -> int:
    print("develop（scope=worktree, action=check）")
    for check in find_checks(gate, "develop"):
        print(f"  {check.name}{fmt_action(check.action)}")
    print("\ncommit（scope=staged, action=write）")
    for check in find_checks(gate, "commit"):
        print(f"  {check.name}{fmt_action(check.action)}")
    print("\npush（scope=<upstream>...HEAD, action=check）")
    for check in find_checks(gate, "push"):
        print(f"  {check.name}{fmt_action(check.action)}")
    print("\nci（scope=<CI base>...HEAD, action=check）")
    for check in find_checks(gate, "ci"):
        print(f"  {check.name}{fmt_action(check.action)}")
    return 0


def fmt_action(action: str) -> str:
    return f" [{action}]" if action != "check" else ""


def split_passthrough(argv: list[str]) -> tuple[list[str], list[str]]:
    """按 ``--`` 切成「门禁自己的参数」与「原样透传给检查器的参数」。"""
    if "--" not in argv:
        return argv, []
    i = argv.index("--")
    return argv[:i], argv[i + 1 :]


def build_parser(prog: str | None = None) -> argparse.ArgumentParser:
    """门禁的参数定义 —— ``psc check`` 的 help 只有这一份。

    选面那几个参数与单个检查器同源（``runtime.checker.add_selection_args``），
    只在这里补聚合器自己的 ``--only`` / ``--list``。
    """
    parser = argparse.ArgumentParser(prog=prog, add_help=True)
    add_selection_args(parser)
    parser.add_argument(
        "--only",
        action="append",
        default=[],
        metavar="检查器名",
        help="只跑指定检查器（全名 check-xxx 或短名 xxx，可多次）",
    )
    parser.add_argument("--list", action="store_true", help="列出各阶段会跑的检查器")
    return parser


def _print_file_set(gate: Gate) -> bool:
    """打印本次的文件集与 base 是否已并入 HEAD；返回 base 是否已包含（非 diff 面恒真）。"""
    print("\n\033[1m== 0) 文件集 ==\033[0m")
    hand_picked = "（手填，覆盖默认）" if gate.scope.forced else "（默认）"
    if not (gate.scope.is_diff and gate.base):
        print(f"  scope = {gate.scope.raw}{hand_picked}")
        return True
    print(
        f"  scope = {gate.scope.raw}{hand_picked}"
        f"（base = {gate.base} [{git(ROOT, 'rev-parse', '--short', gate.base).stdout.strip()}], "
        f"head = {git(ROOT, 'rev-parse', '--short', 'HEAD').stdout.strip()}）"
    )
    ancestor = git(ROOT, "merge-base", "--is-ancestor", gate.base, "HEAD").returncode == 0
    if ancestor:
        print("  [ok] 已包含 base")
    else:
        print(f"  [FAIL] 未包含 base {gate.base}：先 git fetch origin && git rebase {gate.base}")
    return ancestor


def execute(argv: list[str] | None = None) -> int:
    """门禁入口：``psc check`` 落到这里。

    ``--`` 之后的参数原样追加到被选中的那个检查器命令行末尾（在公共参数之后，
    因此检查器自己的同名选项覆盖门禁给的默认值）。只允许配单个 ``--only``：
    同一串参数塞给多个检查器没有明确语义。
    """
    rest, passthrough = split_passthrough(list(sys.argv[1:] if argv is None else argv))
    args = build_parser().parse_args(rest)
    if passthrough and len(args.only) != 1:
        raise SystemExit("-- 之后的参数用于透传给单个检查器：必须同时用 --only 指定恰好一个检查器")

    gate = make_gate(args, passthrough)
    os.environ.setdefault("PYTHONUTF8", "1")
    os.environ.setdefault("PYTHONIOENCODING", "utf-8")

    if args.list:
        return list_checkers(gate)

    # 有检查器 import 不起来：门禁缺项比跑错更危险，直接拦（不能用"少跑几个"放行）。
    _metas, problems = find_checker_metas(CHECKERS_DIR)
    if problems:
        for problem in problems:
            print(f"[FAIL] 检查器加载失败 {problem.path.name}：{problem.error}")
        print("修掉导入错误再执行门禁")
        return 1

    check_only_names(gate)

    stage = normalize_stage(args.stage) or "develop"
    if stage == "commit":
        return run_staged(gate)

    ancestor = _print_file_set(gate)
    checks = find_checks(gate, stage)
    if gate.only and not checks:
        raise SystemExit(f"--only {', '.join(gate.only)} 在 {stage} 阶段没有可跑的检查器")
    failed, skipped = run_checks(gate, checks)
    if not ancestor:
        failed += 1

    print(f"\n== 汇总：FAIL={failed} SKIP={skipped}（scope={gate.scope.raw}）==")
    if failed:
        print("有失败项：修完再执行")
        return 1
    print("通过")
    return 0


class Check(Command):
    """``psc check``：门禁。检查器各自声明阶段，这里只负责按阶段调度。

    命令类与本文件同住：``psc/registry.py`` 显式 import 本模块即注册，参数与 help
    都借 ``build_parser`` 这一份。
    """

    name = "check"
    summary = "门禁：按阶段跑静态守卫 / 格式 / 构建检查"

    def parser(self, prog: str | None = None) -> argparse.ArgumentParser:
        return build_parser(prog)

    def run(self, argv: list[str], repo_root: Path) -> int:
        return execute(argv)
