"""psc 一级命令：setup 域的六个动词，转调本域 ``setup.py`` 的 ``Cli.main``。

命令就是一个继承 ``runtime.command.Command`` 的类，psc 扫到即注册；参数与 help
全部借 ``setup.py`` 里那一份动词 parser（``Cli.subparser``），不在这里重写。
``setup.py`` 的内核保持完整，不做深拆包。

动词与命令名是两件事：``doctor`` 转调内核的 ``check``（``check`` 一名留给门禁）。
``prepare`` 是 configure 门禁调的内部接口，不进 ``psc --help``。
"""

from __future__ import annotations

import argparse
import importlib.util
import os
import shutil
import sys
from pathlib import Path

# tools/ 进 sys.path：命令模板在 runtime 底座里，脚本方式直跑也能 import。
_TOOLS = Path(__file__).resolve().parents[1]
if str(_TOOLS) not in sys.path:
    sys.path.insert(0, str(_TOOLS))

from runtime.command import Command  # noqa: E402

# 内核脚本与本文件同域，按本模块位置定位，不拼仓库相对路径。
_SETUP_SCRIPT = Path(__file__).resolve().parent / "setup.py"

# 内核只加载一次：psc 的 -h 与未知参数校验都要取它，重复 exec 没有意义。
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

    verb      传给 Cli.main 的动词名（doctor 传 "check"）
    bootstrap install 成功后是否装 psc 壳（仅 install 用）
    """
    mod = setup_core()
    rc = int(mod.Cli.main([verb, *argv]))
    if bootstrap and rc == 0 and "--dry-run" not in argv:
        install_psc_shim(repo_root, resolve_root(argv))
    return rc


class VerbCommand:
    """六个动词共用的转调混入：子类只声明 name / summary / verb（+ hidden / bootstrap）。"""

    verb = ""
    bootstrap = False

    def parser(self, prog: str | None = None) -> argparse.ArgumentParser:
        return verb_parser(self.verb, prog or f"psc {self.name}")

    def run(self, argv: list[str], repo_root: Path) -> int:
        return run_setup(self.verb, argv, repo_root, bootstrap=self.bootstrap)


class Install(VerbCommand, Command):
    name = "install"
    summary = "装工具链组件（不给组件就全量装）"
    verb = "install"
    bootstrap = True


class Uninstall(VerbCommand, Command):
    name = "uninstall"
    summary = "卸工具链组件"
    verb = "uninstall"


class Doctor(VerbCommand, Command):
    name = "doctor"
    summary = "工具链体检：实测 / 要求 / 来源 / 落点 / 修法"
    verb = "check"


class Repair(VerbCommand, Command):
    name = "repair"
    summary = "重新接线（env / 薄壳 / hooks / 入口），状态用 doctor 看"
    verb = "repair"


class Update(VerbCommand, Command):
    name = "update"
    summary = "更新工具链到 requirements 指定的版本"
    verb = "update"


class Prepare(VerbCommand, Command):
    name = "prepare"
    summary = "configure 一次算完（内部接口，configure 门禁调用）"
    verb = "prepare"
    hidden = True
