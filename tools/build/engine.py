"""构建执行器 —— configure → build → ctest 的具体执行。

从 tools/ci/check-build.py 迁入：它本就是构建执行器而非守卫，独立到 build 域后
按配置跑单构建或全量矩阵。不依赖 tools/ci/check_runtime（那带 bootstrap 副作用），
这里只用 stdlib subprocess 自带轻量执行。

语言说明：纯 Python + stdlib，无 C++ 对位概念、无三方底座，故无需豁免注释。
"""

from __future__ import annotations

import os
import shutil
import subprocess
from pathlib import Path

from .configs import BuildConfig

# 构建目录命名沿用原 check-build.py：build/<config>，独立且不和 CI 的 build/ 冲突。
BUILD_ROOT = "build"


def jobs() -> str:
    return os.environ.get("PS_JOBS") or str(os.cpu_count() or 4)


def build_dir(root: Path, config: BuildConfig) -> Path:
    return root / BUILD_ROOT / config.name


def cmake_args(root: Path, config: BuildConfig, *, tests: bool) -> list[str]:
    """生成 configure 参数；Windows 无 cl 时用 VS 生成器，否则 Ninja。"""
    args = ["cmake", "-S", str(root), "-B", str(build_dir(root, config))]
    if os.name == "nt" and not shutil.which("cl"):
        args += ["-G", "Visual Studio 17 2022", "-A", "x64"]
    else:
        args += ["-G", "Ninja"]
    args.append(f"-DCMAKE_BUILD_TYPE={config.build_type}")
    if tests:
        args.append("-DPS_BUILD_TESTS=ON")
    args.extend(config.defines)
    return args


def build_args(root: Path, config: BuildConfig) -> list[str]:
    directory = build_dir(root, config)
    args = ["cmake", "--build", str(directory)]
    if os.name == "nt" and not shutil.which("cl"):
        args += ["--config", config.build_type, "--", f"-j{jobs()}"]
    else:
        args += ["-j", jobs()]
    return args


def ctest_args(root: Path, config: BuildConfig) -> list[str]:
    args = ["ctest", "--test-dir", str(build_dir(root, config)), "-j", jobs(), "--output-on-failure"]
    if os.name == "nt" and not shutil.which("cl"):
        args += ["-C", config.build_type]
    return args


def _run(cmd: list[str], *, root: Path, env: dict[str, str]) -> int:
    merged = os.environ.copy()
    merged.update(env)
    print(f"+ {' '.join(cmd)}")
    return subprocess.run(cmd, cwd=str(root), env=merged).returncode


def run_config(root: Path, config: BuildConfig, *, tests: bool = True) -> int:
    """对单个配置跑完整 configure → build → ctest；任一步失败即返回非 0。"""
    if _run(cmake_args(root, config, tests=tests), root=root, env=config.env) != 0:
        print(f"[build] {config.name} configure 失败")
        return 1
    if _run(build_args(root, config), root=root, env=config.env) != 0:
        print(f"[build] {config.name} build 失败")
        return 1
    if tests and _run(ctest_args(root, config), root=root, env=config.env) != 0:
        print(f"[build] {config.name} ctest 红")
        return 1
    print(f"[build] {config.name} 全绿")
    return 0
