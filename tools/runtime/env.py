"""工具链与环境解析 —— psc / ci / build 共用的唯一真源。

只做「解析与取值」，import 时不改环境：需要环境就绪的调用方显式调 ``apply()``
或惰性 ``ensure()``。原先写在 ``tools/ci/check_runtime.py`` 顶格的 bootstrap()
（import 即改 PATH 与 PS_*）已删除——它让 build 域为了躲副作用只好自建一份 jobs()。
"""

from __future__ import annotations

import os
import shutil
import sys
import tempfile
from pathlib import Path


def platform() -> str:
    if os.name == "nt" or sys.platform.startswith("win"):
        return "windows"
    if sys.platform == "darwin":
        return "darwin"
    if sys.platform.startswith("linux"):
        return "linux"
    return "other"


def is_windows() -> bool:
    return platform() == "windows"


def deps_root() -> Path:
    value = os.environ.get("PS_DEPS_ROOT")
    if value:
        return Path(value).expanduser()
    if is_windows():
        return Path(os.environ.get("USERPROFILE") or Path.home()) / ".ps-deps"
    return Path(os.environ.get("HOME") or "/tmp") / ".ps-deps"


def _is_executable(path: Path) -> bool:
    if not path.is_file():
        return False
    if path.suffix.lower() in {".exe", ".cmd", ".bat"}:
        return True
    return os.access(path, os.X_OK)


def find_file(*candidates: str | Path | None) -> str | None:
    for candidate in candidates:
        if not candidate:
            continue
        path = Path(candidate).expanduser()
        if _is_executable(path):
            return str(path)
    return None


def find_tool(name: str, *candidates: str | Path | None) -> str | None:
    found = shutil.which(name)
    if found:
        return found
    return find_file(*candidates)


def python() -> str | None:
    """解释器优先级：``PS_PYTHON`` 覆盖 → 受管 venv → 系统解释器。"""
    override = os.environ.get("PS_PYTHON")
    if override and Path(override).is_file():
        return override
    root = deps_root()
    if is_windows():
        managed = find_file(
            root / "toolchain/python/venv/Scripts/python.exe",
            root / "toolchain/python/venv/bin/python",
        )
    else:
        managed = find_file(
            root / "toolchain/python/venv/bin/python",
            root / "toolchain/python/venv/Scripts/python.exe",
        )
    if managed:
        return managed
    return find_tool("python3") or find_tool("python") or find_tool("py")


def jobs() -> int:
    value = os.environ.get("NUMBER_OF_PROCESSORS")
    if value and value.isdigit():
        return int(value)
    return os.cpu_count() or 4


def tmpdir() -> Path:
    return Path(os.environ.get("TMPDIR") or tempfile.gettempdir())


def qt_dir() -> Path:
    value = os.environ.get("PS_QT_DIR")
    if value:
        return Path(value)
    return deps_root() / "toolchain/qt/6.8.3/gcc_64"


def git_dir() -> Path | None:
    """git 不在 PATH 时给出常见安装目录，供 apply() 补进 PATH。"""
    if shutil.which("git"):
        return None
    candidates = (
        Path("C:/Program Files/Git/cmd"),
        Path("C:/Program Files/Git/bin"),
        Path.home() / "scoop/apps/git/current/cmd",
    )
    for path in candidates:
        if (path / ("git.exe" if is_windows() else "git")).is_file():
            return path
    return None


def apply() -> dict[str, str]:
    """把 git 目录与 PS_* 写进当前进程环境。幂等：已存在的值不覆盖。"""
    git_path = git_dir()
    if git_path is not None:
        current = os.environ.get("PATH", "")
        if str(git_path) not in current:
            os.environ["PATH"] = str(git_path) + os.pathsep + current
    values = {
        "PS_PLATFORM": platform(),
        "PS_DEPS_ROOT": str(deps_root()),
        "PS_DEPS_BIN": str(deps_root() / "bin"),
        "PS_QT_DIR": str(qt_dir()),
        "PS_PYTHON": python() or "",
        "PS_JOBS": str(jobs()),
        "PS_TMPDIR": str(tmpdir()),
    }
    for key, value in values.items():
        if value:
            os.environ.setdefault(key, value)
    return values


_APPLIED: dict[str, str] = {}


def ensure() -> dict[str, str]:
    """惰性就绪：首次调用执行 apply()，之后复用同一份结果。"""
    global _APPLIED
    if not _APPLIED:
        _APPLIED = apply()
    return _APPLIED
