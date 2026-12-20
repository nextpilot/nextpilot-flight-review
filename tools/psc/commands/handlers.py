"""psc 一级命令转调层：门面在此，实现按分类各归其目录。

- setup 域（install/uninstall/doctor/repair/update/prepare）→ ``tools/setup/setup.py``
  的 ``Cli.main(argv)``；以 spec 加载为 ``ps_setup`` 模块（复用 test_ps_setup.py 的做法）。
- 门禁域（check）→ ``tools/ci/preflightcheck.py``，用子进程隔离 sys.argv / ROOT。
- build 域 → ``tools/build/``（构建执行器独立域，Phase 3 做实）。
- gen 域 → ``tools/codegen/`` 既有生成脚本（入口未统一，暂给提示指路）。
- pack 域 → 后续期实现，给出清晰提示而非静默 no-op。

转调保持既有入口的参数原样透传：psc 只多一层动词映射，不改参数语义。
"""

from __future__ import annotations

import importlib.util
import os
import shutil
import subprocess
import sys
from pathlib import Path

# setup.py check 的语义是"工具链体检"，在 psc 层改名叫 doctor（check 留给门禁）。
_SETUP_ACTION = {
    "setup_install": "install",
    "setup_uninstall": "uninstall",
    "setup_check": "check",
    "setup_repair": "repair",
    "setup_update": "update",
    "setup_prepare": "prepare",
}

_PENDING_PHASE = {"gen": 3, "pack": 4}

# 各域实现目录的门面指路：gen 的脚本在 codegen，不新建 gen 目录、不与 build 混放。
_PENDING_HINT = {
    "gen": "python3 tools/codegen/gen-seed-flights.py 或 tools/codegen/*-metadata.py",
    "pack": "相应打包脚本（后续期统一）",
}


def _load_setup(repo_root: Path):
    """以模块方式加载 setup.py（纯 stdlib，可安全 import）。"""
    path = repo_root / "tools" / "setup" / "setup.py"
    spec = importlib.util.spec_from_file_location("ps_setup", path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"无法加载 {path}")
    mod = importlib.util.module_from_spec(spec)
    sys.modules["ps_setup"] = mod
    spec.loader.exec_module(mod)
    return mod


def _resolve_root(argv: list[str]) -> Path:
    """与 setup 同一规则：$PS_DEPS_ROOT / --root / ~/.ps-deps。"""
    if "--root" in argv:
        i = argv.index("--root")
        if i + 1 < len(argv):
            return Path(argv[i + 1]).expanduser()
        return Path(os.environ.get("PS_DEPS_ROOT", str(Path.home() / ".ps-deps"))).expanduser()
    return Path(os.environ.get("PS_DEPS_ROOT", str(Path.home() / ".ps-deps"))).expanduser()


def _install_psc_shim(repo_root: Path, root: Path) -> None:
    """把 psc 入口壳装到 <root>/bin，使新终端敲 ``psc`` 即用（自举，不碰 setup.py）。

    壳从 cwd 定位仓库，与版本无关，故全版本共享一个 bin/psc。POSIX 下用 sh 壳；
    Windows 用同目录 psc.cmd 转调 python -m psc（Phase 1 仅 POSIX，Windows 留 Phase 4）。
    """
    if os.name == "nt":
        return
    src = repo_root / "tools" / "psc" / "psc"
    if not src.is_file():
        return
    bindir = root / "bin"
    bindir.mkdir(parents=True, exist_ok=True)
    dst = bindir / "psc"
    shutil.copyfile(src, dst)
    dst.chmod(0o755)


def _run_setup(action: str, argv: list[str], repo_root: Path) -> int:
    mod = _load_setup(repo_root)
    verb = _SETUP_ACTION[action]
    # doctor → setup check 的动词改写；其余动词名一致。
    rc = int(mod.Cli.main([verb, *argv]))
    # 自举：真实 install（非 dry-run）成功后把 psc 壳装进 bin。幂等、开销极小。
    if action == "setup_install" and rc == 0 and "--dry-run" not in argv:
        _install_psc_shim(repo_root, _resolve_root(argv))
    return rc


def _run_preflight(argv: list[str], repo_root: Path) -> int:
    script = repo_root / "tools" / "ci" / "preflightcheck.py"
    return subprocess.call([sys.executable, str(script), *argv], cwd=str(repo_root))


def _run_build(argv: list[str], repo_root: Path) -> int:
    """build 门面：转调 tools/build/ 域（单一真源 configs.py + engine.py）。"""
    # 以模块方式加载 tools/build，复用 python -m build 的同一份实现。
    build_dir = repo_root / "tools" / "build"
    if str(build_dir) not in sys.path:
        sys.path.insert(0, str(repo_root / "tools"))
    from build.__main__ import main as build_main

    return int(build_main(argv))


def _pending(name: str, argv: list[str], repo_root: Path) -> int:
    phase = _PENDING_PHASE.get(name, 3)
    hint = _PENDING_HINT.get(name, "相应工具脚本")
    from ..output import get_logger

    get_logger("handlers").error(f"``psc {name}`` 的统一入口计划在 Phase {phase} 迁入；当前可用：{hint}。")
    return 2


def handle(action: str, argv: list[str], repo_root: Path, extra: str = "") -> int:
    """统一转调入口。

    action  转调类别（见注册表 handler 的 lambda）
    argv    用户给该命令的原始参数（不含命令名）
    repo_root  cwd 定位到的仓库根
    extra   build/gen/pack 的命令名（phase_pending 用）
    """
    if action == "preflight":
        return _run_preflight(argv, repo_root)
    if action in _SETUP_ACTION:
        return _run_setup(action, argv, repo_root)
    if action == "build":
        return _run_build(argv, repo_root)
    if action == "phase_pending":
        return _pending(extra, argv, repo_root)
    raise RuntimeError(f"[psc] 未知转调动作 {action}")
