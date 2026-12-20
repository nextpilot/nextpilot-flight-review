"""构建执行器 —— configure → build → ctest 的具体执行。

按配置跑单构建或全量矩阵。工具链与环境取值走 ``tools/runtime``（平级底座），
不再自建一份 jobs()：那正是 import 带副作用的 check_runtime 逼出来的重复。

语言说明：纯 Python + stdlib，无 C++ 对位概念、无三方底座，故无需豁免注释。
"""

from __future__ import annotations

import os
import shutil
import subprocess
import sys
from pathlib import Path

# tools/ 进 sys.path：本目录脚本与 ``python -m build`` 都要能 import runtime。
_TOOLS = Path(__file__).resolve().parents[1]
if str(_TOOLS) not in sys.path:
    sys.path.insert(0, str(_TOOLS))

from runtime.env import jobs as cpu_jobs  # noqa: E402

from .configs import BuildConfig  # noqa: E402

# 构建目录命名沿用原 check-build.py：build/<config>，独立且不和 CI 的 build/ 冲突。
BUILD_ROOT = "build"


def jobs() -> str:
    """并发度：PS_JOBS 覆盖，否则 CPU 数（与 preflight / CI 同一取值口径）。"""
    return os.environ.get("PS_JOBS") or str(cpu_jobs())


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
