#!/usr/bin/env python3
"""CI / 提交检查入口：就绪 runtime 底座，发现本目录的检查器并逐个执行。

检查器是继承 ``runtime.checker.Checker`` 的类，类体声明 `stages`；`stages` 可以是
阶段元组，也可以是 `{"commit": "write", "push": "check", "ci": "check"}` 这样的
阶段到动作映射。调度器按当前阶段选择检查器，并用 `--stage` / `--action` 把阶段和
动作传下去；`--only` 可只跑指定检查器（workflow 按 job 并行时用）；`--` 之后的参数
原样透传给那一个检查器，单跑不注入门禁的阶段/选面，与直调检查器脚本等价。
新增检查器只需在本目录放一个继承 `Checker` 的 .py，注册在 import 时完成。

两种调用同一份实现：脚本方式 ``python tools/ci/preflightcheck.py``、包方式
``python -m ci``。git hook 与 CI 都经 ``tools/psc/psc check`` 进来，不直调本文件。
"""

from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
from dataclasses import dataclass, field
from pathlib import Path

# tools/ 进 sys.path：脚本方式与 ``python -m ci`` 包方式都能 import runtime 底座。
_TOOLS = Path(__file__).resolve().parents[1]
if str(_TOOLS) not in sys.path:
    sys.path.insert(0, str(_TOOLS))
# 本目录进 sys.path：脚本方式与 ``python -m ci`` 包方式都能裸 import 同目录模块。
_HERE = Path(__file__).resolve().parent
if str(_HERE) not in sys.path:
    sys.path.insert(0, str(_HERE))

from runtime.command import Command  # noqa: E402
from runtime.env import ensure, jobs, tmpdir  # noqa: E402
from runtime.result import EXIT_SKIP, result_from_exit  # noqa: E402
from runtime.scope import STAGES, git, normalize_stage, parse_scope  # noqa: E402
from ci_registry import discover as registry_discover  # noqa: E402
from ci_registry import PROBLEMS as REGISTRY_PROBLEMS  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
CHECKERS_DIR = Path(__file__).resolve().parent

# argparse 自己的报错退出码也是 2，和检查器「声明跳过」的 2 撞车。这几条串能认出是参数问题。
USAGE_ERROR_MARKERS = (
    "unrecognized arguments",
    "the following arguments are required",
    "error: argument ",
)

PYTHON = ""  # _prepare() 填：解释器绝对路径
JOBS = ""  # _prepare() 填：并发度
TMP = Path(".")  # _prepare() 填：检查器日志目录
SCOPE = ""  # run() 填解析后的选面（用于展示与汇总）
RAW_SCOPE = ""  # 用户原样给的 --scope；空串表示"按 stage 默认"，要透传给检查器
BASE = ""
INCLUDE: tuple[str, ...] = ()
IGNORE: tuple[str, ...] = ()
ENV_OVERRIDES: tuple[str, ...] = ()
ONLY: tuple[str, ...] = ()
PASSTHROUGH: tuple[str, ...] = ()  # `--` 之后原样给检查器的参数（仅单跑）  # --only 指定的检查器名（全名或短名）
ENV = {"PYTHONUTF8": "1", "PYTHONIOENCODING": "utf-8"}


def _prepare() -> None:
    """就绪 runtime 底座并解析解释器 / 并发度 / 日志目录。

    import 本模块不改环境，也不读受管路径：只有真正要跑检查时才调这里。
    """
    global PYTHON, JOBS, TMP
    ensure()
    PYTHON = os.environ.get("PS_PYTHON") or sys.executable
    JOBS = str(int(os.environ.get("PS_JOBS") or jobs()))
    TMP = Path(os.environ.get("PS_TMPDIR") or tmpdir())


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
    # scope 是选面（staged / worktree / all / 路径 / "<base>...HEAD"），原样透传给检查器。
    # 值一律用 `=` 连接：免得以 `-` 开头的值被 argparse 当成另一个选项。
    args: list[str] = ["--root={root}", f"--scope={scope}", "--work", "{work}"]
    if stage:
        args.extend(("--stage", stage))
    if action:
        args.extend(("--action", action))
    for flag, values in (("--include", INCLUDE), ("--ignore", IGNORE), ("--env", ENV_OVERRIDES)):
        for value in values:
            args.append(f"{flag}={value}")
    return tuple(args)


def _picked(meta) -> bool:
    """``--only`` 可写全名（check-doc-links）或元数据短名（doc-links）。"""
    return meta.file.removesuffix(".py") in ONLY or meta.name in ONLY


def check_only_names() -> None:
    """``--only`` 写错名字立即报错：静默跑 0 个等于放行整道门禁。"""
    if not ONLY:
        return
    metas = registry_discover(CHECKERS_DIR)
    known = {m.file.removesuffix(".py") for m in metas} | {m.name for m in metas}
    unknown = [name for name in ONLY if name not in known]
    if unknown:
        available = ", ".join(sorted(m.file.removesuffix(".py") for m in metas))
        raise SystemExit(f"--only 未知检查器：{', '.join(unknown)}；可用：{available}")


def discover(stage: str) -> list[CheckSpec]:
    """检查器集合来自 ci_registry（``Checker`` 子类 import 即注册），只返回带 stages 的。

    注册表不含调度器自身、公共运行时与产品探测工具：它们没有继承 ``Checker``，
    所以不需要一份排除名单。
    """
    specs: list[CheckSpec] = []
    meta_stage = "push" if stage == "develop" else stage
    single = len(ONLY) == 1
    metas = registry_discover(CHECKERS_DIR)
    for meta in metas:
        if meta_stage not in meta.stages:
            continue
        if ONLY and not _picked(meta):
            continue
        # 透传用户原样给的选面：空串让检查器自己按 stage 取默认，
        # 这样"阶段默认"与"手填"在检查器里仍能区分（全仓型守卫靠这个决定收不收窄）。
        scope = RAW_SCOPE
        action = meta.action_for("commit" if stage == "commit" else meta_stage)
        base = BASE
        # 单跑（--only 恰好一个）不注入门禁的阶段/选面：它要的就是"原样跑这个检查器"，
        # 与 workflow 直调 tools/ci/check-*.py 逐字等价；多跑与全量才统一注入。
        args = (
            ("--root={root}", *PASSTHROUGH)
            if single
            else common_args(stage if stage in STAGES else "", action, scope, base)
        )
        specs.append(
            CheckSpec(
                "检查器",
                meta.file.removesuffix(".py"),
                str(meta.path.relative_to(ROOT)),
                args=args,
                env=ENV,
                log=TMP / f"preflight-{meta.file.removesuffix('.py')}.log",
                action=action,
            )
        )
    return specs


def expand(arg: str) -> list[str]:
    # 占位符可以出现在参数中间（`--root={root}`），所以按子串替换，不做整串相等判断。
    values = {
        "{base}": BASE,
        "{root}": str(ROOT),
        "{work}": str(ROOT / "build" / "check"),
        "{tmp}": str(TMP),
        "{python}": PYTHON,
        "{jobs}": JOBS,
    }
    for key, value in values.items():
        arg = arg.replace(key, value)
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
    output = ""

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
        output = _tail(log)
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
            output = result.stdout + result.stderr
            if rc:
                out = output.strip().splitlines()
                if out:
                    print("\n".join(out[-30:]))
        except FileNotFoundError:
            rc = 127
        except subprocess.TimeoutExpired:
            rc = 124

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
    print("\npush（scope=<upstream>...HEAD, action=check）")
    for check in discover("push"):
        print(f"  {check.name}{fmt_action(check.action)}")
    print("\nci（scope=<CI base>...HEAD, action=check）")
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


def split_passthrough(argv: list[str]) -> tuple[list[str], list[str]]:
    """按 ``--`` 切成「门禁自己的参数」与「原样透传给检查器的参数」。"""
    if "--" not in argv:
        return argv, []
    i = argv.index("--")
    return argv[:i], argv[i + 1 :]


def build_parser(prog: str | None = None) -> argparse.ArgumentParser:
    """门禁的参数定义 —— ``psc check`` 与 ``python -m ci`` 共用这一份，不另写一份 help。"""
    parser = argparse.ArgumentParser(prog=prog, add_help=True)
    parser.add_argument(
        "--scope",
        help=(
            "选择面：staged / unstaged / untracked / tracked / worktree / all"
            " / <路径或通配>（逗号分隔）/ <git diff 串>；不写则按 stage 默认"
        ),
    )
    parser.add_argument(
        "--stage",
        choices=STAGES,
        help="执行阶段：develop / commit / push / ci",
    )
    parser.add_argument("--include", action="append", default=[], help="只处理匹配的文件或目录")
    parser.add_argument("--ignore", action="append", default=[], help="忽略匹配的文件或目录")
    parser.add_argument("--env", action="append", default=[], metavar="KEY=VALUE", help="覆盖环境变量")
    parser.add_argument(
        "--only",
        action="append",
        default=[],
        metavar="检查器名",
        help="只跑指定检查器（全名 check-xxx 或短名 xxx，可多次）",
    )
    parser.add_argument("--list", action="store_true", help="列出各阶段会跑的检查器")
    return parser


def execute(argv: list[str] | None = None) -> int:
    """门禁入口：``python tools/ci/preflightcheck.py`` 与 ``psc check`` 共用这一份实现。

    ``--`` 之后的参数原样追加到被选中的那个检查器命令行末尾（在公共参数之后，
    因此检查器自己的同名选项覆盖门禁给的默认值）。只允许配单个 ``--only``：
    同一串参数塞给多个检查器没有明确语义。
    """
    global SCOPE, RAW_SCOPE, BASE, INCLUDE, IGNORE, ENV_OVERRIDES, ONLY, PASSTHROUGH
    rest, passthrough = split_passthrough(list(sys.argv[1:] if argv is None else argv))
    args = build_parser().parse_args(rest)

    INCLUDE = tuple(args.include)
    IGNORE = tuple(args.ignore)
    ENV_OVERRIDES = tuple(args.env)
    ONLY = tuple(args.only)
    PASSTHROUGH = tuple(passthrough)
    if passthrough and len(ONLY) != 1:
        raise SystemExit("-- 之后的参数用于透传给单个检查器：必须同时用 --only 指定恰好一个检查器")

    _prepare()
    os.environ.setdefault("PYTHONUTF8", "1")
    os.environ.setdefault("PYTHONIOENCODING", "utf-8")

    if args.list:
        return list_checkers()

    # 有检查器 import 不起来：门禁缺项比跑错更危险，直接拦（不能用"少跑几个"放行）。
    registry_discover(CHECKERS_DIR)
    if REGISTRY_PROBLEMS:
        for problem in REGISTRY_PROBLEMS:
            print(f"[FAIL] 检查器加载失败 {problem.path.name}：{problem.error}")
        print("修掉导入错误再执行门禁")
        return 1

    check_only_names()

    stage = normalize_stage(args.stage) or "develop"
    # 选面按 stage 取默认，显式给的照用（门的默认面只是默认，不是唯一合法值）。
    # 单跑不向检查器注入选面，门禁自己的文件集也就不该卡 CI base：按 all 展示。
    single = len(ONLY) == 1
    scope = parse_scope(args.scope or ("all" if single else None), stage, ROOT)
    SCOPE = scope.raw
    RAW_SCOPE = (args.scope or "").strip()
    BASE = scope.base
    if stage == "commit":
        return run_staged()

    print("\n\033[1m== 0) 文件集 ==\033[0m")
    hand_picked = "（手填，覆盖默认）" if scope.forced else "（默认）"
    if scope.is_diff and BASE:
        print(
            f"  scope = {SCOPE}{hand_picked}"
            f"（base = {BASE} [{git(ROOT, 'rev-parse', '--short', BASE).stdout.strip()}], "
            f"head = {git(ROOT, 'rev-parse', '--short', 'HEAD').stdout.strip()}）"
        )
        ancestor = git(ROOT, "merge-base", "--is-ancestor", BASE, "HEAD").returncode == 0
        if ancestor:
            print("  [ok] 已包含 base")
        else:
            print(f"  [FAIL] 未包含 base {BASE}：先 git fetch origin && git rebase {BASE}")
    else:
        ancestor = True
        print(f"  scope = {SCOPE}{hand_picked}")

    checks = discover(stage)
    if ONLY and not checks:
        raise SystemExit(f"--only {', '.join(ONLY)} 在 {stage} 阶段没有可跑的检查器")
    failed, skipped = run_checks(checks)
    if not ancestor:
        failed += 1

    print(f"\n== 汇总：FAIL={failed} SKIP={skipped}（scope={SCOPE}）==")
    if failed:
        print("有失败项：修完再执行")
        return 1
    print("通过")
    return 0


class Check(Command):
    """``psc check``：门禁。检查器各自声明阶段，这里只负责按阶段调度。

    命令类就住在门禁实现自己这个文件里：psc 扫到它即注册，参数与 help 都借
    ``build_parser`` 这一份，脚本方式 ``python tools/ci/preflightcheck.py`` 仍可直跑。
    """

    name = "check"
    summary = "门禁：按阶段跑静态守卫 / 格式 / 构建检查"

    def parser(self, prog: str | None = None) -> argparse.ArgumentParser:
        return build_parser(prog)

    def run(self, argv: list[str], repo_root: Path) -> int:
        return execute(argv)


if __name__ == "__main__":
    raise SystemExit(execute())
