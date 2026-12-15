#!/usr/bin/env python3
"""架构反证：configure 守卫、plotscope-minimal 独立构建、逐模块剔除。

规则表不在这里：configure 守卫从 tools/ci/architecture_contract.py 读取唯一真源，
本文件只负责真跑一遍 configure / build 来反证守卫没有静默失效。
"""

from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import tempfile
from pathlib import Path

from check_runtime import bootstrap, jobs, run

STAGES = ("ci",)

bootstrap()
ROOT = Path.cwd()
JOBS = str(os.environ.get("PS_JOBS") or jobs())
WORK = ROOT / "build" / "arch-guard"
TMP = Path(os.environ.get("TMPDIR") or tempfile.gettempdir())


def tail(path: Path, lines: int) -> None:
    if path.is_file():
        text = path.read_text(encoding="utf-8", errors="replace").splitlines()
        print("\n".join(text[-lines:]))


def qt_plugin_dir(work: Path, fallback: Path) -> Path:
    """Qt 平台插件目录：优先取 configure 落进 cache 的 PS_QT_DIR，取不到退回 PS_QT_DIR 环境值。"""
    cache = work / "CMakeCache.txt"
    prefix = fallback
    if cache.is_file():
        for line in cache.read_text(encoding="utf-8", errors="replace").splitlines():
            if line.startswith("PS_QT_DIR:PATH="):
                prefix = Path(line.split("=", 1)[1].strip())
                break
    return prefix / "plugins" / "platforms"


def main() -> int:
    global ROOT, WORK, TMP
    parser = argparse.ArgumentParser(add_help=True)
    parser.add_argument("--quick", action="store_true", help="只做 configure 与 plotscope-minimal")
    parser.add_argument("--root", type=Path, default=Path.cwd(), help="仓库根，默认当前目录")
    parser.add_argument("--scope", default=None, help="保留公共接口")
    parser.add_argument("--stage", choices=("develop", "commit", "push", "ci"), default=None, help="保留公共接口")
    parser.add_argument("--action", choices=("check", "write"), default="check", help="保留公共接口")
    parser.add_argument("--include", action="append", default=(), help="只处理匹配的文件或目录")
    parser.add_argument("--ignore", action="append", default=(), help="忽略匹配的文件或目录")
    parser.add_argument("--env", action="append", default=(), metavar="KEY=VALUE", help="覆盖环境变量")
    parser.add_argument("--work", type=Path, default=None, help="构建目录，默认 <root>/build/arch-guard")
    parser.add_argument("--tmp", type=Path, default=None, help="日志目录，默认 TMPDIR")
    parser.add_argument("--files", nargs="*", default=(), help="保留公共接口")
    parser.add_argument("--dirs", nargs="*", default=(), help="保留公共接口")
    args = parser.parse_args()

    ROOT = args.root.expanduser().resolve()
    WORK = args.work.expanduser().resolve() if args.work else ROOT / "build" / "arch-guard"
    TMP = args.tmp.expanduser().resolve() if args.tmp else Path(os.environ.get("TMPDIR") or tempfile.gettempdir())
    TMP.mkdir(parents=True, exist_ok=True)

    qt_prefix = Path(
        os.environ.get("PS_QT_DIR")
        or Path(os.environ.get("PS_DEPS_ROOT") or Path.home() / ".ps-deps") / "toolchain/qt/6.8.3/gcc_64"
    )
    shutil.rmtree(WORK, ignore_errors=True)
    cmake_args = [
        "-S",
        ".",
        "-B",
        str(WORK),
        "-G",
        "Ninja",
        "-DPS_BUILD_TESTS=OFF",
        f"-DCMAKE_PREFIX_PATH={qt_prefix}",
    ]

    print("=== [1/3] configure 期守卫（含三条铁律源码级检查）===")
    cfg_log = TMP / "ps_arch_cfg.log"
    if run(["cmake", *cmake_args], root=ROOT, log=cfg_log).returncode:
        print("FAIL: configure/守卫未通过")
        tail(cfg_log, 30)
        return 1
    if cfg_log.is_file():
        lines = [
            line
            for line in cfg_log.read_text(encoding="utf-8", errors="replace").splitlines()
            if "守卫通过" in line or "架构守卫" in line
        ]
        print("\n".join(lines[-5:]))
    print("OK: configure + 守卫通过")

    print("=== [2/3] plotscope-minimal 独立构建 + 冒烟 ===")
    minimal_log = TMP / "ps_arch_minimal.log"
    if run(
        ["cmake", "--build", str(WORK), f"-j{JOBS}", "--target", "plotscope-minimal"], root=ROOT, log=minimal_log
    ).returncode:
        print("FAIL: plotscope-minimal 构建失败")
        tail(minimal_log, 30)
        return 1

    minimal_bin = WORK / "src/minimal/code/plotscope-minimal"
    if (minimal_bin.parent / f"{minimal_bin.name}.exe").is_file():
        minimal_bin = minimal_bin.parent / f"{minimal_bin.name}.exe"
    run_log = TMP / "ps_arch_minimal_run.log"
    env = os.environ.copy()
    env["QT_QPA_PLATFORM"] = "offscreen"
    env["PATH"] = str(qt_prefix / "bin") + os.pathsep + env.get("PATH", "")
    # 独立冒烟跑的是构建树里的 exe，不经 RuntimeDeploy 的 platforms/ 部署，
    # 需显式指到 Qt 的插件目录（doc: docs/develop/build-acceleration.md 排错项）。
    plugins = qt_plugin_dir(WORK, qt_prefix)
    if plugins.is_dir():
        env["QT_QPA_PLATFORM_PLUGIN_PATH"] = str(plugins)
    with run_log.open("wb") as handle:
        try:
            rc = subprocess.run(
                [str(minimal_bin), "--smoke"],
                cwd=ROOT,
                stdout=handle,
                stderr=subprocess.STDOUT,
                timeout=15,
                env=env,
                check=False,
            ).returncode
        except subprocess.TimeoutExpired:
            rc = 124
        except FileNotFoundError:
            rc = 127
    if rc:
        print("FAIL: plotscope-minimal 运行失败")
        tail(run_log, 20)
        return 1
    print("OK: plotscope-minimal 独立 build + run")

    if args.quick:
        print("=== --quick：跳过逐模块剔除 ===")
        return 0

    # 旧 product/assembly 已删除，完整产品入口尚未按 VSCode 贡献模型重建。
    # 目标不存在时本步不能真跑，否则会拿一个不存在的 target 假红；显式跳过并说明。
    dry_log = TMP / "ps_arch_dry_run.log"
    if run(
        ["cmake", "--build", str(WORK), "--target", "plotscope-gui", "--dry-run"],
        root=ROOT,
        log=dry_log,
    ).returncode:
        print("SKIP: plotscope-gui 目标尚未重建，模块剔除反证待完整产品入口回归后启用")
        print("=== 架构反证完成（3/3 跳过）===")
        return 0

    print("=== [3/3] 逐个剔除任一功能模块后完整产品仍能构建 ===")
    module_groups = [
        "ps_module_data;ps_module_data_gui",
        "ps_module_plot;ps_module_plot_gui",
        "ps_module_script;ps_module_script_gui",
        "ps_module_protocol;ps_module_protocol_gui",
        "ps_module_report;ps_module_report_gui",
        "ps_module_analysis",
        "ps_module_settings",
        "ps_module_workspace",
    ]

    fail_count = 0
    for module in module_groups:
        print(f"  剔除 {module:<50} ... ", end="", flush=True)
        drop_log = TMP / "ps_arch_drop.log"
        rc = run(
            ["cmake", *cmake_args, f"-DPS_DISABLE_MODULE={module}"],
            root=ROOT,
            log=drop_log,
        ).returncode
        if rc == 0:
            with drop_log.open("ab") as handle:
                rc = subprocess.run(
                    ["cmake", "--build", str(WORK), "-j", JOBS, "--target", "plotscope-gui"],
                    cwd=ROOT,
                    stdout=handle,
                    stderr=subprocess.STDOUT,
                    check=False,
                ).returncode
        if rc == 0:
            print("OK")
        else:
            print("FAIL")
            tail(drop_log, 25)
            fail_count += 1

    run(["cmake", *cmake_args, "-U", "PS_DISABLE_MODULE"], root=ROOT, log=TMP / "ps_arch_restore.log")

    if fail_count:
        print(f"FAIL: {fail_count} 个模块剔除后无法构建——存在模块间横向依赖或工作台依赖模块")
        return 1
    print(f"OK: 全部 {len(module_groups)} 个功能模块逐个剔除后 plotscope-gui 仍可构建")
    print("=== 架构反证全部通过 ===")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
