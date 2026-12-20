"""按 stage 的编排：对一堆组件做同一件事。

六个契约动词（``commands.py``）只声明参数，真正的活在这里——按 ``core.STAGES`` 的顺序
把某件事分发到每个组件：装、卸、挂载、修复、configure 期体检与结论汇总。
本模块不认识任何具体工具，装什么、怎么装全在 ``setup/<tool>.py``。
"""

from __future__ import annotations

import argparse
import os
import sys
from pathlib import Path

from runtime import env, log
from runtime.env import PLATFORM

from .core import (
    STAGES,
    ToolBase,
    ToolRegistry,
    in_category_order,
    in_stage_order,
)
from .manifest import DepsManifest
from .registry import Registry, lock_root


def _stage_rank(t: ToolBase) -> tuple[int, str]:
    """stage 词表内的排前面，没 stage 的（挂载组件）排最后。"""
    return (STAGES.index(t.stage) if t.stage in STAGES else len(STAGES), t.name)


def _pick(tools: dict[str, ToolBase], names: list[str], verb: str) -> list[ToolBase]:
    """按名字挑组件；顺序仍由 stage 决定，名字只做过滤。"""
    unknown = [n for n in names if n not in tools]
    if unknown:
        raise RuntimeError(f"未知组件 {'/'.join(unknown)}（可选：{'/'.join(tools)}）")
    return [t for t in in_stage_order(tools.values()) if t.name in names]


# ---------- install / uninstall ----------


def install_tools(
    m: DepsManifest,
    root: Path,
    names: list[str] | None = None,
    skip_system: bool = False,
    only: list[str] | None = None,
) -> None:
    """装：逐个调组件自己的 install_and_register()，装完它自己认领 repair()。

    names 为空是全量：单个失败记一行继续（一次装完该装的），最后统一报；
    点名装某个组件时失败直接抛——用户要的那一个没装上，没必要往下走。
    """
    tools = ToolRegistry.get_tools(m, root)
    if only:
        target = tools[names[0]] if names else next((t for t in tools.values() if t.partial), None)
        if target is None or not target.partial:
            raise RuntimeError(
                f"--only 只用于支持部分安装的组件（{'/'.join(n for n, t in tools.items() if t.partial)}）"
            )
        with lock_root(root):
            target.install_partial(only)
            Registry(root).write_env_files()
        return
    picks = _pick(tools, names, "install") if names else in_stage_order(tools.values())
    if skip_system:
        picks = [t for t in picks if t.stage != "system"]
    fails: list[str] = []
    with lock_root(root):
        env.ensure_dirs(root)
        for tool in picks:
            try:
                tool.install_and_register()
            except Exception as exc:
                if names:
                    raise
                fails.append(tool.name)
                log.info(f"{tool.name} 装失败：{exc}")
        Registry(root).write_env_files()
    if fails:
        raise RuntimeError(f"{'/'.join(fails)} 安装失败（{len(fails)} 个）：按上方提示补齐后重跑 install")


def uninstall_tools(m: DepsManifest, root: Path, names: list[str], force: bool) -> None:
    """卸：逐个调组件自己的 uninstall_and_unregister()，只删本工具装出来的实体。

    env.sh 与挂载、系统 / 用户自有的安装都不动；非交互场景必须 --force。
    """
    tools = ToolRegistry.get_tools(m, root)
    if names == ["all"]:
        names = [
            t.name
            for t in in_stage_order(tools.values())
            if t.detect_version() is not None and env.detect_source(t.name, root) == "managed"
        ]
        if not names:
            log.info("没有本工具装出来的受管组件可卸载（系统 / 用户自有的不动）")
            return
    picks = _pick(tools, names, "uninstall")
    if not force:
        if not sys.stdin.isatty():
            raise RuntimeError(f"非交互卸载需显式 --force：uninstall {' '.join(names)} --force")
        r = input(f"确认卸载受管组件 {' '.join(names)}？（env.sh / 挂载不受影响）[y/N] ")
        if r.strip().lower() not in ("y", "yes"):
            log.info("已取消")
            return
    with lock_root(root):
        for tool in picks:
            tool.uninstall_and_unregister()
        Registry(root).write_env_files()
    log.info("卸载完成。env 文件已按注册表重渲染（挂载与系统组件不受影响）")


def mount_all(m: DepsManifest, root: Path) -> None:
    """挂载各入口：谁有挂载动作谁来（默认实现是空的）。"""
    for tool in sorted(ToolRegistry.get_tools(m, root).values(), key=lambda t: t.name):
        tool.mount()
    log.info("挂载完成。新开终端 / VSCode 重开仓库即生效")


def run_repair(m: DepsManifest, root: Path) -> int:
    """让重写了 ``repair`` 的组件重新接线（重生成自举壳、ccache 策略、git hooks）。"""
    fails = 0
    for tool in sorted(ToolRegistry.get_tools(m, root).values(), key=_stage_rank):
        if "repair" not in vars(type(tool)) or not tool.is_applicable():
            continue
        try:
            tool.repair()
        except Exception as exc:
            fails += 1
            log.info(f"{tool.name} 修复失败：{exc}")
    return fails


# ---------- prepare：configure 一次算完（JSON 交接给 CMake） ----------


def _build_env(root: Path, rows: list[dict], tools: dict[str, ToolBase]) -> dict:
    """configure 期要注入的环境：受管 bin 前置、扫描命中的父目录，再叠加各组件声明的变量。

    只在此处拼 PATH：CMake 侧不再自己猜目录，避免两边各拼一份导致顺序不同。
    扫到的路径要不要前置由组件自述（``scan_on_path``，Qt 是 SDK 前缀而非可执行目录）。
    """
    scanned: list[str] = []
    for rec in rows:
        if not (rec["ok"] and rec["source"] == "scan" and rec["path"]):
            continue
        if not tools.get(rec["tool"]) or not tools[rec["tool"]].scan_on_path:
            continue
        parent = str(Path(rec["path"]).parent)
        if parent not in scanned:
            scanned.append(parent)
    head = [str(d) for d in env.get_bin_dirs(root)] + scanned
    entries = {"PS_DEPS_ROOT": str(root), "PATH": env.merge_path(head)}
    # 倒序遍历：qt、rust 排在体检表尾，它们的变量就落在 PATH 之后，键序与既有输出一致。
    for rec in reversed(rows):
        tool = tools.get(rec["tool"])
        if tool is not None:
            entries.update(tool.get_env_entries(rec))
    return entries


def prepare(
    m: DepsManifest,
    root: Path,
    cc: str | None = None,
    allow_install: bool = True,
    args: argparse.Namespace | None = None,
) -> dict:
    """体检 → 缺件补装 → 复查 → 算环境变量 → 收各组件自己的结论。

    判定口径与 doctor 完全一致（同一个 resolve），结果整理成 CMake 能直接落地的 JSON；
    各组件的结论键（qt / git_hook / ccache）由组件自述，本函数不认识任何具体工具。
    """
    env.ensure_dirs(root)
    tools = ToolRegistry.get_tools(m, root)
    ns = args if args is not None else _flag_defaults(tools)
    if cc is not None:
        ns.cc = cc
    messages: list[str] = []
    warnings: list[str] = []
    rows = [t.resolve(os.environ.get("RUSTUP_TOOLCHAIN", "")) for t in in_category_order(tools.values())]
    missing = [r["tool"] for r in rows if not r["ok"]]
    installed: list[str] = []
    if missing and allow_install:
        messages.append(f"缺少 [{', '.join(missing)}]，按安装表自动安装")
        try:
            install_tools(m, root, missing)
        except Exception as exc:
            warnings.append(f"补装失败：{exc}；按 doctor 的修法补齐")
        installed = list(missing)
        env.prepend_path(env.get_bin_dirs(root))  # 刚装的在受管 bin 里
        rows = [t.resolve(os.environ.get("RUSTUP_TOOLCHAIN", "")) for t in in_category_order(tools.values())]
        missing = [r["tool"] for r in rows if not r["ok"]]
    if missing:
        messages.append(f"仍有缺失：{', '.join(missing)}（psc doctor 看修法）")

    extras, gate_ok = _collect_extras(tools, rows, ns, messages, warnings)
    ok = all(r["ok"] for r in rows) and gate_ok
    if ok and not missing:
        messages.insert(0, f"环境自检通过（{len(rows)} 项）")
    return {
        "ok": ok,
        "get_platform": "windows" if PLATFORM.is_windows else "linux",
        "ps_deps_root": str(root),
        "missing": missing,
        "installed": installed,
        "tools": rows,
        "env": _build_env(root, rows, tools),
        **extras,
        "messages": messages,
        "warnings": warnings,
    }


def _flag_defaults(tools: dict[str, ToolBase]) -> argparse.Namespace:
    """不经命令行直接调 prepare 时，把各组件声明的开关兜成空值。"""
    ns = argparse.Namespace(cc="")
    for t in tools.values():
        for flag, _help, _env in t.cli_flags:
            setattr(ns, flag.removeprefix("--").replace("-", "_"), "")
    return ns


def _collect_extras(
    tools: dict[str, ToolBase],
    rows: list[dict],
    args: argparse.Namespace,
    messages: list[str],
    warnings: list[str],
) -> tuple[dict, bool]:
    """把各组件自己的 prepare 结论收成 JSON 的键（qt / git_hook / ccache …），返回 (键, 整体 ok)。

    键名、兜底形状、"参不参与整体 ok" 都由组件自述（``prepare_key`` / ``prepare_default`` /
    ``prepare_gate``）；这里不认识任何具体工具，也不写任何工具私有的键。
    """
    by_row = {r["tool"]: r for r in rows}
    extras: dict = {}
    gate_ok = True
    for name in sorted(tools):
        t = tools[name]
        if not t.prepare_key:
            continue
        state = t.prepare(by_row.get(t.get_row_key(), {}), args, messages, warnings)
        extras[t.prepare_key] = state if state is not None else dict(t.prepare_default)
        if t.prepare_gate and not extras[t.prepare_key].get("ok"):
            gate_ok = False
    return extras, gate_ok
