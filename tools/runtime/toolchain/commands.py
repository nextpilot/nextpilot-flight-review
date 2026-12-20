"""六条 psc 一级命令：install / uninstall / doctor / repair / update / prepare。

这里只有命令身份与参数声明：``VerbCommand`` 收公共部分（环境根、组件私有开关、清单、
异常兜底），子类只声明自己的开关并把活交给 ``director.py``。命令与实现都只有一份，
单文件直跑（``python tools/setup/<tool>.py install``）走的也是这些类。
"""

from __future__ import annotations

import argparse
import json
import os
import sys
from dataclasses import dataclass
from pathlib import Path

from runtime import env, log
from runtime.command import Command
from runtime.env import get_deps_root

from .core import ToolBase, ToolRegistry, in_stage_order
from .director import (
    _pick,
    install_tools,
    mount_all,
    prepare,
    run_repair,
    uninstall_tools,
)
from .manifest import DepsManifest
from .registry import Registry, lock_root
from .report import check_rows, get_error_hint, render_detail, report


@dataclass(frozen=True)
class VerbContext:
    """命令执行上下文：读好的清单 + 环境根。"""

    m: DepsManifest
    root: Path


class VerbCommand(Command):
    """六个契约动词的共同部分：环境根、组件私有开关、清单加载与异常兜底。

    子类只写自己的专属开关（``configure``）与动作（``perform``），参数与行为各一份。
    """

    #: 契约动词名（组件侧敲的那个词）；``doctor`` 对应契约里的 ``check``。
    verb = ""
    #: 这个动词是否作用于单个组件（是则参数第一个位置就是组件名）。
    scoped = False

    def configure(self, ap: argparse.ArgumentParser) -> None:
        ap.add_argument("--root", default="", help="环境根；缺省按 $PS_DEPS_ROOT 或 ~/.ps-deps")
        # 组件的私有路径开关由组件自述，这里不硬编码任何具体开关
        for flag, text, _envar in ToolBase.get_all_flags():
            ap.add_argument(flag, default="", help=text)

    def run(self, argv: list[str], repo_root: Path) -> int:
        args = self.parser(f"psc {self.name}").parse_args(argv)
        # -D 的下沉：命令行给出的值优先于环境变量，先落进本进程环境，
        # 后面的落点推断（QtTool 扫描等）就按"用户显式指定"处理，不用各写一套分支。
        for flag, _text, envar in ToolBase.get_all_flags():
            value = getattr(args, flag.removeprefix("--").replace("-", "_"), "")
            if value and envar:
                os.environ[envar] = str(Path(value).expanduser())
        try:
            return int(self.execute(args, repo_root))
        except Exception as exc:
            # 不只 RuntimeError：解压损坏抛 BadZipFile、落盘失败抛 OSError，
            # 逃到顶层就是裸 traceback。统一成一行 [psc]；KeyboardInterrupt 不受影响。
            print(f"[psc] {type(exc).__name__}: {exc}", file=sys.stderr)
            hint = get_error_hint(str(exc))
            if hint:
                print(f"[psc] 下一步：{hint}", file=sys.stderr)
            if os.environ.get("PS_SETUP_DEBUG"):
                raise
            return 1

    def execute(self, args: argparse.Namespace, repo_root: Path) -> int:
        """公共前置：环境根、受管 bin、清单；然后交给子类的 perform。"""
        if self.verb == "update" and not getattr(args, "names", []) and not getattr(args, "update_hashes", False):
            return self.perform(None, args)  # 只读清单：不碰 PS_DEPS_ROOT、不改 env
        root = Path(args.root).expanduser() if args.root else get_deps_root()
        env.prepend_path(env.get_bin_dirs(root))  # 受管 bin 入 PATH，命令一律按名字解析
        m = DepsManifest()  # 第一次真正读清单；缺/坏清单在这里变成一句话，不是裸栈
        quiet = self.verb == "prepare" or (self.verb == "check" and getattr(args, "json", False))
        if not quiet:
            log.info(f"工具链版本：{m.source}")
        return self.perform(VerbContext(m, root), args)

    def perform(self, ctx: VerbContext | None, args: argparse.Namespace) -> int:
        raise NotImplementedError(f"{type(self).__name__}.perform 未实现")


class Install(VerbCommand):
    name = "install"
    summary = "装工具链组件（不给组件就全量装）"
    verb = "install"
    scoped = True
    #: psc 装成功后把入口壳落到 <root>/bin，新终端直接能用。
    bootstrap = True

    def configure(self, ap: argparse.ArgumentParser) -> None:
        super().configure(ap)
        ap.add_argument("names", nargs="*", metavar="组件", help="组件名；不给=全量")
        ap.add_argument("--dry-run", action="store_true", help="只列出将做什么，不改磁盘")
        ap.add_argument(
            "--only",
            nargs="+",
            default=[],
            metavar="包",
            help="配 python 用：只补 requirements 里这几项（版本仍取 requirements）",
        )
        ap.add_argument("--skip-system", action="store_true", help=argparse.SUPPRESS)

    def perform(self, ctx: VerbContext | None, args: argparse.Namespace) -> int:
        assert ctx is not None
        names = list(args.names)
        only = list(args.only or [])
        if only and names != ["python"]:
            raise RuntimeError("--only 只用于 install python（只补 requirements 里指定的包）")
        if args.dry_run:
            tools = ToolRegistry.get_tools(ctx.m, ctx.root)
            picks = _pick(tools, names, "install") if names else in_stage_order(tools.values())
            for tool in picks:
                if not args.skip_system or tool.stage != "system":
                    log.info(f"将安装 {tool.name}")
            if only:
                log.info(f"只补 pip 包：{'、'.join(only)}")
            log.info("dry-run：未改动任何文件")
            return 0
        install_tools(ctx.m, ctx.root, names, skip_system=args.skip_system, only=only)
        if names:
            return 0
        # 全量的收尾：env 已由 install_tools 落盘，这里体检 + 挂入口
        report(ctx.m, ctx.root)
        mount_all(ctx.m, ctx.root)
        log.info("完成。新开终端 / VSCode / Windows Terminal 即已就绪，可直接 cmake --preset default")
        return 0


class Uninstall(VerbCommand):
    name = "uninstall"
    summary = "卸工具链组件"
    verb = "uninstall"
    scoped = True

    def configure(self, ap: argparse.ArgumentParser) -> None:
        super().configure(ap)
        ap.add_argument("names", nargs="+", metavar="组件", help="组件名；all=全部")
        ap.add_argument("--dry-run", action="store_true", help="只列出将做什么，不改磁盘")
        ap.add_argument("--force", action="store_true", help="跳过确认")

    def perform(self, ctx: VerbContext | None, args: argparse.Namespace) -> int:
        assert ctx is not None
        names = list(args.names)
        if args.dry_run:
            tools = ToolRegistry.get_tools(ctx.m, ctx.root)
            picks = [t.name for t in in_stage_order(tools.values())] if names == ["all"] else names
            for n in picks:
                log.info(f"将卸载 {n}（来源 {env.detect_source(n, ctx.root)}；只删 managed 的实体）")
            log.info("dry-run：未改动任何文件")
            return 0
        uninstall_tools(ctx.m, ctx.root, names, force=args.force)
        return 0


class Doctor(VerbCommand):
    """体检。契约动词叫 ``check``，门面里叫 ``doctor``（``check`` 是门禁命令）。"""

    name = "doctor"
    summary = "工具链体检：实测 / 要求 / 来源 / 落点 / 修法"
    verb = "check"
    scoped = True

    def configure(self, ap: argparse.ArgumentParser) -> None:
        super().configure(ap)
        ap.add_argument("names", nargs="*", metavar="组件", help="只查某一样时给组件名；不给=全查")
        ap.add_argument("--json", action="store_true", help="机器可读输出")

    def perform(self, ctx: VerbContext | None, args: argparse.Namespace) -> int:
        assert ctx is not None
        names = list(args.names)
        if len(names) > 1:
            raise RuntimeError(f"体检只接受一个组件名，实际给了 {' '.join(names)}")
        rows, ok = check_rows(ctx.m, ctx.root, only=names[0] if names else None)
        if args.json:
            print(json.dumps({"ok": ok, "ps_deps_root": str(ctx.root), "tools": rows}, ensure_ascii=False, indent=2))
        else:
            print(render_detail(ctx.m, ctx.root, rows))
        return 0 if ok else 1


class Repair(VerbCommand):
    name = "repair"
    summary = "重新接线（env / 自举壳 / hooks / 入口），状态用 doctor 看"
    verb = "repair"

    def configure(self, ap: argparse.ArgumentParser) -> None:
        super().configure(ap)
        ap.add_argument("--check", action="store_true", help=argparse.SUPPRESS)

    def perform(self, ctx: VerbContext | None, args: argparse.Namespace) -> int:
        assert ctx is not None
        if args.check:
            return self._check(ctx)
        with lock_root(ctx.root):
            Registry(ctx.root).reconcile(in_stage_order(ToolRegistry.get_tools(ctx.m, ctx.root).values()))
            Registry(ctx.root).write_env_files()
            fails = run_repair(ctx.m, ctx.root)
            mount_all(ctx.m, ctx.root)
        return 0 if fails == 0 else 1

    def _check(self, ctx: VerbContext) -> int:
        """只比对不落盘：各组件自己的 ``verify()`` 报与本仓库产物不一致的项（CI 用）。"""
        bad = 0
        for tool in in_stage_order(ToolRegistry.get_tools(ctx.m, ctx.root).values()):
            for item in tool.verify():
                bad += 1
                print(f"{tool.name}：{item} 与清单不一致；跑 psc repair 重新生成", file=sys.stderr)
        if bad:
            return 1
        log.info("组件产物与清单一致")
        return 0


class Update(VerbCommand):
    name = "update"
    summary = "更新工具链到 requirements 指定的版本"
    verb = "update"
    scoped = True

    def configure(self, ap: argparse.ArgumentParser) -> None:
        super().configure(ap)
        ap.add_argument("names", nargs="*", metavar="组件", help="组件名；不给=只列清单版本")
        ap.add_argument("--json", action="store_true", help="机器可读输出")
        ap.add_argument("--update-hashes", action="store_true", help="重算 artifacts 的 sha256（默认只报差异）")
        ap.add_argument("--write", action="store_true", help="与 --update-hashes 配合：确认后写回 toolchain.json")

    def perform(self, ctx: VerbContext | None, args: argparse.Namespace) -> int:
        names = list(args.names)
        if args.update_hashes:
            return DepsManifest.update_hashes(names, write=bool(args.write))
        if names:
            assert ctx is not None
            tools = ToolRegistry.get_tools(ctx.m, ctx.root)
            with lock_root(ctx.root):
                for tool in _pick(tools, names, "update"):
                    tool.update()
                Registry(ctx.root).write_env_files()
            log.info(f"已更新 {'/'.join(names)}")
            return 0
        vals = DepsManifest.get_exact_versions()
        if args.json:
            print(json.dumps(vals, ensure_ascii=False, indent=2))
        else:
            print(f"{'tool':<11}版本")
            for k, v in vals.items():
                print(f"{k:<11}{v}")
        return 0


class Prepare(VerbCommand):
    name = "prepare"
    summary = "configure 一次算完（内部接口，configure 门禁调用）"
    verb = "prepare"
    hidden = True

    def configure(self, ap: argparse.ArgumentParser) -> None:
        super().configure(ap)
        ap.add_argument("--cc", default="", help=argparse.SUPPRESS)
        ap.add_argument("--out", default="", help=argparse.SUPPRESS)
        ap.add_argument("--no-install", action="store_true", help=argparse.SUPPRESS)

    def perform(self, ctx: VerbContext | None, args: argparse.Namespace) -> int:
        assert ctx is not None
        # JSON 走 stdout 或 --out 文件；日志（含子进程输出）让到 stderr，两边不串。
        with log.redirect(sys.stderr):
            rep = prepare(ctx.m, ctx.root, cc=args.cc or None, allow_install=not args.no_install, args=args)
            text = json.dumps(rep, ensure_ascii=False, indent=2)
            if args.out:
                Path(args.out).parent.mkdir(parents=True, exist_ok=True)
                Path(args.out).write_text(text + "\n", encoding="utf-8")
                log.info(f"门禁结论：{args.out}")
            else:
                print(text)
                sys.stdout.flush()
        return 0 if rep["ok"] else 1
