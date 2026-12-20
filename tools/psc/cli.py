"""psc 顶层 CLI —— 注册表驱动的扁平一级命令门面。

对齐 git 的接口哲学：
- 一级即动词，help 从注册表一处生成（新增命令 = 加一条 Command）；
- 全局开关在前、命令开关在后；``psc help <cmd>`` 与 ``psc <cmd> -h`` 一致；
- 从 cwd 向上定位仓库，仓库外明确报错，不猜默认版本。

实现在 commands/ 下；Phase 1 全部转调既有入口，见 handlers.py。
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

from .output import detect_env, get_logger, is_ci
from .registry import COMMANDS, Command, visible_commands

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


def _version(root: Path) -> str:
    """发布版本读 versions.env 的 PS_APP_VERSION —— 与 setup.py 同一真源。"""
    import re

    try:
        text = (root / "versions.env").read_text(encoding="utf-8")
    except OSError:
        return "0.0.0-unknown"
    hit = re.search(r"^PS_APP_VERSION=(\S+)", text, re.M)
    return hit.group(1) if hit else "0.0.0-unknown"


def render_help(root: Path | None) -> str:
    """注册表驱动的 ``psc --help`` 正文。"""
    ver = _version(root) if root else "?"
    lines = [
        f"psc {ver} — PlotScope 统一命令行入口",
        "",
        "用法: psc <命令> [参数…]",
        "",
        "一级命令（动词式，模式用 flag；会 git 就会 psc）:",
    ]
    for c in visible_commands():
        tag = "" if c.phase == 1 else f"  [Phase {c.phase}]"
        lines.append(f"  {c.name:<12}{c.summary}{tag}")
    lines += [
        "",
        "全局: psc --help | psc help <命令> | psc --version",
        f"仓库: {root if root else '（当前不在仓库内）'}",
        "",
        "源码直调: python3 -m psc <命令>（CI 与仓库内用，不依赖安装）",
    ]
    return "\n".join(lines)


def render_command_help(c: Command) -> str:
    lines = [
        f"psc {c.name} — {c.summary}",
        "",
        f"用法: {c.usage}",
        "",
        c.detail,
    ]
    if c.flags:
        lines += ["", "选项:", *(f"  {f}" for f in c.flags)]
    return "\n".join(lines)


def build_parser() -> argparse.ArgumentParser:
    ap = argparse.ArgumentParser(add_help=False, prog="psc")
    ap.add_argument("command", nargs="?", help="一级命令；省略则打印帮助")
    ap.add_argument("-h", "--help", action="store_true", help="打印帮助")
    ap.add_argument("--version", action="store_true", help="打印版本")
    ap.add_argument("rest", nargs=argparse.REMAINDER)
    return ap


def main(argv: list[str] | None = None) -> int:
    argv = list(sys.argv[1:] if argv is None else argv)
    parser = build_parser()
    args = parser.parse_args(argv)

    root = find_repo_root()

    if args.version:
        log.raw(f"psc {_version(root) if root else '?'}")
        return 0
    if args.help and not args.command:
        log.raw(render_help(root))
        return 0
    if not args.command:
        log.raw(render_help(root))
        return 0

    name = args.command
    # psc help <cmd> 与 psc <cmd> -h 等价。
    if name == "help":
        target = args.rest[0] if args.rest else None
        if target and target in COMMANDS:
            log.raw(render_command_help(COMMANDS[target]))
            return 0
        if target:
            log.error(f"未知命令 {target}")
            return 2
        log.raw(render_help(root))
        return 0

    cmd = COMMANDS.get(name)
    if cmd is None:
        log.error(f"未知命令 {name}；用 ``psc --help`` 看命令清单。")
        return 2

    rest = list(args.rest)
    # argparse 的 REMAINDER 会把命令后的 -h/--help 收进 rest，顶层 action 捕获不到；
    # 这里手动识别，保证 ``psc <cmd> -h`` 与 ``psc help <cmd>`` 一致（git 式统一 help）。
    if args.help or "-h" in rest or "--help" in rest:
        log.raw(render_command_help(cmd))
        return 0

    if root is None:
        log.error("当前目录不在 PlotScope 仓库内（向上未找到 tools/psc + toolchain.json）。")
        log.error("请 cd 到仓库内再执行。")
        return 2

    if cmd.handler is None:
        log.error(f"命令 {name} 尚无实现。")
        return 2

    log.info(f"执行 {name}" + (f" {' '.join(rest)}" if rest else ""))
    try:
        rc = int(cmd.handler(rest, root))
    except Exception as exc:  # 门面兜底：任何未捕获异常都要把问题打印出来，不能静默失败。
        log.error(f"命令 {name} 异常：{type(exc).__name__}: {exc}")
        return 1
    if rc != 0:
        # 核心诉求：CI / 开发里命令失败时，问题（命令 + 退出码 + 环境）必须醒目可见。
        where = "CI" if is_ci() else "本地"
        log.error(f"命令 {name} 失败（{where}/{detect_env()}，退出码 {rc}）。上方输出为失败详情，请据此定位。")
    else:
        log.ok(f"命令 {name} 完成（{detect_env()}）")
    return rc
