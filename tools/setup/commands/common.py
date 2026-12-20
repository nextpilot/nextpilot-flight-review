"""setup 域命令的共享逻辑：加载 setup.py、动词转调、安装根解析、psc 自举。

install/uninstall/doctor/repair/update/prepare 六个命令都经这里转调
本域的 ``setup.py`` 的 ``Cli.main``；setup.py 4090 行内核保持完整，不做深拆包。
语言说明：纯 Python + stdlib，无 C++ 对位概念、无三方底座，故无需豁免注释。
"""

from __future__ import annotations

import argparse
import importlib.util
import os
import shutil
import sys
from pathlib import Path

# 内核脚本与本文件同域，按本模块位置定位，不拼仓库相对路径。
_SETUP_SCRIPT = Path(__file__).resolve().parents[1] / "setup.py"

# 内核只加载一次：psc 的 -h 与未知参数校验都要取它，重复 exec 4090 行没有意义。
_CORE = None


def load_setup():
    """以模块方式加载 setup.py（纯 stdlib，可安全 import）。"""
    path = _SETUP_SCRIPT
    spec = importlib.util.spec_from_file_location("ps_setup", path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"无法加载 {path}")
    mod = importlib.util.module_from_spec(spec)
    sys.modules["ps_setup"] = mod
    spec.loader.exec_module(mod)
    return mod


def setup_core():
    """本域内核模块（只加载一次，供 run 与 parser 共用）。"""
    global _CORE
    if _CORE is None:
        _CORE = load_setup()
    return _CORE


def verb_parser(verb: str, prog: str) -> argparse.ArgumentParser:
    """借内核里那一份动词参数定义（动词参数的唯一真源在 setup.py，不在这里重写）。"""
    parser = setup_core().Cli.subparser(verb)
    parser.prog = prog
    return parser


def resolve_root(argv: list[str]) -> Path:
    """与 setup 同一规则：$PS_DEPS_ROOT / --root / ~/.ps-deps。"""
    if "--root" in argv:
        i = argv.index("--root")
        if i + 1 < len(argv):
            return Path(argv[i + 1]).expanduser()
        return Path(os.environ.get("PS_DEPS_ROOT", str(Path.home() / ".ps-deps"))).expanduser()
    return Path(os.environ.get("PS_DEPS_ROOT", str(Path.home() / ".ps-deps"))).expanduser()


def install_psc_shim(repo_root: Path, root: Path) -> None:
    """把 psc 入口壳装到 <root>/bin，使新终端敲 psc 即用（自举，不碰 setup.py）。

    壳从 cwd 定位仓库，与版本无关，故全版本共享一个 bin 下的入口。
    POSIX 装 sh 壳 ``psc``；Windows 装 ``psc.ps1`` + ``psc.cmd``
    （cmd 绕 ExecutionPolicy，两者同一实现）。源文件缺失时安静跳过。
    """
    names = ("psc.ps1", "psc.cmd") if os.name == "nt" else ("psc",)
    bindir = root / "bin"
    for name in names:
        src = repo_root / "tools" / "psc" / name
        if not src.is_file():
            continue
        bindir.mkdir(parents=True, exist_ok=True)
        dst = bindir / name
        shutil.copyfile(src, dst)
        if name == "psc":
            dst.chmod(0o755)


def run_setup(verb: str, argv: list[str], repo_root: Path, *, bootstrap: bool = False) -> int:
    """转调 setup.py 的一个动词。

    verb    传给 Cli.main 的动词名（doctor 传 "check"）
    bootstrap  install 成功后是否装 psc 壳（仅 install 用）
    """
    mod = setup_core()
    rc = int(mod.Cli.main([verb, *argv]))
    if bootstrap and rc == 0 and "--dry-run" not in argv:
        install_psc_shim(repo_root, resolve_root(argv))
    return rc
