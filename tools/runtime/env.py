"""工具链与环境 —— psc / ci / build / setup 共用的唯一真源。

三件事都在这里，因为它们互相咬合、拆开就会各写一份：

    平台策略        Platform / WindowsPlatform / LinuxPlatform，只答「这台机器跟别的差在哪」
    路径布局        RepoPathLayout（仓库内的落点）；环境根只认一个默认值
    环境事实与施加   根在哪、解释器是谁、PATH 怎么补、控制台编码、受管还是系统自带

**环境根里没有"每个工具装哪儿"的目录表**：组件自己决定落点，装完写进注册表；
地基只提供两样所有工具共用的东西——默认根（``$PS_DEPS_ROOT``，缺省 ``~/.ps-deps``）
与受管入口目录 ``<root>/bin``。要前置到 PATH 的目录一律从注册表读，地基不认识任何
具体工具名。

只做「解析与取值」，import 时不改环境：需要环境就绪的调用方显式调 ``apply_env()``
或惰性 ``ensure_env()``。OS 判定只有 ``get_platform()`` 一处，``PLATFORM`` 由它派生。
"""

from __future__ import annotations

import os
import platform
import shutil
import sys
import tempfile
from collections.abc import Sequence
from pathlib import Path

# ---------- OS 判定：唯一一处 ----------


def get_platform() -> str:
    if os.name == "nt" or sys.platform.startswith("win"):
        return "windows"
    if sys.platform == "darwin":
        return "darwin"
    if sys.platform.startswith("linux"):
        return "linux"
    return "other"


def is_windows() -> bool:
    return get_platform() == "windows"


# ---------- 平台策略：只答差异 ----------


class Platform:
    """平台策略基类：默认值即 POSIX 语义，Windows 覆盖需要变的部分。

    WindowsPlatform —— Program Files 扫描、VS 实例发现（含 Build Tools）、
                       受管入口用复制（无软链特权）、Qt 只认 MSVC ABI
    LinuxPlatform   —— 系统路径已在 PATH、受管入口用软链、Qt 用 gcc ABI
    """

    name = "linux"
    is_windows = False
    exe_suffix = ""

    @staticmethod
    def get_machine_arch() -> str:
        """发布包用的架构名：x86_64 / aarch64。

        Windows 报 AMD64 / ARM64，Linux 报 x86_64 / aarch64；rustup 的 archive
        路径只认后一套写法，统一在这里翻译，工具类里不写 arch 判断。
        """
        mach = platform.machine().lower()
        if mach in ("arm64", "aarch64"):
            return "aarch64"
        return "x86_64"

    # ---- 已装软件的落点 ----

    def get_program_roots(self) -> list[Path]:
        """有包管理器/标准前缀的平台不需要扫：PATH 已经覆盖。"""
        return []

    # ---- 受管入口 ----

    def make_executable_link(self, src: Path, dst: Path) -> None:
        """把可执行文件挂进 $PS_DEPS_ROOT/bin。"""
        dst.parent.mkdir(parents=True, exist_ok=True)
        if dst.is_symlink() or dst.exists():
            dst.unlink()
        os.symlink(src, dst)


class WindowsPlatform(Platform):
    """Windows：工具多半不在 PATH 上，靠扫 Program Files / VS 实例补足。"""

    name = "windows"
    is_windows = True
    exe_suffix = ".exe"

    def get_program_roots(self) -> list[Path]:
        roots = []
        for var in ("ProgramFiles", "ProgramFiles(x86)"):
            v = os.environ.get(var)
            if v:
                roots.append(Path(v))
        la = os.environ.get("LOCALAPPDATA")
        if la:
            roots += [Path(la) / "Programs", Path(la) / "Microsoft" / "WinGet" / "Links"]
        return roots

    def make_executable_link(self, src: Path, dst: Path) -> None:
        """Windows 普通用户没有软链特权，复制一份最稳（体积代价可接受）。"""
        dst.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(src, dst)


class LinuxPlatform(Platform):
    """Linux：系统包管理器把工具都装在 PATH 上，受管入口用软链即可，Qt 走 gcc ABI。"""

    name = "linux"
    is_windows = False
    exe_suffix = ""


PLATFORM: Platform = WindowsPlatform() if is_windows() else LinuxPlatform()


# ---------- 路径布局：受管目录的唯一拼装点 ----------


# ---------- 环境根：只有一个默认值 + 一个共用入口目录 ----------


def get_managed_bin(root: Path | None = None) -> Path:
    """受管入口目录 ``<root>/bin``：所有组件把可执行入口挂这里，也是唯一全局进 PATH 的目录。"""
    return (get_deps_root() if root is None else Path(root)) / "bin"


def get_downloads_dir(root: Path | None = None) -> Path:
    """共用下载暂存区 ``<root>/caches/downloads``（组件下载大包时落这里，不是谁的私有目录）。"""
    return (get_deps_root() if root is None else Path(root)) / "caches" / "downloads"


def get_bin_dirs(root: Path | None = None) -> list[Path]:
    """要前置到 PATH 的受管目录：入口目录 + 注册表里各组件申报的目录。

    组件装完在 ``registry.json`` 里申报「我的 bin 在哪」，这里只照着表拼 PATH ——
    地基不认识任何具体工具，新增组件不必改本函数。
    """
    base = get_deps_root() if root is None else Path(root)
    dirs = [base / "bin"]
    try:
        from .toolchain.registry import Registry

        dirs += [Path(d) for d in Registry(base).get_path_list()]
    except (ImportError, OSError, RuntimeError, ValueError):
        pass
    return dirs


def ensure_dirs(root: Path | None = None) -> None:
    """装前准备两个共用目录：入口目录与下载暂存区。组件自己的目录由组件自己建。"""
    for directory in (get_managed_bin(root), get_downloads_dir(root)):
        directory.mkdir(parents=True, exist_ok=True)


class RepoPathLayout:
    """代码仓库内的路径布局（与 PS_DEPS_ROOT 无关，只随 __file__ 走）。"""

    RUST_TOML = Path("src") / "plotscope" / "dataset" / "common" / "model" / "kernel" / "rust-toolchain.toml"

    def __init__(self, root: Path):
        self.root = root
        self.rust_toml = root / self.RUST_TOML
        self.toolchain_json = root / "toolchain.json"
        self.githooks = root / ".githooks"
        self.git = root / ".git"
        self.vscode = root / ".vscode"
        self.settings = self.vscode / "settings.json"
        self.logo = root / "docs" / "assets" / "logo.png"
        self.tools = root / "tools"
        self.setup = self.tools / "setup"


REPO = RepoPathLayout(Path(__file__).resolve().parent.parent.parent)


# ---------- 环境事实 ----------


def get_deps_root() -> Path:
    """环境根：``$PS_DEPS_ROOT`` 优先，缺省 ``~/.ps-deps``。所有受管安装的默认落点。"""
    return Path(os.environ.get("PS_DEPS_ROOT", str(Path.home() / ".ps-deps"))).expanduser()


def _is_executable(path: Path) -> bool:
    if not path.is_file():
        return False
    if path.suffix.lower() in {".exe", ".cmd", ".bat"}:
        return True
    return os.access(path, os.X_OK)


def find_command(name: str) -> str | None:
    """找可执行：受管目录优先，再 PATH。返回命中路径，找不到 ``None``。

    受管目录（入口目录 + 注册表申报的目录）排在前，是因为单文件直跑
    （``python tools/setup/qt.py``）没有入口帮着前置 PATH，只看 PATH 会把已经装好的
    受管工具再判一次「缺」并重复下载。``shutil.which`` 只在本模块出现：外部要查
    可执行一律走这里。
    """
    for directory in get_bin_dirs():
        hit = shutil.which(name, path=str(directory))
        if hit:
            return hit
    return shutil.which(name)


def find_file(*candidates: str | Path | None) -> str | None:
    for candidate in candidates:
        if not candidate:
            continue
        path = Path(candidate).expanduser()
        if _is_executable(path):
            return str(path)
    return None


def find_tool(name: str, *candidates: str | Path | None) -> str | None:
    """先按名字查（受管优先），再试调用方给的已知落点。"""
    return find_command(name) or find_file(*candidates)


def get_python() -> str | None:
    """解释器优先级：``PS_PYTHON`` 覆盖 → 受管（注册表已把它申报进 PATH）→ 系统解释器。

    受管 venv 的落点归 python 组件，它装完把目录申报进注册表，``which`` 因此命中；
    地基不认识 venv 这个目录。
    """
    override = os.environ.get("PS_PYTHON")
    if override and Path(override).is_file():
        return override
    return find_tool("python3") or find_tool("python") or find_tool("py")


def get_jobs() -> int:
    """并发度：``PS_JOBS`` 覆盖 → 本机核数。调用方不各自读环境变量。"""
    value = os.environ.get("PS_JOBS")
    if value and value.isdigit():
        return int(value)
    value = os.environ.get("NUMBER_OF_PROCESSORS")
    if value and value.isdigit():
        return int(value)
    return os.cpu_count() or 4


def get_tmpdir() -> Path:
    return Path(os.environ.get("TMPDIR") or tempfile.gettempdir())


def apply_env() -> dict[str, str]:
    """把 PS_* 写进当前进程环境。幂等：已存在的值不覆盖。

    具体工具的落点不在这里：Qt 前缀由 ``QtTool.get_qt_dir()`` 扫描受管根得出，装完写进
    注册表并投影到 ``env.sh`` / ``env.ps1``；git 可执行文件由 ``runtime.git.exe()`` 按
    ``PS_GIT`` → ``which`` → 注册表目录去问。地基不写任何工具名、版本号、安装路径。
    """
    values = {
        "PS_PLATFORM": get_platform(),
        "PS_DEPS_ROOT": str(get_deps_root()),
        "PS_DEPS_BIN": str(get_managed_bin()),
        "PS_PYTHON": get_python() or "",
        "PS_JOBS": str(get_jobs()),
        "PS_TMPDIR": str(get_tmpdir()),
    }
    for key, value in values.items():
        if value:
            os.environ.setdefault(key, value)
    return values


_APPLIED: dict[str, str] = {}


def ensure_env() -> dict[str, str]:
    """惰性就绪：首次调用执行 apply_env()，之后复用同一份结果。"""
    global _APPLIED
    if not _APPLIED:
        _APPLIED = apply_env()
    return _APPLIED


def merge_path(dirs: Sequence[Path | str], base: str | None = None) -> str:
    """把 dirs 前置到 base（默认本进程 PATH）并去重，返回新的 PATH 字符串。

    「前置 + 去重」只有这一份实现：进程环境（``prepend_path``）、子进程环境
    （``proc.child_env``）与 configure 期交给 CMake 的 PATH 都从这里取。
    """
    want = [str(d) for d in dirs]
    old = [d for d in (os.environ.get("PATH", "") if base is None else base).split(os.pathsep) if d and d not in want]
    return os.pathsep.join(want + old)


def prepend_path(dirs: list[Path]) -> None:
    """把 dirs 前置到本进程 PATH（幂等，只影响本进程及子进程）。"""
    os.environ["PATH"] = merge_path(dirs)


def apply_utf8_streams() -> None:
    """Windows 控制台默认 cp1252/gbk，打印中文直接 UnicodeEncodeError（连 --help 都崩）。

    统一把标准流改成 UTF-8 + errors=replace：宁可个别字符显示成问号，也不能让
    环境脚本因为编码问题整条挂掉。pythonw 下流可能为 None，跳过。
    """
    for stream in (sys.stdout, sys.stderr):
        try:
            stream.reconfigure(encoding="utf-8", errors="replace")  # type: ignore[union-attr]
        except (AttributeError, ValueError):
            pass


def detect_source(name: str, root: Path) -> str:
    """可执行文件在环境根下算 managed，否则算系统自带。

    受管 bin 目录已在入口注入 PATH，which 会优先命中受管版本，
    因此只需判断命中的入口路径是否落在环境根内。用 absolute 不解析软链：
    venv 的 python3 / bin 的 cmake 软链都指向环境外的真身，但入口在根内，
    仍算受管；系统命令（/usr/bin）在根外，算系统自带。
    """
    found = find_command(name)
    if not found:
        return "none"
    try:
        return "managed" if Path(found).absolute().is_relative_to(Path(root).absolute()) else "system"
    except (OSError, ValueError):
        return "system"
