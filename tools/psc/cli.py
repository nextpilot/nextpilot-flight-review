"""psc 顶层 CLI —— 注册表驱动的扁平一级命令门面。

对齐 git 的接口哲学：
- 一级即动词，命令由各域自己写（`Command` 子类），psc 只做发现与分发；
- 全局开关在前、命令开关在后；``psc help <cmd>`` 与 ``psc <cmd> -h`` 一致；
- 从 cwd 向上定位仓库，仓库外明确报错，不猜默认版本。

命令级 help 由命令自己的 ``parser()`` 渲染（参数只有一份定义）；
``psc --help`` 的列表来自 ``Command.registry``——命令类在 import 时自注册，
psc 只做门面（发现 + 分发 + help），不持有任何一个命令。
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

from runtime import env
from runtime.env import get_deps_root
from runtime.log import detect_env, get_logger, is_ci

from .registry import COMMANDS, PROBLEMS, CommandInfo, visible_commands

log = get_logger("cli")


def find_repo_root(start: Path | None = None) -> Path | None:
    """从 cwd 向上找仓库根：同时含 tools/psc 与 toolchain.json 的第一层。

    不靠写死的仓库名，多版本 checkout 各自被识别；仓库外返回 None。
    """
    cur = (start or Path.cwd()).resolve()
    for candidate in (cur, *cur.parents):
        if (candidate / "tools" / "psc").is_dir() and (candidate / "toolchain.json").is_file():
            return candidate
    return None


def _resolve_deps_root(argv: list[str]) -> Path | None:
    """环境根：``--root`` 优先，其余一律问 ``get_deps_root()``。

    “$PS_DEPS_ROOT → ~/.ps-deps”这条规则只有 env 一处，门面不另写一份。
    剥掉 env 的环境（CI 容器、单测）可能连 HOME / USERPROFILE 都没有，这时返回 None：
    调用方只是拿它前置受管 bin，不知道环境根就不前置，不能让门面崩在这里。
    """
    if "--root" in argv:
        i = argv.index("--root")
        if i + 1 < len(argv):
            return Path(argv[i + 1]).expanduser()
    try:
        return get_deps_root()
    except RuntimeError:
        return None


def _version() -> str:
    """发布版本：解析只有一份，在 ``toolchain.manifest``（读 versions.env 的 PS_APP_VERSION）。"""
    from runtime.toolchain.manifest import DepsManifest

    return DepsManifest.get_app_version()


def render_help(root: Path | None) -> str:
    """注册表驱动的 ``psc --help`` 正文。"""
    ver = _version()
    lines = [
        f"psc {ver} — PlotScope 统一命令行入口",
        "",
        "用法: psc <命令> [参数…]",
        "",
        "一级命令（动词式，模式用 flag；会 git 就会 psc）:",
    ]
    listed = visible_commands()
    # 列宽按最长命令名算：写死 12 会让 check-* 这类长名字和摘要粘成一串。
    width = max((len(c.name) for c in listed), default=0) + 2
    lines += [f"  {c.name:<{width}}{c.summary}" for c in listed]
    lines += [
        "",
        "全局: psc --help | psc help <命令> | psc --version",
        f"仓库: {root if root else '（当前不在仓库内）'}",
        "",
        "源码直调: python3 -m psc <命令>（CI 与仓库内用，不依赖安装）",
    ]
    return "\n".join(lines)


def render_command_help(c: CommandInfo) -> str:
    """命令级 help —— 正文由该命令类自己的 parser 生成。

    参数说明只存在 parser 一处（命令类从它的域里取，不重写），
    所以 ``psc <cmd> -h``、``psc help <cmd>`` 与下游自己的 ``-h`` 说的是同一份参数。
    """
    head = f"psc {c.name} — {c.summary}\n\n"
    return head + c.parser(f"psc {c.name}").format_help()


def build_parser() -> argparse.ArgumentParser:
    """注册表驱动的标准 argparse 子命令解析器。

    每个一级命令是一个 subparser：命令识别、`psc <cmd> -h`、未知命令报错都走
    标准 argparse。但子 parser 只用 REMAINDER 收参数、原样透传给下游（命令参数
    由该命令自己的 build_parser 定义，psc 门面不复制一份，避免双真源）。
    命令级 help 正文也来自那个 parser（见 render_command_help）。
    """
    ap = argparse.ArgumentParser(add_help=False, prog="psc")
    ap.add_argument("-h", "--help", action="store_true", help="打印帮助")
    ap.add_argument("--version", action="store_true", help="打印版本")

    sub = ap.add_subparsers(dest="command", metavar="<命令>")
    # help 是元命令（git 式 psc help <cmd>），与功能命令一起注册进子命令表。
    hp = sub.add_parser("help", help="查看某命令帮助", add_help=False)
    hp.add_argument("rest", nargs=argparse.REMAINDER)
    for c in COMMANDS.values():
        sp = sub.add_parser(
            c.name,
            help=c.summary if not c.hidden else argparse.SUPPRESS,
            add_help=False,  # -h 用 store_true 接住，正文由命令自己的 parser 渲染
        )
        # 接住 -h/--help，避免 argparse 当作未知参数报错；真正的 help 正文
        # 由 main 渲染注册表（保证与 psc help <cmd> 一处生成、完全一致）。
        sp.add_argument("-h", "--help", action="store_true", dest="sub_help")
        sp.add_argument("rest", nargs=argparse.REMAINDER)
    return ap


def main(argv: list[str] | None = None) -> int:
    argv = list(sys.argv[1:] if argv is None else argv)
    parser = build_parser()
    # 下游 flag（--json/--list/--config…）不在 psc 定义，会是 unknown；忽略它们，
    # 透传参数统一从原始 argv 切片（见下方 rest），避免 argparse 重排顺序。
    args, _ = parser.parse_known_args(argv)

    root = find_repo_root()
    # 域脚本加载失败时命令表会缺项：说出来，别让用户以为命令不存在。
    for problem in PROBLEMS:
        log.error(f"命令发现跳过 {problem.path.name}：{problem.error}")

    if args.version:
        log.raw(f"psc {_version()}")
        return 0
    if args.help and not args.command:
        log.raw(render_help(root))
        return 0
    if not args.command:
        log.raw(render_help(root))
        return 0

    name = args.command
    if name is None:
        # 没给子命令：argparse subparsers 非 required，这里补顶部 help。
        log.raw(render_help(root))
        return 0

    # 透传参数从原始 argv 切片（命令 token 之后），不依赖 argparse 的归集：
    # REMAINDER 遇 `-` 开头 token 会停，且 unknown 与 rest 会打乱原有顺序
    # （如 `build --config asan` → unknown=[--config], rest=[asan]）。
    # 命令名只出现一次且位于全局 flag 之后，index 定位到第一个即命令 token。
    rest = list(argv[argv.index(name) + 1 :])
    # psc help <cmd> 与 psc <cmd> -h 等价（git 式统一 help）。
    if name == "help":
        target = rest[0] if rest else None
        if target and target in COMMANDS:
            log.raw(render_command_help(COMMANDS[target]))
            return 0
        if target:
            log.error(f"未知命令 {target}")
            return 2
        log.raw(render_help(root))
        return 0

    # 未知命令已由 argparse subparsers 标准报错（exit 2），走到这里必是注册命令。
    cmd = COMMANDS[name]

    # 子 parser 的 -h/--help 由 store_true 接住；正文由门面渲染注册表，
    # 保证 ``psc <cmd> -h`` 与 ``psc help <cmd>`` 一致（help 一处生成）。
    if getattr(args, "sub_help", False) or "-h" in rest or "--help" in rest:
        log.raw(render_command_help(cmd))
        return 0

    if root is None:
        log.error("当前目录不在 PlotScope 仓库内（向上未找到 tools/psc + toolchain.json）。")
        log.error("请 cd 到仓库内再执行。")
        return 2

    log.info(f"执行 {name}" + (f" {' '.join(rest)}" if rest else ""))
    # 分发前按注册表把受管 bin 前置：check / build 靠 PATH 找 prettier、ninja、clang-format，
    # 让门禁结果只取决于注册表，不取决于当前 shell 有没有 source 过 env。
    deps_root = _resolve_deps_root(rest)
    if deps_root is not None:
        env.prepend_path(env.get_bin_dirs(deps_root))
    instance = cmd.instance()
    try:
        rc = int(instance.run(rest, root))
    except Exception as exc:  # 门面兜底：任何未捕获异常都要把问题打印出来，不能静默失败。
        log.error(f"命令 {name} 异常：{type(exc).__name__}: {exc}")
        return 1
    # 自举：装完工具链把 psc 壳落到 <root>/bin，新终端直接能用（dry-run 不落盘）。
    if rc == 0 and getattr(instance, "bootstrap", False) and "--dry-run" not in rest and deps_root is not None:
        from .shim import install

        install(root, deps_root)
    if rc != 0:
        # 核心诉求：CI / 开发里命令失败时，问题（命令 + 退出码 + 环境）必须醒目可见。
        where = "CI" if is_ci() else "本地"
        log.error(f"命令 {name} 失败（{where}/{detect_env()}，退出码 {rc}）。上方输出为失败详情，请据此定位。")
    else:
        log.ok(f"命令 {name} 完成（{detect_env()}）")
    return rc
