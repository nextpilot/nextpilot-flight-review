#!/usr/bin/env python3
"""开发环境守卫内核，由 tools/setup/ubunt.sh|windows.ps1|windows.bat 薄壳拉起。

薄壳只负责搞到 Python 解释器，其余（体检、安装、卸载、env 生成、入口挂载）
都在这个文件里，平台无关。命令行是 git 式：`setup [全局开关] <命令> [命令开关] [参数…]`，
不带命令只打 help。

环境根 PS_DEPS_ROOT（默认 ~/.ps-deps），工具链都在 <root>/toolchain/。
版本与产物只从仓库根 toolchain.json 读（见 load_manifest），下载源由各 Tool
的 download_sources 声明：升级工具链只改那一个文件，没有第二份真源。

文件内六段（按出现顺序，加新东西先找段再找位置）：

  1. 路径与清单   EnvPathLayout / Platform / RepoPathLayout / DownloadSources / DepsManifest
  2. 网络与工具   Downloader（只管网络）/ Utils（进程、日志、PATH、哈希、解包）
  3. 组件         ToolBase + ToolRegistry + 一软件一 class（一致的四件套：find_ / detect_ / install / uninstall）
                  AptTool / GitTool 是系统包层的两个组件；pip 包不单独成组件，
                  装、查、修都归 PythonTool（别的组件走它的 install_package / install_packages）
  4. 导演         Director（三张 Step 表 + 体检/门禁 + 环境根互斥锁），只排顺序、不替人判定
  5. 环境入口     ShellShims（仓库薄壳）/ Entrypoints（env 文件 / 启动文件 / WT / VSCode）
  6. CLI          子命令只有 install / uninstall / check / repair / update，内部接口 prepare 不列进 --help

分工口径：谁能改变什么，就归谁。容器只拼路径（EnvPathLayout），平台只答差异
（Platform），进程与日志只归 Utils，网络只归 Downloader，清单只答清单（DepsManifest），
仓库 Git 配置归 GitTool，写用户配置只归 Entrypoints，跑顺序只归 Director。

动词表（受控，别再造同义词；覆盖全文件，新增方法只能从这里挑头）：

  定位与判定
  find_      只定位、不执行            find_executable / find_candidates / find_instances / find_prefix
  detect_    跑一次命令取事实          detect_version / detect_source
  get_       取已算好的结论            get_tool_field / get_pinned_version / get_channel / get_prefix_dir
  is_/has_   只答是或否                is_applicable / is_reachable / is_version_match / is_worktree
  pick_      从多个候选里挑一个        pick_pip_index / pick_source
  count_     只数不改                  _count_hits
  probe_     只探一次、不留结论        _probe
  validate_  只校验格式，不改内容      _validate_wt_settings

  组装与落盘
  build_     拼字符串、不落盘          build_shell_consts / build_shell_text / build_rust_lines
  render_    拼给人看的文本、不落盘    render_detail / render_table / render_all_commands
  make_      造目录 / 造链接           make_dirs / make_executable_link
  write_     落盘                      write_env_sh / write_shells / write_conf
  mount_     改别人已有的配置          mount_profile / mount_vscode / mount_wt_fragment / mount_hooks
  backup_    先备份再改                _backup_user_config
  lock_      占住互斥资源              lock_root
  verify_    只比对不落盘              verify_shells
  apply_     把设置施加到进程/对象      _apply_utf8_streams
  remove_    删受管文件、不动安装态      _remove
  collect_   汇总多个来源成一份        collect_sources / _collect_rows

  安装态（唯一允许动受管目录的两个）
  install / uninstall                cmd_install / ToolBase.install / run_install
  ensure_    缺就补、幂等              ensure_hooks

  读写与转换
  read_ / load_ / parse_ / merge_ / split_ / extract_ / encode_ / quote_
  update_    回写清单或刷新结论        update_hashes

  进程与网络
  run_       按表执行到底 / 跑一条命令  run_steps / run_install / run / capture_ / download_
  capture_   取一次命令输出            capture_output
  prepend_   往 PATH 前面塞           prepend_path
  log_       只出日志、不改变状态      log / log_to

  命令名不套前缀（用户敲的词，逐字保留）
  cmd_*（Cli 的每个子命令）、check / prepare / repair / report / main

下划线纪律：只有 ToolBase 契约方法与跨类调用的方法不带下划线，其余一律 `_`。
名词只有两个：tool（组件）、artifact（可下载产物，版本/文件名/哈希同处一条）。
"""

from __future__ import annotations

import argparse
import contextlib
import copy
import hashlib
import json
import os
import platform
import re
import shutil
import subprocess
import sys
import tempfile
import time
import urllib.request
import zipfile
from collections.abc import Callable
from dataclasses import dataclass
from functools import lru_cache, partial
from pathlib import Path
from typing import Any, cast

# 时间预算集中一处：换网络环境、改大包只动这里，不再散在调用点。
DOWNLOAD_CONNECT_TIMEOUT = 10.0  # 建连上限：连不上就该立刻换源
DOWNLOAD_MAX_TIME = 600.0  # 单文件总时长：Qt/pbs 大包留足 10 分钟
RUSTUP_MAX_TIME = 120.0  # rustup-init 自身下载与自检，比大包小
INSTALL_MAX_TIME = 900  # aqt / rustup / pip 这类安装器整段预算
PROBE_TIMEOUT = 30  # 探测命令：取版本号这种秒级操作

# ---------- 基础 ----------


class EnvPathLayout:
    """环境根下的文件夹布局，唯一的目录拼装点。

    只提前拼好目录结构（bin / venv_bin / pbs_bin / ccache_bin_dir / …），
    组件按语义取目录，不散写 root / "toolchain" / ...。要改目录结构只动这里。
    self.exe 是平台后缀：具体文件名（python.exe / cmake / env.sh / …）由使用方
    在用到时按目录 + 文件名拼，布局类不持有任何指向文件的属性。

    命令经 Utils.prepend_path() 注入 PATH 后按名字调用，判受管走 detect_source
    （which 命中 + 入口在根内），都不需要具体文件路径。
    """

    @staticmethod
    def get_default_root() -> Path:
        """环境根：$PS_DEPS_ROOT 优先，缺省 ~/.ps-deps。所有受管工具都装这里。"""
        return Path(os.environ.get("PS_DEPS_ROOT", str(Path.home() / ".ps-deps"))).expanduser()

    def __init__(self, root: Path):
        self.root = root
        self.exe = ".exe" if PLATFORM.is_windows else ""
        scripts = "Scripts" if PLATFORM.is_windows else "bin"

        # 一级目录
        self.bin = root / "bin"
        self.toolchain = root / "toolchain"
        self.caches = root / "caches"
        self.downloads = self.caches / "downloads"
        self.ccache_cache = self.caches / "ccache"

        # Python：venv 是日常入口，pbs 是独立构建的受管解释器
        self.python = self.toolchain / "python"
        self.venv = self.python / "venv"
        self.venv_bin = self.venv / scripts
        self.pbs = self.python / "pbs"  # 解压目标，包内自带顶层 python/ 目录
        self.pbs_bin = self.pbs / "python" / ("bin" if not PLATFORM.is_windows else "")

        # Ninja
        self.ninja = self.toolchain / "ninja"
        self.ninja_bin = self.ninja / "bin"

        # actionlint（workflow 静态检查；本地 preflight 与 CI 同一个版本源）
        self.actionlint = self.toolchain / "actionlint"
        self.actionlint_bin = self.actionlint / "bin"

        # prettier（markdown/json 格式化；npm 包，装在 node_modules 下）
        self.prettier = self.toolchain / "prettier"
        self.prettier_modules = self.prettier / "node_modules"

        # ccache：受管 bin + 缓存目录 + 策略目录（CCACHE_DIR 可覆盖）
        self.ccache = self.toolchain / "ccache"
        self.ccache_bin_dir = self.ccache / "bin"
        self.ccache_libexec = self.ccache / "libexec"
        self.ccache_lib = self.ccache / "lib"
        self.ccache_conf_dir = Path(os.environ.get("CCACHE_DIR") or self.ccache_cache)

        # Rust：RUSTUP_HOME/CARGO_HOME 钉在环境根内
        self.rust = self.toolchain / "rust"
        self.cargo_home = self.rust / "cargo"
        self.cargo_bin = self.cargo_home / "bin"
        self.rustup_home = self.rust / "rustup"

        # Qt：受管安装根（版本/ABI 子目录由 QtTool 扫描，不写死）
        self.qt = self.toolchain / "qt"

    def get_bin_dirs(self) -> list[Path]:
        """要前置到 PATH 的受管目录（按优先级）。

        内核被薄壳拉起时 PATH 里没有这些目录，导致探测/安装只能拼绝对路径；前置后
        后续 pip/cmake/aqt/cargo/ccache 直接用命令名，也保证「探测到的」和「用户
        source env 后用到的」是同一套工具。目录即使尚不存在也先算进来——PATH 里的
        空目录无害，等安装写出二进制后 which 即刻命中。
        """
        return [self.bin, self.venv_bin, self.pbs_bin, self.ccache_bin_dir, self.cargo_bin]

    def get_download_dir(self, name: str) -> Path:
        """下载暂存文件。"""
        return self.downloads / name

    def make_dirs(self) -> None:
        """install 前的一次性目录准备。"""
        for d in (self.bin, self.ccache_cache, self.downloads):
            d.mkdir(parents=True, exist_ok=True)


# ---------- 平台策略 ----------
# “装在哪、叫什么名字、用什么路径、装哪个 ABI、怎么建受管入口”这类随操作系统变化的事，
# 全部落在下面三个类里；其它地方只问 PLATFORM，不自己写 `if os.name == "nt"`。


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


PLATFORM: Platform = WindowsPlatform() if os.name == "nt" else LinuxPlatform()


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


@dataclass(frozen=True)
class DownloadSources:
    """一组下载源声明（kind -> official/mirrors/prefixes）。

    版本、文件名、哈希都不在这里：它们只有 toolchain.json 一处，消费方用
    tool_artifact() 取当前平台那条。类体只声明「从哪下」。
    """

    urls: dict


# ---------- 版本清单：仓库根 toolchain.json 是唯一声明处 ----------
# 代码里不放版本号：缺文件、缺组件、缺字段一律直接报错，避免出现「第二份默认值」。


# 清单结构（唯一来源是仓库根 toolchain.json）：
#   toolchains — 每个工具「要几版 / 下哪份产物」：require + artifacts（一条记录=一个产物）。
#   sources    — 每个工具「从哪下」：各 Tool.download_sources.urls 汇总，文件里写了就覆盖。
#   packages   — 第三方源码包（zlib/zstd 等）不在这里：由 cmake/Dependencies.cmake
#                的 PS_VER_*/PS_MIRRORS_* 常量自管（CMake 自己的依赖，与工具链无关）。
# 版本/哈希来自仓库根 toolchain.json；下载源（urls）仍写在各 Tool 子类里。


class DepsManifest:
    """工具链版本清单：仓库根 toolchain.json 为源，代码不含版本号。

    版本表达式语义与旧 bash 的 ver_split/ver_satisfy 一致：
        ">=3.24"  → (">=", "3.24")   按段比较
        "=6.8.3"  → ("=",  "6.8.3")  精确相等
        "3.24"    → (">=", "3.24")   无运算符默认 >=
    """

    source = "toolchain.json（仓库根）"

    # 汇总后的 key 顺序即对外可见顺序（体检表 / 文档按它排，勿随意调整）。
    order = ("gcc", "cmake", "ninja", "ccache", "python", "msvc", "rust", "qt")
    source_order = ("pypi", "python", "github", "qt", "rust", "apt")

    def __init__(self):
        self.data = DepsManifest.build_default_manifest()
        self.tc = self.data["toolchains"]

    @staticmethod
    def split_expr(expr: str) -> tuple[str, str]:
        """拆版本表达式为 (比较符, 版本)：">=6.8" → (">=", "6.8")；无符号默认 ">="。"""
        expr = expr.strip()
        m = re.match(r"^(>=|==|=)\s*(.+)$", expr)
        if m:
            op = "=" if m.group(1) == "==" else m.group(1)  # == 与 = 同为精确匹配，不降级为 >=
            return op, m.group(2)
        return ">=", expr

    @staticmethod
    def parse_version(v: str) -> tuple[int, ...]:
        """抽取串中所有数字段作版本元组（"1.2.3rc1" → (1,2,3,1)），供逐位比较。"""
        return tuple(int(x) for x in re.findall(r"\d+", v))

    @classmethod
    def is_version_match(cls, actual: str | None, expr: str) -> bool:
        """实测版本是否满足要求："=" 走精确匹配，其余按数字段逐位比较（缺位补 0）。"""
        if not actual:
            return False
        op, num = cls.split_expr(expr)
        if op == "=":
            return actual == num
        a, b = cls.parse_version(actual), cls.parse_version(num)
        n = max(len(a), len(b))
        a += (0,) * (n - len(a))
        b += (0,) * (n - len(b))
        return a >= b

    def get_tool_field(self, name: str, key: str, default=None):
        """读某组件的一条字段（如 archives / requirements / configuration），缺就返回 default。

        `version` 不是清单字段：它由 require / rust 的 channel_from 现算，要版本用
        get_tool_version / get_pinned_version，别从这里翻。
        """
        entry = self.tc.get(name)
        if not isinstance(entry, dict) or key not in entry:
            return default
        return entry[key]

    def get_pinned_version(self, name: str) -> str:
        """该组件钉住的版本号（门禁表达式里 `>=` 之后那一段）。"""
        return DepsManifest.split_expr(DepsManifest.get_tool_version(name))[1]

    def get_sources(self, kind: str) -> dict:
        """读取顶层 sources.<kind>（由各 Tool.download_sources 汇总，清单里写了就覆盖）。"""
        return self.data.get("sources", {}).get(kind, {}) or {}

    @staticmethod
    @lru_cache(maxsize=1)
    def load_manifest() -> dict:
        """读仓库根 toolchain.json 全文：toolchains 是唯一版本来源，sources 可覆盖默认下载源。"""
        path = REPO.toolchain_json
        if not path.is_file():
            raise RuntimeError(f"缺版本清单 {path}：工具链版本只从它读，代码内没有默认值")
        try:
            data = json.loads(path.read_text(encoding="utf-8"))
        except json.JSONDecodeError as e:
            raise RuntimeError(f"{path} 解析失败：{e}") from e
        tc = data.get("toolchains")
        if not isinstance(tc, dict) or not tc:
            raise RuntimeError(f"{path} 缺 toolchains 段")
        return data

    @staticmethod
    def get_toolchains() -> dict[str, dict]:
        """只取 toolchains 段（多数调用方只关心组件定义）。

        lru_cache 保证同一进程只读一次盘；若在模块顶层加载，缺清单时连 `--help`
        都会抛 traceback（argparse 还没跑到），这个文件也无法被测试 import。
        """
        return DepsManifest.load_manifest()["toolchains"]

    @staticmethod
    def get_tool_entry(name: str) -> dict:
        e = DepsManifest.get_toolchains().get(name)
        if not isinstance(e, dict):
            raise RuntimeError(f"toolchain.json 缺组件 {name}")
        if "require" not in e and "channel_from" not in e:
            raise RuntimeError(f"toolchain.json 的 {name} 缺 require 或 channel_from")
        return e

    @staticmethod
    def get_tool_version(name: str) -> str:
        """门禁表达式（裸值默认按 >=）；rust 由 rust-toolchain.toml 的 channel 生成精确匹配。"""
        e = DepsManifest.get_tool_entry(name)
        if "channel_from" in e:
            return "=" + RustTool.read_channel(REPO.root / str(e["channel_from"]))
        req = str(e.get("require", ""))
        if not req:
            raise RuntimeError(f"toolchain.json 的 {name} 缺 require")
        return req

    @staticmethod
    def get_entry_artifacts(name: str, e: dict) -> list[dict]:
        """该工具的可下载产物表；受管下载的工具必须有，系统组件可以没有。"""
        arts = e.get("artifacts")
        if not isinstance(arts, list) or not arts:
            raise RuntimeError(f"toolchain.json 的 {name} 缺 artifacts（受管下载必须有具体产物）")
        for a in arts:
            for key in ("os", "arch", "version", "sha256"):
                if not a.get(key):
                    raise RuntimeError(f"toolchain.json 的 {name}.artifacts 缺 {key}：{a}")
        return arts

    @staticmethod
    def get_entry_artifact(name: str, e: dict, os_name: str, arch: str) -> dict:
        """按 os/arch 取一条产物记录（版本、文件名、哈希同处一条）。"""
        for a in DepsManifest.get_entry_artifacts(name, e):
            if a.get("os") == os_name and a.get("arch") == arch:
                return a
        raise RuntimeError(f"toolchain.json 的 {name} 缺 {os_name}/{arch} 产物")

    @staticmethod
    def get_tool_artifact(name: str, os_name: str | None = None, arch: str | None = None) -> dict:
        """当前平台（或指定 os/arch）的产物记录。"""
        os_key = os_name or PLATFORM.name
        try:
            return DepsManifest.get_entry_artifact(
                name, DepsManifest.get_tool_entry(name), os_key, arch or Platform.get_machine_arch()
            )
        except RuntimeError as e:
            if os_key not in ("linux", "windows"):
                raise RuntimeError(
                    f"{os_key} 不在自动化支持范围（清单只有 linux/windows 产物）：请自备 {name}，"
                    f"体检仍可用 `setup.py check`（系统安装的会被识别）"
                ) from e
            raise

    @staticmethod
    def build_asset_rel(name: str, a: dict) -> str:
        """产物「在下载基址之后」那一段：下载与回算哈希共用这一个出口。

        github 类工具返回完整 URL（与 `prefix + "/" + rel` 的拼接语义一致，
        prefix 为空时直接就是最终地址）；pbs 返回 `<构建标识>/<文件>`；
        rustup 返回 `archive/<版本>/<triple>/<rustup-init>`。
        """
        ver = str(a["version"])
        if name == "python":
            # pbs 的 URL 是 <构建标识>/<文件>，构建标识即版本号 "+" 之后那段
            return f"{ver.split('+', 1)[-1]}/{a['file']}"
        if name == "ninja":
            return f"https://github.com/ninja-build/ninja/releases/download/v{ver}/ninja-win.zip"
        if name == "ccache":
            return f"https://github.com/ccache/ccache/releases/download/v{ver}/ccache-{ver}-windows-x86_64.zip"
        if name == "actionlint":
            os_tag = "linux" if a["os"] == "linux" else "windows"
            ext = "tar.gz" if a["os"] == "linux" else "zip"
            return f"https://github.com/rhysd/actionlint/releases/download/v{ver}/actionlint_{ver}_{os_tag}_amd64.{ext}"
        if name == "rust":
            triple = f"{a['arch']}-pc-windows-msvc" if a["os"] == "windows" else f"{a['arch']}-unknown-linux-gnu"
            fname = "rustup-init.exe" if a["os"] == "windows" else "rustup-init"
            return f"archive/{ver}/{triple}/{fname}"
        raise RuntimeError(f"{name} 没有下载配方：asset_rel 只覆盖 python/ninja/ccache/rust/actionlint")

    @staticmethod
    def build_default_manifest() -> dict:
        """清单只有一份：toolchains 就是 toolchain.json 原样，sources 由各组件下载源汇总。

        不再把 artifacts 摊成 pbs/windows_version/sha256 第二套形状（那正是同一事实存
        多份的根源）；要产物调 get_tool_artifact()，要版本调 get_tool_version() / get_pinned_version()。
        文件里写了 sources 就覆盖同名 kind，便于临时换镜像。
        """
        data = copy.deepcopy(DepsManifest.load_manifest())  # 缓存返回的是同一份；下游可能改，先断开引用
        tc = data["toolchains"]
        chains = {name: tc[name] for name in DepsManifest.order if name in tc}
        chains.update({k: v for k, v in tc.items() if k not in chains})
        sources = ToolRegistry.collect_sources()
        for kind, cfg in (data.get("sources") or {}).items():  # 文件里的覆盖优先
            sources[kind] = Utils.merge_dicts(sources.get(kind, {}), cfg)
        ordered = {name: sources[name] for name in DepsManifest.source_order if name in sources}
        ordered.update({k: v for k, v in sources.items() if k not in ordered})
        return {"toolchains": chains, "sources": ordered}

    @staticmethod
    def get_exact_versions() -> dict[str, str]:
        """可交给 CI 使用的确切版本：只导出「钉死」的组件。

        规则与清单语义一致：裸值（3.31.6）与 "=" 是钉死、要导出；">=" 是下限、不导出
        （CI 拿不到确切值，安装侧才用）；rust 走 rust-toolchain.toml 的 channel。
        这样新钉一个组件不用改这里，硬编码名单那套已经出过一次漏导。
        """
        out: dict[str, str] = {}
        for name, e in DepsManifest.get_toolchains().items():
            if "channel_from" in e:
                out[name] = RustTool.read_channel(REPO.root / str(e["channel_from"]))
                continue
            req = str(e.get("require", ""))
            if not req:
                continue
            op, num = DepsManifest.split_expr(req)
            if op == "=" or not req.lstrip().startswith((">=", "==")):
                out[name] = num
        return out

    @staticmethod
    def get_app_version() -> str:
        """发布版本读 versions.env（它只剩 PS_APP_VERSION），缺文件就标 unknown。"""
        env = REPO.root / "versions.env"
        try:
            text = env.read_text(encoding="utf-8")
        except OSError:
            return "0.0.0-unknown"
        hit = re.search(r"^PS_APP_VERSION=(\S+)", text, re.M)
        return hit.group(1) if hit else "0.0.0-unknown"

    @staticmethod
    def update_hashes(targets: list[str], write: bool = False) -> int:
        """重新下载受管产物，算出 sha256 与清单比对。

        默认只报告差异、不落盘：镜像被换或中间人换包时，无条件回写等于把远端内容
        当新真源盖章。确认差异来自你主动改的版本后，再加 --write 回写。
        """
        m = DepsManifest()
        path = REPO.toolchain_json
        data = json.loads(path.read_text(encoding="utf-8"))
        tc = data["toolchains"]
        picked = targets or ["python", "ninja", "ccache", "rust"]
        tmp = Path(tempfile.mkdtemp(prefix="ps-hash-"))
        pending: list[str] = []
        gh = [*m.get_sources("github").get("prefixes", []), ""]
        py = [*m.get_sources("python").get("mirrors", []), m.get_sources("python").get("official", "")]
        rust_roots = [
            m.get_sources("rust").get("official", {}).get("update_root", "https://static.rust-lang.org/rustup")
        ]
        rust_roots += [x.get("update_root") for x in m.get_sources("rust").get("mirrors", []) if x.get("update_root")]

        try:
            for name in picked:
                e = tc.get(name) or {}
                bases = py if name == "python" else (rust_roots if name == "rust" else gh)
                for a in e.get("artifacts") or []:
                    rel = DepsManifest.build_asset_rel(name, a)
                    f = tmp / f"{name}-{a['os']}-{a['arch']}-{rel.rsplit('/', 1)[-1]}"
                    Downloader.download_from_sources(bases, rel, f, attempts=1)
                    digest = Utils.get_sha256(f)
                    if digest != a.get("sha256"):
                        pending.append(f"{name}.{a['os']}-{a['arch']}：{str(a.get('sha256'))[:12]} -> {digest[:12]}")
                        a["sha256"] = digest
                    f.unlink(missing_ok=True)
        finally:
            shutil.rmtree(tmp, ignore_errors=True)

        if not pending:
            Utils.log("哈希无变化")
            return 0
        for item in pending:
            Utils.log(f"待更新 {item}")
        if not write:
            Utils.log("以上差异未落盘：确认包来源无误（自己升级了版本）后，加 --write 回写 toolchain.json")
            return 0
        path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        Utils.log(f"已回写 {path}（{len(pending)} 条）")
        return 0


# ---------- 网络 ----------


class Downloader:
    """拿产物：试可达性、按源下载（含 sha256 校验与低速中止）。"""

    # 只管“从哪条网络把字节搬回来”；字节怎么落盘、怎么解开是 Utils 的事。

    @staticmethod
    def is_reachable(url: str, timeout: float = 6.0) -> bool:
        """只探可达性，不下载正文。"""
        try:
            req = urllib.request.Request(url, method="HEAD")
            with urllib.request.urlopen(req, timeout=timeout) as r:
                return 200 <= r.status < 300
        except Exception:
            try:  # 个别源对 HEAD 返回异常，退化为小范围 GET
                req = urllib.request.Request(url, headers={"Range": "bytes=0-0"})
                with urllib.request.urlopen(req, timeout=timeout) as r:
                    return 200 <= r.status < 400
            except Exception:
                return False

    @staticmethod
    def download(
        url: str,
        dest: Path,
        want_sha256: str = "",
        connect_timeout: float = 10.0,
        max_time: float = 600.0,
        speed_limit: float = 10240.0,
        speed_time: float = 30.0,
    ) -> Path:
        """下载 + sha256 校验 + 低速中止。

        speed_limit/speed_time：speed_time 秒内平均吞吐 < speed_limit B/s 视为镜像
        假死（连上但不出数据），立即中止换下一源——语义对齐 bash 的
        curl --speed-limit 10240 --speed-time 30；另有 max_time 硬上限。
        """
        dest.parent.mkdir(parents=True, exist_ok=True)
        # 临时名必须唯一：两个进程同时下同一个文件（多终端 / CI 矩阵）时，
        # 固定的 .part 会互相覆盖，落到 dest 的可能是另一个人写了一半的内容。
        fd, tmp_name = tempfile.mkstemp(prefix=f".{dest.name}.", suffix=".part", dir=str(dest.parent))
        os.close(fd)
        tmp = Path(tmp_name)
        start = time.monotonic()
        last = start
        got = 0
        try:
            with urllib.request.urlopen(url, timeout=connect_timeout) as r, open(tmp, "wb") as f:
                while True:
                    chunk = r.read(65536)
                    if not chunk:
                        break
                    f.write(chunk)
                    got += len(chunk)
                    now = time.monotonic()
                    if now - start > max_time:
                        raise TimeoutError(f"下载超时（>{max_time:.0f}s）：{url}")
                    if now - last >= speed_time:
                        n_windows = int((now - start) / speed_time)
                        if got < speed_limit * speed_time * max(n_windows, 1):
                            raise TimeoutError(f"镜像假死（{speed_time:.0f}s 平均 <{speed_limit:.0f}B/s）：{url}")
                        last = now
        except BaseException:
            tmp.unlink(missing_ok=True)
            raise
        if want_sha256:
            got_sha = Utils.get_sha256(tmp)
            if got_sha != want_sha256:
                tmp.unlink(missing_ok=True)
                raise ValueError(f"sha256 不符：want={want_sha256} got={got_sha}")
        tmp.replace(dest)
        return dest

    @staticmethod
    def download_from_sources(
        sources: list[str],
        rel: str,
        dest: Path,
        want_sha256: str = "",
        label: str = "",
        attempts: int = 2,
    ) -> str:
        """逐个源取产物，返回成功的那个源；全失败才抛错。空串表示直连无前缀。

        同一源先试两次（瞬时 5xx / 连接被重置很常见）：哈希不符不重试——那是包本身
        不对，重下同一地址只会浪费时间。attempts=1 给"只要算哈希"的巡检用：不重试、
        不打成功日志，失败信息也压成一行。
        """
        for base in sources:
            url = (base.rstrip("/") + "/" + rel) if base else rel
            for attempt in range(1, attempts + 1):
                try:
                    Downloader.download(url, dest, want_sha256=want_sha256)
                    if label:
                        Utils.log(f"{label} 下载成功：{base or '直连'}")
                    return base
                except ValueError as e:  # 含 sha256 不符：换源，不在同一地址重试
                    Utils.log(f"{label} 源失败：{e}" if label else f"  源失败（{base or '直连'}）：{e}")
                    break
                except (OSError, TimeoutError) as e:
                    if label:
                        Utils.log(f"{label} 第 {attempt} 次失败：{e}")
                    else:
                        Utils.log(f"  源失败（{base or '直连'}）：{e}")
                    if attempt < attempts:
                        time.sleep(1)
        raise RuntimeError(f"{(label + ' ') if label else ''}下载失败（所有源均不可用）：{rel}")


# ---------- 通用工具 ----------


class Utils:
    """通用工具：跑命令、取输出、写日志、拼 PATH、算哈希、解包。

    只回答“怎么跑起来、结果是什么、文件怎么安全落盘”，不判断该不该跑，
    也不决定装什么。
    """

    # 日志流：prepare 要往 stdout 打 JSON，日志临时改走 stderr，免得两边混在一起。
    _out = sys.stdout

    @staticmethod
    def extract_zip(zip_path: Path, dst: Path) -> None:
        """zip 解压，带 zip-slip 防护：逐条解析目标路径，落在 dst 之外就跳过。

        extractall() 在 3.12 之前不做路径检查；包里出现 ..\\ 或绝对路径时能写到 dst 之外。
        """
        dst.mkdir(parents=True, exist_ok=True)
        root = dst.resolve()
        with zipfile.ZipFile(zip_path) as f:
            for info in f.infolist():
                target = (dst / info.filename).resolve()
                if target != root and root not in target.parents:
                    Utils.log(f"跳过安装包里的可疑成员：{info.filename}")
                    continue
                if info.is_dir():
                    target.mkdir(parents=True, exist_ok=True)
                    continue
                target.parent.mkdir(parents=True, exist_ok=True)
                with f.open(info) as src, open(target, "wb") as out:
                    shutil.copyfileobj(src, out)

    @staticmethod
    def extract_tarball(tarball: Path, dst: Path, strip: bool = True) -> None:
        """tar.gz 解压，带路径穿越防护。strip=True 时剥掉一层顶层目录（uv/pbs 惯例）。"""
        import tarfile

        dst.mkdir(parents=True, exist_ok=True)
        with tarfile.open(tarball, "r:gz") as t:
            for member in t.getmembers():
                if strip:
                    parts = member.name.split("/", 1)
                    if len(parts) < 2 or not parts[1]:
                        continue  # 顶层目录本身跳过
                    member.name = parts[1]
                if member.name.startswith("/") or ".." in Path(member.name).parts:
                    raise ValueError(f"安装包含可疑路径：{member.name}")
                # 链接成员的纵深防御：链接本身路径正常，但指向目标可能在 dst 之外。
                # 不能一律跳过——pbs 的 python/python3 入口正是软链，跳过后解释器不可执行。
                # 改为「校验解析目标不逃出 dst」后原样落盘；逃出的一律拒绝。
                if member.issym() or member.islnk():
                    if member.issym():
                        # 相对软链相对「链接所在目录」解析；绝对软链一律拒绝。
                        target = Path(member.linkname)
                        if target.is_absolute():
                            raise ValueError(f"安装包含绝对软链：{member.name} -> {member.linkname}")
                        resolved = (dst / member.name).parent / target
                    else:
                        # 硬链目标相对归档根（即 dst）解析。
                        resolved = dst / member.linkname
                    root = dst.resolve()
                    try:
                        inside = os.path.commonpath([str(resolved.resolve()), str(root)]) == str(root)
                    except ValueError:
                        inside = False
                    if not inside:
                        raise ValueError(f"安装包链接逃出目标目录：{member.name} -> {member.linkname}")
                    Utils.log(f"保留安全的链接成员：{member.name} -> {member.linkname}")
                # set_attrs 是 3.12 才加的参数；清单声明 >=3.10，低版本不能传。
                # 两个分支都自己补 chmod：set_attrs=False 不落任何模式位，pbs 的 python
                # 会变成 644 不可执行（Linux 上直接判"解压后不可执行"）。
                if sys.version_info >= (3, 12):
                    t.extract(member, dst, set_attrs=False, filter="data")
                else:
                    t.extract(member, dst)
                out = dst / member.name
                if out.exists() and not out.is_symlink() and (member.isfile() or member.isdir()):
                    # 模式取归档里的权限位（0o777 掩掉 setuid/setgid/sticky），
                    # 既保住可执行位，也不让安装包往系统里塞特殊位。
                    out.chmod(member.mode & 0o777)

    @staticmethod
    def get_sha256(path: Path) -> str:
        h = hashlib.sha256()
        with path.open("rb") as f:
            for chunk in iter(lambda: f.read(1 << 20), b""):
                h.update(chunk)
        return h.hexdigest()

    @staticmethod
    def merge_dicts(base: dict, override: dict) -> dict:
        """深度合并：override 优先，dict 递归合并，其余标量直接覆盖。"""
        out = dict(base)
        for k, v in override.items():
            if isinstance(v, dict) and isinstance(out.get(k), dict):
                out[k] = Utils.merge_dicts(out[k], v)
            else:
                out[k] = v
        return out

    @staticmethod
    def extract_diff(base: dict, cur: dict) -> dict:
        """提取 cur 相对 base 的真实差异子集（数组/标量整体比较）。"""
        out: dict = {}
        for k, v in cur.items():
            if isinstance(v, dict) and isinstance(base.get(k), dict):
                res = Utils.extract_diff(base[k], v)
                if res:
                    out[k] = res
            elif k not in base or base[k] != v:
                out[k] = v
        return out

    @staticmethod
    def detect_source(name: str, root: Path) -> str:
        """可执行文件在环境根下算 managed，否则算系统自带。

        受管 bin 目录已在入口注入 PATH，which 会优先命中受管版本，
        因此只需判断命中的入口路径是否落在环境根内。用 absolute 不解析软链：
        venv 的 python3 / bin 的 cmake 软链都指向环境外的真身，但入口在根内，
        仍算受管；系统命令（/usr/bin）在根外，算系统自带。
        """
        found = shutil.which(name)
        if not found:
            return "none"
        try:
            return "managed" if Path(found).absolute().is_relative_to(Path(root).absolute()) else "system"
        except (OSError, ValueError):
            return "system"

    @staticmethod
    def parse_version_output(cmd: list[str], pattern: str, group: int = 1) -> str | None:
        """跑 cmd 后用正则从输出里抠版本号，匹配不到返回 None。"""
        out = Utils.capture_output(cmd)
        if not out:
            return None
        m = re.search(pattern, out, re.M)
        return m.group(group) if m else None

    @staticmethod
    def _apply_utf8_streams() -> None:
        """Windows 控制台默认 cp1252/gbk，打印中文直接 UnicodeEncodeError（连 --help 都崩）。

        统一把标准流改成 UTF-8 + errors=replace：宁可个别字符显示成问号，也不能让
        环境脚本因为编码问题整条挂掉。pythonw 下流可能为 None，跳过。
        """
        for stream in (sys.stdout, sys.stderr):
            try:
                stream.reconfigure(encoding="utf-8", errors="replace")  # type: ignore[union-attr]
            except (AttributeError, ValueError):
                pass

    @staticmethod
    def capture_output(cmd: list[str]) -> str | None:
        """跑命令取 stdout；报错或超时返回 None（探测用，不抛异常打断体检）。"""
        try:
            r = subprocess.run(
                cmd, capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=PROBE_TIMEOUT
            )
            return r.stdout.strip() or None
        except (OSError, subprocess.TimeoutExpired):
            return None

    @staticmethod
    def log(msg: str) -> None:
        print(f"[ps-setup] {msg}", file=Utils._out)

    @staticmethod
    @contextlib.contextmanager
    def log_to(stream):
        """临时把日志流换成 stream，退出时复原。

        prepare 要往 stdout 写 JSON，日志必须让到 stderr；用上下文管理器而不是在 main 里
        直接给全局赋值，退出后其它命令（check / repair）的日志仍回 stdout。
        """
        old = Utils._out
        Utils._out = stream
        try:
            yield
        finally:
            Utils._out = old

    @staticmethod
    def run(cmd: list[object], **kw) -> subprocess.CompletedProcess:
        # Windows 中文控制台的子进程（reg.exe、本地化 git 等）按 ANSI 码页（GBK）输出，
        # 而 UTF-8 模式下 text=True 默认 utf-8 解码，非 ASCII 字节直接 UnicodeDecodeError。
        # 统一 utf-8 + replace：解码永不崩，非 ASCII 尾巴变替换符（探测/拼路径只吃 ASCII）。
        if kw.get("text"):
            kw.setdefault("encoding", "utf-8")
            kw.setdefault("errors", "replace")
        return subprocess.run([str(c) for c in cmd], **kw)

    @staticmethod
    def prepend_path(dirs: list[Path]) -> None:
        """把 dirs 前置到本进程 PATH（幂等，只影响本进程及子进程）。"""
        want = [str(d) for d in dirs]
        old = [d for d in os.environ.get("PATH", "").split(os.pathsep) if d and d not in want]
        os.environ["PATH"] = os.pathsep.join(want + old)


Utils._apply_utf8_streams()


# ---------- ToolBase 基类与组件注册表（一软件一 class）----------


class ToolBase:
    """组件基类，子类只覆写需要的那几个：
    find_executable / detect_version / install / uninstall，
    体检结论统一由 get_health_record() 组装，不各写一套判定。
    uninstall 红线：只删 $PS_DEPS_ROOT/toolchain 与 <root>/bin 下自己的链接，
    绝不碰 env.sh / profile 挂载 / 系统组件。"""

    name = ""  # 注册表键 + 探测命令名（python 按平台覆盖 detect_name）
    download_sources = DownloadSources(urls={})  # 每个子类声明自己的下载源
    detect_name = ""  # 探测/判源用的命令名，默认取 name；python 按平台区分（Windows 只有 python.exe）
    check_order: float = -1  # 体检显示顺序（<0 表示不体检，如 system）；float 允许插队（1.5）

    def __init__(self, m: DepsManifest, root: Path):
        self.m = m
        self.root = root
        self.p = EnvPathLayout(root)

    def find_candidates(self) -> list[Path]:
        """PATH 之外、本机已装好的常见落点（Windows 为主：VS 自带工具多半不在 PATH）。
        默认不扫；各工具按自己的生态覆盖。"""
        return []

    def find_executable(self) -> tuple[str | None, str]:
        """先 PATH（受管入口已在最前），再扫已知安装根；返回 (路径, 来源)。

        Windows 上 VS 自带的 cmake/ninja、scoop/choco 的 ccache 常常没进 PATH，
        用户机器上明明有、门禁却判"缺"并下载一份，纯属浪费——所以扫一遍再判。
        """
        name = self.detect_name or self.name
        found = shutil.which(name)
        if found:
            return found, Utils.detect_source(name, self.root)
        for cand in self.find_candidates():
            if cand.is_file():
                return str(cand), "scan"
        return None, "none"

    def detect_version(self, root: Path | None = None) -> str | None:
        """探测版本；root 可覆盖探测根（cmake 探系统版本时传 Path("/")）。"""
        raise NotImplementedError

    def is_applicable(self) -> bool:
        """该组件在当前平台是否有意义：不适用则不体检、也不参与整体 ok 判定。"""
        return True

    def get_health_record(self) -> dict:
        """一条体检记录，字段即 --json 输出。"""
        expr = self.m.get_tool_version(self.name)
        v = self.detect_version()
        ok = DepsManifest.is_version_match(v, expr)
        _, src = self.find_executable() if v else (None, "none")
        return {"tool": self.name, "require": expr, "actual": v or "缺", "source": src, "ok": ok}

    def get_resolved_path(self) -> str | None:
        """该组件在磁盘上的落点：命令类工具给 which/扫描命中的入口，前缀类工具（qt）覆盖本方法。"""
        return self.find_executable()[0]

    def resolve(self, override: str = "") -> dict:
        """一条解析记录 = 体检记录 + 落盘路径。check 子命令 / CMake 门禁共用同一份发现。

        override 是外部显式指定（目前只有 rust 的 RUSTUP_TOOLCHAIN 会用），其余组件忽略；
        谁需要响应覆盖，谁自己覆写本方法，导演不替它改判定。
        """
        rec = self.get_health_record()
        rec["path"] = self.get_resolved_path() or ""
        return rec

    def get_env_entries(self, row: dict) -> dict[str, str]:
        """该组件要往 configure 期环境里加的变量；默认不加，谁有谁覆盖。"""
        return {}

    def install_hint(self) -> str:
        """缺了怎么补：默认就是本内核的 install 子命令，特殊工具覆盖。"""
        return f"python tools/setup/setup.py install {self.name}"

    def install(self) -> None:
        """子类实现安装；系统组件（gcc）不支持自动装。"""
        raise NotImplementedError(f"{self.name} 无自动安装")

    # 卸载目标对应的 EnvPathLayout 属性名（单路径）；复合目标在 uninstall() 里传入
    uninstall_attr = ""

    def uninstall(self) -> None:
        """删 uninstall_attr 指向的目标；多路径工具覆盖此方法并调 _remove(list)。"""
        self._remove([getattr(self.p, self.uninstall_attr)] if self.uninstall_attr else [])

    def _remove(self, paths: list[Path]) -> None:
        """校验所有路径都在环境根内再删，防软链逃逸误删系统文件。"""
        root = Path(os.path.abspath(self.root))
        for p in paths:
            # 用 abspath（不解析软链）：bin/ 下指向系统工具的软链删除本身安全；
            # 若 toolchain 子目录被换成逃逸软链，rmtree 会拒绝符号链接，同样安全。
            if not Path(os.path.abspath(p)).is_relative_to(root):
                raise RuntimeError(f"卸载拒绝：{p} 不在环境根 {root} 下（红线）")
        for p in paths:
            if p.is_symlink() or p.is_file():
                p.unlink(missing_ok=True)
                Utils.log(f"已删除 {p}")
            elif p.is_dir():
                shutil.rmtree(p, ignore_errors=True)
                Utils.log(f"已删除 {p}/")


class ToolRegistry:
    """全体组件的注册表：装配实例、汇总下载源。单个组件只管自己的事，不在这里。"""

    @staticmethod
    def get_tools(m: DepsManifest, root: Path) -> dict[str, ToolBase]:
        """全部直接子类即注册表：新增组件只写一个 class，不必再维护名单。"""
        return {t.name: t(m, root) for t in ToolBase.__subclasses__()}

    @staticmethod
    def collect_sources() -> dict:
        """各组件声明的下载源汇总：同 kind 深度合并，后声明者覆盖前面的同名字段。"""
        sources: dict = {}
        for tool in ToolBase.__subclasses__():
            for kind, cfg in tool.download_sources.urls.items():
                fresh = json.loads(json.dumps(cfg))
                sources[kind] = Utils.merge_dicts(sources[kind], fresh) if kind in sources else fresh
        return sources


class GccTool(ToolBase):
    name = "gcc"
    download_sources = DownloadSources(urls={})  # 系统组件，apt 源见 AptTool
    check_order = 0

    def is_applicable(self) -> bool:
        """Windows 没有 gcc：这条永远红会把整体体检判死（MSVC 由 CMake 的
        project() 编译探测兜底），因此该平台不显示、不参与 ok 判定。"""
        return not PLATFORM.is_windows

    def detect_version(self, root: Path | None = None) -> str | None:
        which, _ = self.find_executable()
        return Utils.capture_output([which, "-dumpversion"]) if which else None

    def install(self) -> None:
        raise RuntimeError("gcc 属系统组件（不进受管目录）：sudo apt-get install -y build-essential")

    def uninstall(self) -> None:
        raise RuntimeError("gcc 属系统组件，uninstall 不碰系统（红线）")

    def install_hint(self) -> str:
        return "sudo apt-get install -y build-essential   # gcc 归系统包，内核不代装"


class CmakeTool(ToolBase):
    name = "cmake"
    download_sources = DownloadSources(
        urls={
            "pypi": {
                "official": "https://pypi.org/simple",
                "mirrors": [
                    "https://mirrors.aliyun.com/pypi/simple/",
                    "https://pypi.tuna.tsinghua.edu.cn/simple",
                ],
            }
        },
    )
    check_order = 1

    def detect_version(self, root: Path | None = None) -> str | None:
        """受管 bin/venv 已在 PATH 最前，which 命中即受管版本；否则扫本机落点（VS 自带 CMake）。"""
        which, _ = self.find_executable()
        return Utils.parse_version_output([which, "--version"], r"cmake version (\S+)") if which else None

    def find_candidates(self) -> list[Path]:
        """装了但没进 PATH 的 CMake：独立安装（Program Files/LOCALAPPDATA），
        以及 VS 自带的 CMake 组件（在 Common7 下，永远不在 PATH 上）。"""
        if not PLATFORM.is_windows:
            return []
        out = [r / "CMake" / "bin" / "cmake.exe" for r in PLATFORM.get_program_roots()]
        for vs in MsvcTool.find_instances():
            out.append(
                vs / "Common7" / "IDE" / "CommonExtensions" / "Microsoft" / "CMake" / "CMake" / "bin" / "cmake.exe"
            )
        return out

    def install(self) -> None:
        """cmake 从 pip 装 wheel 再软链到 bin；系统自带的若达标就不动。"""
        p, m = self.p, self.m
        expr = m.get_tool_version("cmake")
        want = DepsManifest.split_expr(expr)[1]
        cmake_link = p.bin / f"cmake{p.exe}"

        if cmake_link.is_file() or cmake_link.is_symlink():
            return  # 幂等
        vcm = self.detect_version(self.root)
        if vcm and DepsManifest.is_version_match(vcm, expr):
            return  # 受管/系统已达标
        # 版本只由清单给；pip 渠道归 python 组件，这里只决定装不装、装完怎么落盘。
        pkg = f"cmake=={want}"  # 清单写确切版本：pip 就装这一版，避免「当下最新」漂移
        PythonTool(self.m, self.root).install_package(pkg)
        Utils.prepend_path(p.get_bin_dirs())
        src = shutil.which("cmake")
        if not src:
            raise RuntimeError("cmake 装完却找不到可执行文件")
        PLATFORM.make_executable_link(Path(src), cmake_link)
        Utils.log(f"cmake 由 pip 装入 venv：{cmake_link}（{self.detect_version(self.root)}）")

    def uninstall(self) -> None:
        self._remove([self.p.bin / f"cmake{self.p.exe}"])
        PythonTool(self.m, self.root).uninstall_package("cmake")


class NinjaTool(ToolBase):
    name = "ninja"
    download_sources = DownloadSources(
        urls={"github": {"prefixes": ["https://gh-proxy.com/", "https://ghfast.top/", "https://ghproxy.net/"]}},
    )
    check_order = 2

    def detect_version(self, root: Path | None = None) -> str | None:
        which, _ = self.find_executable()
        return Utils.capture_output([which, "--version"]) if which else None

    def find_candidates(self) -> list[Path]:
        """VS 自带 ninja 在 Common7/IDE/.../CMake/Ninja 下，不在 PATH —— 这是
        Windows 上"机器明明有 ninja 却判缺"最常见的一处。"""
        if not PLATFORM.is_windows:
            return []
        out = [r / "ninja" / "ninja.exe" for r in PLATFORM.get_program_roots()]
        for vs in MsvcTool.find_instances():
            out.append(vs / "Common7" / "IDE" / "CommonExtensions" / "Microsoft" / "CMake" / "Ninja" / "ninja.exe")
        return out

    def install(self) -> None:
        """Windows 用 GitHub 二进制；Linux 系统有就用，没有提示装。"""
        p, m = self.p, self.m
        exe, _src = self.find_executable()
        if exe:
            v = Utils.capture_output([exe, "--version"])
            if v and DepsManifest.is_version_match(v, m.get_tool_version("ninja")):
                Utils.log(f"ninja {v} 已就位（沿用本机安装）：{exe}")
                return
        if not PLATFORM.is_windows:
            raise RuntimeError("缺 ninja：sudo apt-get install -y ninja-build 后重跑")
        a = DepsManifest.get_tool_artifact("ninja", "windows", "x86_64")
        ver = str(a["version"])
        rel = DepsManifest.build_asset_rel("ninja", a)
        z = p.get_download_dir(rel.rsplit("/", 1)[-1])
        Downloader.download_from_sources(
            [*m.get_sources("github").get("prefixes", []), ""], rel, z, a["sha256"], "ninja"
        )
        p.ninja_bin.mkdir(parents=True, exist_ok=True)
        Utils.extract_zip(z, p.ninja_bin)
        PLATFORM.make_executable_link(p.ninja_bin / "ninja.exe", p.bin / f"ninja{p.exe}")
        Utils.log(f"ninja {ver} 已就位：{p.ninja_bin}")

    def uninstall(self) -> None:
        self._remove([self.p.ninja, self.p.bin / "ninja.exe", self.p.bin / "ninja"])


class ActionlintTool(ToolBase):
    """GitHub Actions workflow 的静态检查器（rhysd/actionlint）。

    版本与哈希来自 toolchain.json，CI 与本地走同一份：CI 用
    `node .github/scripts/toolchain-ver.cjs actionlint` 拼下载地址，本地由这里装到
    `$PS_DEPS_ROOT/toolchain/actionlint`，并在 `<root>/bin` 建链接（env.sh 已把该目录
    放在 PATH 前面，preflight 的 `have actionlint` 直接命中）。
    资产只有 2.3 MB，装一次之后零网络。
    """

    name = "actionlint"
    download_sources = DownloadSources(
        urls={"github": {"prefixes": ["https://gh-proxy.com/", "https://ghfast.top/", "https://ghproxy.net/"]}},
    )
    check_order = 2.5

    def detect_version(self, root: Path | None = None) -> str | None:
        which, _ = self.find_executable()
        if not which:
            return None
        out = Utils.capture_output([which, "-version"])
        # -version 打出两行：版本号，然后是安装来源说明。只要第一行。
        return out.splitlines()[0].strip() if out else None

    def install(self) -> None:
        p, m = self.p, self.m
        exe, _src = self.find_executable()
        if exe:
            v = self.detect_version()
            if v and DepsManifest.is_version_match(v, m.get_tool_field("actionlint", "require", default="")):
                Utils.log(f"actionlint {v} 已就位（沿用本机安装）：{exe}")
                return
        a = DepsManifest.get_tool_artifact("actionlint")
        ver = str(a["version"])
        rel = DepsManifest.build_asset_rel("actionlint", a)
        z = p.get_download_dir(rel.rsplit("/", 1)[-1])
        Downloader.download_from_sources(
            [*m.get_sources("github").get("prefixes", []), ""], rel, z, a["sha256"], "actionlint"
        )
        p.actionlint_bin.mkdir(parents=True, exist_ok=True)
        if a["os"] == "windows":
            Utils.extract_zip(z, p.actionlint_bin)
        else:
            # release 的 tar.gz 里只有一个顶层文件 actionlint，没有目录层，不能 strip。
            Utils.extract_tarball(z, p.actionlint_bin, strip=False)
        binary = p.actionlint_bin / f"actionlint{p.exe}"
        if not binary.exists():
            raise RuntimeError(f"actionlint 安装包解开后找不到可执行文件：{binary}")
        PLATFORM.make_executable_link(binary, p.bin / f"actionlint{p.exe}")
        Utils.log(f"actionlint {ver} 已就位：{p.actionlint_bin}")

    def uninstall(self) -> None:
        self._remove([self.p.actionlint, self.p.bin / f"actionlint{self.p.exe}"])


class PrettierTool(ToolBase):
    """Markdown / JSON 格式化器（npm 包 prettier）。

    装到 `$PS_DEPS_ROOT/toolchain/prettier/node_modules`，再把 npm 自己的 bin 入口挂到
    `<root>/bin`（env.sh 已把该目录放在 PATH 前面）。`check-format.py` 探测到 PATH 上的
    prettier 就直接用，不再走 `npx --yes prettier@x`——npx 每次都要做一遍 npm 解析，
    冷启动还要现下包。

    版本只有一个来源：`toolchain.json` 的 `toolchains.prettier.require`；CI 用
    `.github/scripts/toolchain-ver.cjs prettier` 读同一份。
    """

    name = "prettier"
    check_order = 2.6

    def detect_version(self, root: Path | None = None) -> str | None:
        which, _ = self.find_executable()
        if not which:
            return None
        return Utils.capture_output([which, "--version"])

    def install(self) -> None:
        p, m = self.p, self.m
        ver = m.get_pinned_version("prettier")
        exe, _src = self.find_executable()
        if exe:
            v = self.detect_version()
            if v and DepsManifest.is_version_match(v, ver):
                Utils.log(f"prettier {v} 已就位（沿用本机安装）：{exe}")
                return
        npm = shutil.which("npm")
        if not npm:
            raise RuntimeError(
                "prettier 是 npm 包：先装 Node.js 18+（自带 npm），再跑 python tools/setup/setup.py install prettier"
            )
        p.prettier.mkdir(parents=True, exist_ok=True)
        Utils.log(f"npm install prettier@{ver} → {p.prettier}")
        r = Utils.run(
            [npm, "install", "--prefix", p.prettier, "--no-save", "--no-audit", "--no-fund", f"prettier@{ver}"],
            cwd=p.prettier,
            check=False,
        )
        if r.returncode != 0:
            raise RuntimeError(f"npm install prettier@{ver} 失败（rc={r.returncode}）：检查 npm 源与网络")
        entry = p.prettier_modules / "prettier" / "bin" / "prettier.cjs"
        if not entry.is_file():
            raise RuntimeError(f"npm 装完找不到 prettier 入口：{entry}")
        dst = p.bin / ("prettier.cmd" if PLATFORM.is_windows else "prettier")
        dst.parent.mkdir(parents=True, exist_ok=True)
        # npm 的 .bin 存根按自身原位置（node_modules/.bin）解析 `..`；直接复制进 bin/ 会指向
        # 不存在的 <root>/prettier（实际装在 toolchain/prettier）。自写存根用相对自身位置的
        # 正确相对路径，内容纯 ASCII，不引入安装路径的码页问题。
        rel = os.path.relpath(entry, p.bin)
        if PLATFORM.is_windows:
            dst.write_text(f'@ECHO off\nnode "%~dp0{rel}" %*\n', encoding="ascii")
        else:
            dst.write_text(f'#!/bin/sh\nexec node "$(dirname "$0")/{Path(rel).as_posix()}" "$@"\n', encoding="ascii")
            dst.chmod(0o755)
        Utils.log(f"prettier {self.detect_version() or ver} 已就位：{dst}")

    def uninstall(self) -> None:
        self._remove([self.p.prettier, self.p.bin / ("prettier.cmd" if PLATFORM.is_windows else "prettier")])


class PythonTool(ToolBase):
    name = "python"
    detect_name = "python" if PLATFORM.is_windows else "python3"
    # python-build-standalone（pbs）：CPython 官方独立构建，钉死构建标识跨机器一致。
    # 薄壳/内核直接下载解压（系统自带 tar），不碰系统 Python、可整体卸载。
    download_sources = DownloadSources(
        urls={
            # pbs 受管解释器下载：完整 base（拼 /<tag>/<file> 即最终 URL）
            "python": {
                "official": "https://github.com/astral-sh/python-build-standalone/releases/download",
                "mirrors": [
                    "https://registry.npmmirror.com/-/binary/python-build-standalone",
                    "https://python-standalone.org/mirror/astral-sh/python-build-standalone",
                    "https://gh-proxy.com/https://github.com/astral-sh/python-build-standalone/releases/download",
                    "https://ghfast.top/https://github.com/astral-sh/python-build-standalone/releases/download",
                ],
            },
            # requirements.txt 里的 pip 包从 pypi 装。
            "pypi": {
                "official": "https://pypi.org/simple",
                "mirrors": [
                    "https://mirrors.aliyun.com/pypi/simple/",
                    "https://pypi.tuna.tsinghua.edu.cn/simple",
                ],
            },
        },
    )
    check_order = 3
    uninstall_attr = "python"

    def detect_version(self, root: Path | None = None) -> str | None:
        """PATH 顺序即优先级：venv（日常入口）→ pbs 受管解释器 → 系统 python。"""
        which, _ = self.find_executable()
        return (
            Utils.capture_output([which, "-c", "import sys;print('%d.%d.%d'%sys.version_info[:3])"]) if which else None
        )

    def find_candidates(self) -> list[Path]:
        """装了 Python 但没勾"加入 PATH" 的机器（Windows 官方安装器的默认行为）：
        扫 Program Files / LOCALAPPDATA/Programs 下的 Python3*，新版本在前。"""
        if not PLATFORM.is_windows:
            return []
        out = []
        for r in PLATFORM.get_program_roots():
            out += [d / "python.exe" for d in sorted(r.glob("Python3*"), reverse=True)]
        return out

    @staticmethod
    def install_pbs(root: Path) -> Path:
        """下载 python-build-standalone 受管解释器到 <root>/toolchain/python/pbs/python/。
        幂等：解释器已存在直接返回。四源轮询（清单 mirrors）+ 官方兜底 + sha256 校验。
        不经 uv、不碰系统 Python；卸载即删 toolchain/python，干净。"""
        import tarfile

        p = EnvPathLayout(root)
        m = DepsManifest()
        # 版本/文件名/哈希全部取自 artifacts 里当前平台那一条，不再拼 pbs 的 tag 表
        a = DepsManifest.get_tool_artifact("python")
        fname, want = a["file"], a["sha256"]
        pbs_exe = p.pbs_bin / ("python.exe" if p.exe else "python3")
        if pbs_exe.is_file() and Utils.capture_output([str(pbs_exe), "-c", "import sys;print(sys.version_info[:2])"]):
            return pbs_exe

        tarball = p.get_download_dir(fname)
        py_src = m.get_sources("python")
        mirrors = [*py_src.get("mirrors", []), py_src.get("official", "")]  # 官方直连兜底
        Downloader.download_from_sources(
            [*mirrors, ""], DepsManifest.build_asset_rel("python", a), tarball, want, "Python"
        )

        try:
            Utils.extract_tarball(tarball, p.pbs, strip=False)  # 保留顶层 python/ 目录
        except (tarfile.TarError, ValueError) as e:
            shutil.rmtree(p.pbs, ignore_errors=True)
            raise RuntimeError(f"Python 解压失败（安装包可能损坏）：{e}；清理后重跑重试") from e
        tarball.unlink(missing_ok=True)
        if not pbs_exe.is_file() or not Utils.capture_output(
            [str(pbs_exe), "-c", "import sys;print(sys.version_info[:2])"]
        ):
            shutil.rmtree(p.pbs, ignore_errors=True)
            raise RuntimeError("Python 解压后不可执行，重跑重试")
        Utils.log(f"受管 Python 已就位：{p.pbs}（sha256 校验通过）")
        return pbs_exe

    # ---- pip 渠道：pip 包只由本组件装、查、修；别的组件调这里，不自带 pip 逻辑 ----

    def get_requirements_path(self) -> Path:
        """requirements 文件：清单 python.requirements 指向，缺省仓库根 requirements.txt。"""
        rel = self.m.get_tool_field("python", "requirements", default="requirements.txt") or ""
        return REPO.root / rel

    @staticmethod
    def parse_requirements(text: str) -> dict[str, str]:
        """只认「包==版本」的钉死行，注释与空行跳过。

        requirements 是 pip 包版本的唯一声明处；这里生成表，不复制版本。
        """
        pins: dict[str, str] = {}
        for line in text.splitlines():
            body = line.split("#", 1)[0].strip()
            m = re.match(r"^([A-Za-z0-9][A-Za-z0-9_.\-]*)\s*==\s*(\S+)$", body)
            if m:
                pins[m.group(1)] = m.group(2)
        return pins

    @staticmethod
    def _package_key(name: str) -> str:
        """PEP 503 归一：shellcheck-py / shellcheck_py / Shellcheck.Py 是同一个包。

        requirements 写连字符、装完 pip list 回落成下划线，不归一就永远报「缺」。
        """
        return re.sub(r"[-_.]+", "-", name.strip().lower())

    def get_requirements_pins(self) -> dict[str, str]:
        """requirements 里的钉死包与版本；文件不存在就是空表。"""
        req = self.get_requirements_path()
        if not req.is_file():
            return {}
        return PythonTool.parse_requirements(req.read_text(encoding="utf-8", errors="ignore"))

    def pick_pip_index(self) -> str:
        """轮询 sources.pypi 取第一个可达 index；都不可达回显第一个，让安装阶段报真实错误。"""
        src = self.m.get_sources("pypi")
        mirrors = [*src.get("mirrors", []), src.get("official", "")]
        for u in mirrors:
            if u and Downloader.is_reachable(u.rstrip("/") + "/"):
                return u
        return mirrors[0] if mirrors else ""

    @staticmethod
    def find_ca_bundle() -> Path | None:
        """系统 CA bundle 的常见落点（Debian / RHEL / SUSE / BSD / Homebrew）；都没有返回 None。"""
        for p in (
            "/etc/ssl/certs/ca-certificates.crt",
            "/etc/pki/tls/certs/ca-bundle.crt",
            "/etc/pki/ca-trust/extracted/pem/tls-ca-bundle.pem",
            "/etc/ssl/ca-bundle.pem",
            "/etc/ssl/cert.pem",
            "/usr/local/etc/openssl@3/cert.pem",
        ):
            if Path(p).is_file():
                return Path(p)
        return None

    def run_pip(self, *args: str, env_extra: dict | None = None) -> None:
        """跑一条 pip：先原样；证书问题改用系统 CA bundle；仍失败才降级只信任当前 host。

        pip 由入口注入的 PATH 解析（venv 在前），不拼绝对路径。
        """
        index = self.pick_pip_index()
        base: list[object] = ["pip", "install", "--quiet", "--disable-pip-version-check"]
        if index:
            base += ["--index-url", index]
        r = Utils.run(
            base + list(args),
            capture_output=True,
            text=True,
            env={**os.environ, **(env_extra or {})},
            timeout=INSTALL_MAX_TIME,
        )
        if r.returncode == 0:
            return
        err = (r.stderr or "") + (r.stdout or "")
        if re.search(
            r"CERTIFICATE_VERIFY_FAILED|certificate verify failed|unable to get local issuer certificate", err, re.I
        ):
            ca = PythonTool.find_ca_bundle()
            if ca:
                Utils.log(f"pip 证书校验失败，尝试系统 CA bundle：{ca}（保留校验）")
                r2 = Utils.run(
                    base + ["--cert", str(ca), *args],
                    capture_output=True,
                    text=True,
                    env={**os.environ, **(env_extra or {})},
                    timeout=INSTALL_MAX_TIME,
                )
                if r2.returncode == 0:
                    return
                err = (r2.stderr or "") + (r2.stdout or "")
            host = ""
            if index:
                mm = re.match(r"^[a-z]+://([^/]*)", index)
                host = mm.group(1) if mm else ""
            if host:
                Utils.log(f"系统 CA 仍失败，降级为仅信任当前源 host：{host}（关闭该 host 校验，仅此环境）")
                r3 = Utils.run(
                    base + ["--trusted-host", host, *args],
                    capture_output=True,
                    text=True,
                    env={**os.environ, **(env_extra or {})},
                    timeout=INSTALL_MAX_TIME,
                )
                if r3.returncode == 0:
                    return
                err = (r3.stderr or "") + (r3.stdout or "")
        # 走 log 而不是直接 print：prepare 模式下日志流已被换成 stderr，
        # 直接 print 会绕过这个约定，和 stdout 上的 JSON 抢同一条流。
        if err.strip():
            Utils.log(f"pip 安装错误详情：\n{err.strip()}")
        raise RuntimeError(f"pip 安装失败：{' '.join(args)}")

    def ensure_venv(self) -> Path:
        """保证 venv 可用（缺就下载 pbs 解释器建），返回 venv 里的 python 入口。幂等。"""
        p = self.p
        py = p.venv_bin / f"python{p.exe}"
        pip_exe = p.venv_bin / f"pip{p.exe}"
        if pip_exe.is_file():
            return py
        # 缺解释器就下载解压，sha256 校验
        pbs = self.install_pbs(self.root)
        # pbs 的 install_only 包自带 ensurepip，可直接建 venv
        p.venv.parent.mkdir(parents=True, exist_ok=True)
        Utils.log(f"创建 venv：{p.venv}")
        r = Utils.run([str(pbs), "-m", "venv", str(p.venv)], timeout=INSTALL_MAX_TIME)
        if r.returncode != 0 or not pip_exe.is_file():
            shutil.rmtree(p.venv, ignore_errors=True)
            raise RuntimeError(f"venv 创建失败：{p.venv}（pbs 解释器 {pbs}）")
        return py

    def install_packages(self, only: list[str] | None = None) -> None:
        """按 requirements 装 pip 包：only 为空装全部，给了就只装这几项（版本仍取 requirements）。"""
        self.ensure_venv()
        if only:
            pins = self.get_requirements_pins()
            by_key = {self._package_key(n): n for n in pins}
            unknown = [n for n in only if self._package_key(n) not in by_key]
            if unknown:
                raise RuntimeError(f"requirements 里没有 {'/'.join(unknown)}（可选：{'/'.join(pins)}）")
            for given in only:
                name = by_key[self._package_key(given)]
                self.run_pip(f"{name}=={pins[name]}")
            Utils.log(f"pip 包已安装：{'、'.join(only)}")
            return
        req = self.get_requirements_path()
        if not req.is_file():
            return
        self.run_pip("-r", str(req))
        Utils.log(f"pip 依赖已安装：{req}")

    def install_package(self, spec: str) -> None:
        """装一个显式规格的包（版本由调用方给，如 cmake==…）：只建 venv，不连带整批 requirements。"""
        self.ensure_venv()
        self.run_pip(spec)

    def uninstall_package(self, name: str) -> None:
        """从 venv 卸一个包；venv 不在就跳过。"""
        py = self.p.venv_bin / f"python{self.p.exe}"
        if not py.is_file():
            return
        Utils.run(
            [str(py), "-m", "pip", "uninstall", "-y", name],
            capture_output=True,
            text=True,
            timeout=INSTALL_MAX_TIME,
        )
        Utils.log(f"venv 内 pip 包已卸载：{name}")

    def get_installed_packages(self) -> dict[str, str]:
        """venv 里已装的包 {归一名字: 版本}；一次 pip list 全表，不按包起进程。"""
        py = self.p.venv_bin / f"python{self.p.exe}"
        if not py.is_file():
            return {}
        out = Utils.capture_output([str(py), "-m", "pip", "list", "--format=json", "--disable-pip-version-check"])
        if not out:
            return {}
        try:
            items = json.loads(out)
        except json.JSONDecodeError:
            return {}
        return {
            PythonTool._package_key(str(e.get("name", ""))): str(e.get("version", ""))
            for e in items
            if isinstance(e, dict)
        }

    def get_console_scripts(self) -> dict[str, list[str]]:
        """{包名小写: 可执行名}——有可执行的算工具，没有的算库。

        两种装法都算：声明 console_scripts 的（clang-format、mypy、aqtinstall），
        和直接把二进制塞进 venv 脚本目录的（ruff 的 wheel 就是这种，没有入口点）。
        """
        py = self.p.venv_bin / f"python{self.p.exe}"
        if not py.is_file():
            return {}
        code = (
            "import importlib.metadata as m, json\n"
            "out = {}\n"
            "for d in m.distributions():\n"
            "    name = d.metadata['Name']\n"
            "    if not name:\n"
            "        continue\n"
            "    names = {e.name for e in d.entry_points if e.group == 'console_scripts'}\n"
            "    for f in d.files or ():\n"
            "        s = str(f)\n"
            "        if s.startswith('../../../bin/') or s.startswith('../../../Scripts/'):\n"
            "            names.add(s.rsplit('/', 1)[-1])\n"
            "    out[name.lower()] = sorted(names)\n"
            "print(json.dumps(out))\n"
        )
        out = Utils.capture_output([str(py), "-c", code])
        if not out:
            return {}
        try:
            return {PythonTool._package_key(k): list(v) for k, v in json.loads(out).items()}
        except json.JSONDecodeError:
            return {}

    def get_packages(self) -> list[dict]:
        """requirements 逐条体检：装了哪版、有入口还是库、合不合钉死值。"""
        pins = self.get_requirements_pins()
        actual = self.get_installed_packages()
        scripts = self.get_console_scripts()
        rows = []
        for name, want in pins.items():
            key = self._package_key(name)
            got = actual.get(key, "")
            rows.append(
                {
                    "name": name,
                    "require": want,
                    "actual": got or "缺",
                    "kind": "tool" if scripts.get(key) else "lib",
                    "ok": got == want,
                }
            )
        return rows

    def get_health_record(self) -> dict:
        """python 记录带上 pip 包逐条状态；整体 ok 仍只看解释器，包缺失在 packages 里各自标。"""
        rec = super().get_health_record()
        rec["packages"] = self.get_packages()
        return rec

    def install(self) -> None:
        """建 venv，再按 requirements 装齐 pip 包（venv 已就绪就只补包）。"""
        self.ensure_venv()
        self.install_packages()


class CcacheTool(ToolBase):
    name = "ccache"
    download_sources = DownloadSources(
        urls={"github": {"prefixes": ["https://gh-proxy.com/", "https://ghfast.top/", "https://ghproxy.net/"]}},
    )
    check_order = 4
    uninstall_attr = "ccache"

    # ccache 的纯策略正文。用户可能手工改过（比如调 max_size），所以只有"内容与模板一致"
    # 时才重写；改过就保留，绝不静默覆盖。
    # depend_mode 按平台区分（IL2L1I）：MSVC 的依赖信息走 /showIncludes（stdout 文本），
    # 不是 GCC 的 -MD/.d；实测 direct hit 可能不回放包含链，Ninja depfile 缺头文件依赖，
    # 改接口头文件不触发重编 → 陈旧 TU 虚表槽位错位崩溃（IL2K1T）。正确性优先于命中速度。
    _CONF_COMMON_HEAD = (
        "# 由 tools/setup/setup.py 生成；纯策略，与路径无关。\n"
        "# 改这里对命令行 / IDE / CI 同时生效（不要用 shell export 覆盖）。\n"
        "max_size = 5G\n"
    )
    _CONF_DEPEND_GCC = (
        "# depend mode：用编译器 -MD 依赖信息判命中，跳过完整预处理（实测命中路径 90ms→65ms）。\n"
        "# GCC 支持；CMake 默认给 CXX 加 -MD -MT，无需额外参数。\n"
        "depend_mode = true\n"
    )
    _CONF_DEPEND_MSVC = (
        "# depend mode：MSVC 依赖信息走 /showIncludes（stdout 文本），不是 GCC 的 -MD/.d；\n"
        "# 实测该组合下 direct hit 可能不回放包含链：Ninja depfile 缺头文件依赖，\n"
        "# 改接口头文件不触发重编 → 陈旧 TU 虚表槽位错位崩溃（IL2K1T）。\n"
        "# 正确性优先于命中速度，Windows/MSVC 下显式关闭。\n"
        "depend_mode = false\n"
    )
    _CONF_COMMON_TAIL = (
        "# hash_dir=false：工作目录不进哈希。仅当源码用相对路径的 __FILE__ 时才有意义，\n"
        "# 本项目不用 __FILE__（已核查），设为 false 可让不同 CWD 的构建共享缓存。\n"
        "hash_dir = false\n"
        "# PCH 共存所需；源码不用 __TIME__/__DATE__，这两项无正确性风险。\n"
        "# 切勿加 include_file_mtime/ctime：会让改过头文件的 TU 命中旧缓存、编出过期代码。\n"
        "sloppiness = pch_defines,time_macros\n"
        "# 缓存压缩，省磁盘；ccache 4.x 默认已开，显式声明以求各版本一致。\n"
        "compression = true\n"
        "compression_level = 5\n"
    )
    # 平台化前的旧模板。已按它落盘的 conf 属于模板产物而非手工定制，
    # write_conf 据此自动迁移到新模板（否则老机器永远停在 depend_mode=true）。
    CONF_BODY_LEGACY = _CONF_COMMON_HEAD + _CONF_DEPEND_GCC + _CONF_COMMON_TAIL

    @staticmethod
    def conf_body(is_windows: bool) -> str:
        """按平台返回 ccache.conf 模板正文。is_windows 显式传参以便单测覆盖两分支。"""
        depend = CcacheTool._CONF_DEPEND_MSVC if is_windows else CcacheTool._CONF_DEPEND_GCC
        return CcacheTool._CONF_COMMON_HEAD + depend + CcacheTool._CONF_COMMON_TAIL

    @staticmethod
    def write_conf(root: Path, is_windows: bool | None = None) -> Path:
        """把纯策略写进 $CCACHE_DIR/ccache.conf（与路径无关、持久、所有入口共享）。
        与 shell 环境变量的分工：conf 承载 max_size/depend_mode/hash_dir/sloppiness 纯策略，
        shell 只暴露 CCACHE_DIR 物理位置；conf 优先级低于环境变量，shell 里绝不能 export 策略。
        is_windows 缺省取运行平台；测试显式传入以覆盖两分支。
        迁移规则：与目标模板一致 → 不动；与旧模板（CONF_BODY_LEGACY）一致 → 视为模板
        产物，重写为当前平台模板；与两代模板都不同 → 手工定制，保留不动。"""
        if is_windows is None:
            is_windows = PLATFORM.is_windows
        target = CcacheTool.conf_body(is_windows)
        d = EnvPathLayout(root).ccache_conf_dir
        conf = d / "ccache.conf"
        d.mkdir(parents=True, exist_ok=True)
        if conf.is_file():
            old = conf.read_text(encoding="utf-8", errors="ignore")
            if old.strip() == target.strip():
                return conf
            if old.strip() == CcacheTool.CONF_BODY_LEGACY.strip():
                conf.write_text(target, encoding="utf-8")
                Utils.log(f"ccache 策略随模板升级迁移（depend_mode 已平台化，IL2L1I）：{conf}")
                return conf
            Utils.log(f"保留已有 ccache 策略（与模板不同，视为手工定制）：{conf}")
            return conf
        conf.write_text(target, encoding="utf-8")
        Utils.log(f"已写入 ccache 策略 {conf}")
        return conf

    def detect_version(self, root: Path | None = None) -> str | None:
        """受管 ccache/bin 已在 PATH 最前，which 命中即受管版本，否则回落系统。"""
        which, _ = self.find_executable()
        return Utils.parse_version_output([which, "--version"], r"ccache version (\S+)") if which else None

    def find_candidates(self) -> list[Path]:
        """scoop / chocolatey / 独立解压的 ccache 常不在 PATH（scoop 的 shims 才在）。"""
        if not PLATFORM.is_windows:
            return []
        out = [r / "ccache" / "ccache.exe" for r in PLATFORM.get_program_roots()]
        home = os.environ.get("USERPROFILE")
        if home:
            out.append(Path(home) / "scoop" / "shims" / "ccache.exe")
        pd = os.environ.get("ProgramData")
        if pd:
            out.append(Path(pd) / "chocolatey" / "bin" / "ccache.exe")
        return out

    def install(self) -> None:
        """Windows 用 GitHub 二进制；Linux 优先系统版本，再固化到持久目录。"""
        p, m = self.p, self.m
        exe, src = self.find_executable()
        if exe and src == "managed":
            Utils.log(f"ccache 已就位：{exe}")
            return
        if exe and PLATFORM.is_windows:
            # Windows 上机器里已经有一份达标的 ccache（scoop/choco/独立安装）就沿用，
            # 不再下载一份到 .ps-deps；Linux 仍按原设计把系统 ccache 固化进受管目录。
            v = Utils.parse_version_output([exe, "--version"], r"ccache version (\S+)")
            if v and DepsManifest.is_version_match(v, m.get_tool_version("ccache")):
                Utils.log(f"ccache {v} 已就位（沿用本机安装）：{exe}")
                return
        if PLATFORM.is_windows:
            a = DepsManifest.get_tool_artifact("ccache", "windows", "x86_64")
            ver = str(a["version"])
            rel = DepsManifest.build_asset_rel("ccache", a)
            z = p.get_download_dir(rel.rsplit("/", 1)[-1])
            Downloader.download_from_sources(
                [*m.get_sources("github").get("prefixes", []), ""], rel, z, a["sha256"], "ccache"
            )
            Utils.extract_zip(z, p.ccache)
            inner = p.ccache / f"ccache-{ver}-windows-x86_64"
            if inner.is_dir():  # zip 带顶层目录：摊平到 toolchain/ccache
                for f_ in inner.iterdir():
                    shutil.move(str(f_), p.ccache / f_.name)
                inner.rmdir()
            # 接线目录：ccache/bin 在 PATH 最前，exe 必须落到这里探测才命中
            p.ccache_bin_dir.mkdir(parents=True, exist_ok=True)
            shutil.copy2(p.ccache / "ccache.exe", p.ccache_bin_dir / "ccache.exe")
            Utils.log(f"ccache {ver} 已就位：{p.ccache_bin_dir / 'ccache.exe'}")
            return
        # Linux：系统有 ccache 就固化（连依赖库一起拷，环境重置不丢）；没有则提示
        sys_cc = shutil.which("ccache")
        if not sys_cc:
            raise RuntimeError("缺 ccache：sudo apt-get install -y ccache 后重跑 install ccache")
        shutil.rmtree(p.ccache, ignore_errors=True)
        p.ccache_bin_dir.mkdir(parents=True)
        p.ccache_libexec.mkdir(parents=True)
        p.ccache_lib.mkdir(parents=True)
        shutil.copy2(sys_cc, p.ccache_libexec / "ccache-real")
        ldd = Utils.capture_output(["ldd", sys_cc]) or ""
        for line in ldd.splitlines():
            mm = re.search(r"=> (/\S+)", line)
            if not mm:
                continue
            base = Path(mm.group(1)).name
            if re.match(r"libc\.so\.|libm\.so\.|ld-linux", base):
                continue
            src_l = Path(mm.group(1))
            if src_l.is_file():
                target = p.ccache_lib / base
                if not target.exists():
                    shutil.copy2(src_l, target)
        wrapper = p.ccache_bin_dir / "ccache"
        wrapper.write_text(
            "#!/bin/bash\n"
            'SELF_DIR=$(cd "$(dirname "$0")" && pwd)\n'
            'export LD_LIBRARY_PATH="$SELF_DIR/../lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"\n'
            'exec -a ccache "$SELF_DIR/../libexec/ccache-real" "$@"\n',
            encoding="utf-8",
        )
        wrapper.chmod(0o755)
        (p.ccache_libexec / "ccache-real").chmod(0o755)
        Utils.log(f"ccache 固化到 {p.ccache}")

    # ---------- 实编验收：拿 --print-stats 的命中数前后对比，确认真的命中而不是配了没用 ----------

    @staticmethod
    def _count_hits(ccache: str) -> int:
        """ccache 的累计命中次数（直连命中 + 预处理后命中）；拿不到统计就当 0。"""
        out = Utils.capture_output([ccache, "--print-stats"])
        if not out:
            return 0
        hits = 0
        for key in ("direct_cache_hit", "preprocessed_cache_hit"):
            mm = re.search(key + r"\s+(\d+)", out)
            if mm:
                hits += int(mm.group(1))
        return hits

    @classmethod
    def _probe(cls, ccache: str, cc: str) -> dict:
        """用当前编译器实编两次验缓存：首次 CCACHE_RECACHE 强制写，第二次必须命中。

        只有 CMake 知道生成器最终选了哪个编译器，所以 cc 由门禁传进来。
        cl.exe 必须在 vcvars 环境里才能跑，configure 期没有那个环境，就如实标 skip
        （缓存目录与禁用开关仍照常校验），不假装通过。
        """
        if Path(cc).name.lower() in ("cl", "cl.exe", "clang-cl", "clang-cl.exe"):
            return {
                "probe": "skip",
                "hits_before": 0,
                "hits_after": 0,
                "reason": "cl.exe 需要 vcvars 环境，configure 期无法直接调用；命中情况留到首次编译验证",
            }
        before = cls._count_hits(ccache)
        with tempfile.TemporaryDirectory(prefix="ps-ccache-probe-") as tmp:
            src = Path(tmp) / "probe.c"
            src.write_text("int ps_ccache_probe(void) { return 0; }\n", encoding="utf-8")
            obj = Path(tmp) / ("probe.obj" if PLATFORM.is_windows else "probe.o")
            args = ["/c", f"/Fo{obj}"] if PLATFORM.is_windows else ["-c", "-o", str(obj)]
            env = dict(os.environ)
            env["CCACHE_RECACHE"] = "1"
            first = Utils.run([ccache, cc, *args, str(src)], capture_output=True, text=True, env=env)
            if first.returncode != 0:
                tail = (first.stderr or first.stdout).strip()[:300]
                return {
                    "probe": "fail",
                    "hits_before": before,
                    "hits_after": before,
                    "reason": f"用 {cc} 编译探针失败：{tail}",
                }
            second = Utils.run([ccache, cc, *args, str(src)], capture_output=True, text=True)
            if second.returncode != 0:
                tail = (second.stderr or second.stdout).strip()[:300]
                return {
                    "probe": "fail",
                    "hits_before": before,
                    "hits_after": before,
                    "reason": f"第二次编译探针失败：{tail}",
                }
        after = cls._count_hits(ccache)
        if after <= before:
            return {
                "probe": "fail",
                "hits_before": before,
                "hits_after": after,
                "reason": f"实测没有命中（hits {before} -> {after}）；查 CCACHE_DIR 权限与 CCACHE_DISABLE",
            }
        return {"probe": "ok", "hits_before": before, "hits_after": after, "reason": ""}

    def get_configure_state(self, cc: str | None) -> dict:
        """ccache 可用性结论：找得到 + 缓存目录可写 + 没被 CCACHE_DISABLE 关掉 + 有编译器时实编命中。

        找没找到由本类自己回答（get_resolved_path 就是同一份发现），导演只管把 cc 递进来。
        """
        p = self.p
        path = self.get_resolved_path() or ""
        state = {
            "ok": False,
            "path": path,
            "dir": str(p.ccache_conf_dir),
            "probe": "skip",
            "hits_before": 0,
            "hits_after": 0,
            "reason": "",
        }
        if not path:
            state["reason"] = "未找到 ccache（python tools/setup/setup.py install ccache）"
            return state
        disable = os.environ.get("CCACHE_DISABLE", "")
        if disable and disable != "0":
            state["reason"] = f"CCACHE_DISABLE={disable}，缓存被显式关闭"
            return state
        try:
            p.ccache_conf_dir.mkdir(parents=True, exist_ok=True)
            probe_file = p.ccache_conf_dir / ".ps-write-probe"
            probe_file.write_text("ok", encoding="utf-8")
            probe_file.unlink()
        except OSError as e:
            state["reason"] = f"CCACHE_DIR 不可写（{p.ccache_conf_dir}）：{e}"
            return state
        state["ok"] = True
        if cc:
            state.update(self._probe(path, cc))
            if state["probe"] == "fail":
                state["ok"] = False
        return state


class RustTool(ToolBase):
    name = "rust"
    detect_name = "cargo"  # 版本探测与落点都走 cargo，命令名不叫 rust
    # rustup 安装器只从 archive/<版本>/<目标>/ 取：那是不可变路径，能把 sha256 钉死。
    # sh.rustup.rs / win.rustup.rs 是随版本滚动的短链，钉了哈希下次发版就必然失效，
    # 而不钉哈希等于把任意下载物直接以用户权限执行（供应链投毒）。
    download_sources = DownloadSources(
        urls={
            "rust": {
                # update_root 是 archive 与发行站的共同根；dist_server 供工具链下载
                "official": {
                    "dist_server": "https://static.rust-lang.org",
                    "update_root": "https://static.rust-lang.org/rustup",
                },
                "mirrors": [
                    {
                        "dist_server": "https://mirrors.ustc.edu.cn/rust-static",
                        "update_root": "https://mirrors.ustc.edu.cn/rust-static/rustup",
                    }
                ],
            }
        },
    )
    check_order = 5
    uninstall_attr = "rust"

    @staticmethod
    @lru_cache(maxsize=4)
    def read_channel(toml_path: Path) -> str:
        """读 rust-toolchain.toml 的 channel（rustup 与 CI 的原生入口）。"""
        if not toml_path.is_file():
            raise RuntimeError(f"缺 Rust 工具链声明：{toml_path}")
        m = re.search(r'channel\s*=\s*"([^"]+)"', toml_path.read_text(encoding="utf-8"))
        if not m:
            raise RuntimeError(f'{toml_path} 缺 channel = "..."')
        return m.group(1)

    @staticmethod
    def pick_source(m: DepsManifest) -> dict:
        """轮询 sources.rust（dist_server/update_root 两件套），全不通回显 official。"""
        src = m.get_sources("rust")
        mirrors = [*src.get("mirrors", []), src.get("official", {})]
        if not mirrors:
            return {}
        for x in mirrors:
            root = x.get("update_root")
            if root and Downloader.is_reachable(root.rstrip("/") + "/release-stable.toml"):
                return x
        return mirrors[0]

    def find_rustup_installer(self, picked: dict) -> tuple[str, str]:
        """rustup-init 的下载 URL 与期望 sha256；缺哈希直接报错，绝不静默跳过校验。"""
        try:
            a = DepsManifest.get_tool_artifact("rust")
        except RuntimeError as e:
            raise RuntimeError(f"清单缺 rustup 安装器校验信息：拒绝执行未校验的安装器（{e}）") from e
        root = picked.get("update_root") or "https://static.rust-lang.org/rustup"
        return f"{root.rstrip('/')}/{DepsManifest.build_asset_rel('rust', a)}", a["sha256"]

    def detect_version(self, root: Path | None = None) -> str | None:
        """工程钉的 channel 优先（读 rust-toolchain.toml + rustup toolchain 目录），
        不能拿 default toolchain 充数，否则体检会假阳性。
        找 toolchain 时既要看 $RUSTUP_HOME，也要看受管 root——受管 rustup 把 1.93 装在
        <root>/toolchain/rust/rustup 下，只查系统 ~/.rustup 会把已装好的判成缺。"""
        channel = self.get_channel()
        if channel:
            homes = []
            env_home = os.environ.get("RUSTUP_HOME", "")
            if env_home:
                homes.append(Path(env_home))
            homes.extend([Path.home() / ".rustup", self.p.rustup_home])
            for rustup_home in homes:
                chains_dir = rustup_home / "toolchains"
                if not chains_dir.is_dir():
                    continue
                for d in sorted(chains_dir.glob(f"{channel}-*")):
                    cargo = d / "bin" / ("cargo.exe" if PLATFORM.is_windows else "cargo")
                    if cargo.is_file():
                        return Utils.parse_version_output([str(cargo), "--version"], r"cargo (\S+)")
        which, _src = self.find_executable()  # 受管 cargo_bin 已在 PATH，系统 cargo 一般也在
        return Utils.parse_version_output([which, "--version"], r"cargo (\S+)") if which else None

    def find_candidates(self) -> list[Path]:
        """rustup 的默认落点（%USERPROFILE%\\.cargo\\bin）——PATH 被重置后仍能找到。"""
        if not PLATFORM.is_windows:
            return []
        return [Path(os.environ.get("USERPROFILE", str(Path.home()))) / ".cargo" / "bin" / "cargo.exe"]

    def get_channel(self) -> str:
        """工程钉的 channel；声明文件缺失或没写 channel 时返回空串（探测不该炸）。"""
        rel = self.m.get_tool_field("rust", "configuration", default=str(RepoPathLayout.RUST_TOML)) or ""
        try:
            return self.read_channel(REPO.root / rel)
        except RuntimeError:
            return ""

    def install(self) -> None:
        """装 rustup 和工程 channel，RUSTUP_HOME/CARGO_HOME 钉在环境根内。"""
        p, m = self.p, self.m
        want = self.get_channel() or m.get_pinned_version("rust")

        if Utils.detect_source("cargo", self.root) == "managed":
            if self.get_health_record()["ok"]:
                Utils.log(f"rust 已存在：{Utils.capture_output(['cargo', '--version'])}")
                return
            # 受管 rustup 已在，但工程钉的 channel 没装：只补工具链，不重下 rustup。
            rustup = p.cargo_bin / ("rustup.exe" if PLATFORM.is_windows else "rustup")
            if rustup.is_file():
                Utils.log(f"补装 rust 工具链 {want}（受管 rustup 已在）")
                env = {**os.environ, "RUSTUP_HOME": str(p.rustup_home), "CARGO_HOME": str(p.cargo_home)}
                r = Utils.run([str(rustup), "toolchain", "install", want], env=env, timeout=INSTALL_MAX_TIME)
                if r.returncode == 0 and self.get_health_record()["ok"]:
                    Utils.log(f"rust 工具链就绪：{want}")
                    return
        p.rust.mkdir(parents=True, exist_ok=True)
        picked = self.pick_source(m)
        env = {
            **os.environ,
            "RUSTUP_HOME": str(p.rustup_home),
            "CARGO_HOME": str(p.cargo_home),
        }
        if picked.get("dist_server"):
            env["RUSTUP_DIST_SERVER"] = picked["dist_server"]
        if picked.get("update_root"):
            env["RUSTUP_UPDATE_ROOT"] = picked["update_root"]
        args = ["-y", "--no-modify-path", "--default-toolchain", want]
        # 两个平台统一走 archive 的 rustup-init 二进制：Windows 是 .exe，Linux 是可执行
        # 文件。不再执行 sh.rustup.rs 的 shell 脚本——那种"下载来直接跑"的路径没法钉哈希。
        init_url, want_sha = self.find_rustup_installer(picked)
        # 防御性二次断言：rustup_installer 已经在缺哈希时抛错，这里再挡一道——
        # 任何分支都不得把未校验的可执行文件直接跑起来。
        if not want_sha:
            raise RuntimeError("rustup-init 缺 sha256：拒绝执行未校验的安装器")
        init = p.get_download_dir("rustup-init.exe" if PLATFORM.is_windows else "rustup-init")
        Utils.log(f"安装 rustup + {want} 到 {p.rust}（installer={init_url}，sha256 校验）")
        Downloader.download(
            init_url, init, want_sha256=want_sha, connect_timeout=DOWNLOAD_CONNECT_TIMEOUT, max_time=RUSTUP_MAX_TIME
        )
        if not PLATFORM.is_windows:
            init.chmod(0o755)
        r = Utils.run([str(init), *args], env=env, timeout=INSTALL_MAX_TIME)
        if r.returncode != 0 or Utils.detect_source("cargo", self.root) != "managed":
            raise RuntimeError("rustup 安装失败（见上方输出）")
        Utils.log(f"rust 已安装：{Utils.capture_output(['cargo', '--version'])}")

    def get_health_record(self) -> dict:
        """以工程钉的 channel 为准（清单版本仅兜底），实测须精确等于该 channel。"""
        req = self.get_channel() or self.m.get_pinned_version("rust")
        v = self.detect_version(self.root)
        src = self.find_executable()[1] if v else "none"
        return {"tool": "rust", "require": req, "actual": v or "缺", "source": src, "ok": bool(v) and v == req}

    def get_env_entries(self, row: dict) -> dict[str, str]:
        """受管 rust 才有自己的家政目录；系统 cargo 用系统的，不加变量。"""
        if row["source"] != "managed":
            return {}
        return {"RUSTUP_HOME": str(self.p.rustup_home), "CARGO_HOME": str(self.p.cargo_home)}

    def get_env_values(self) -> dict:
        """env 文件要渲染的 rust 术语：受管才覆盖货仓，系统只补 PATH，都没有则 mode=none。

        判定归本类自己（它最清楚 cargo 装在哪），入口类只按 mode 拼三种方言的文本。
        """
        src = Utils.detect_source("cargo", self.root)
        if src == "managed":
            return {
                "mode": "managed",
                "rustup_home": self.p.rustup_home,
                "cargo_home": self.p.cargo_home,
                "cargo_bin": self.p.cargo_bin,
            }
        if src == "system":
            return {"mode": "system", "cargo_bin": Path.home() / ".cargo" / "bin"}
        return {"mode": "none"}

    def resolve(self, override: str = "") -> dict:
        """显式 RUSTUP_TOOLCHAIN 时按"覆盖即跳过钉版校验"处理。

        与 src/CMakeLists 的覆盖口径一致，否则每次 configure 都会去下钉住的那个版本。
        """
        rec = super().resolve()
        if override and not rec["ok"]:
            rec["ok"] = True
            rec["note"] = f"RUSTUP_TOOLCHAIN={override} 显式覆盖，跳过钉版校验"
        return rec

    def install_hint(self) -> str:
        return "python tools/setup/setup.py install rust   # 或 rustup toolchain install <钉住的版本>"


class MsvcTool(ToolBase):
    """Windows MSVC（VS 2022 / VS 2022 Build Tools）。

    Qt 的 aqt arch 必须匹配编译器 ABI，因此先定编译器，再定 Qt 包。
    无 VS 时用 winget 安装最小 C++ 生成工具。
    """

    name = "msvc"
    download_sources = DownloadSources(urls={})  # VS2015 起的 VC 工具集都是 14.x
    check_order = 1.5

    def is_applicable(self) -> bool:
        return PLATFORM.is_windows

    @staticmethod
    def find_instances() -> list[Path]:
        """本机所有 Visual Studio 实例（含 Build Tools），按 VC 工具集版本从新到旧。

        VS 是 MSVC 的载体，所以"装了哪几套 VS"归本类：cmake / ninja 找 VS 自带副本、
        env 找 vcvars64 都向这里取数据，不各写一份枚举。
        """
        if not PLATFORM.is_windows:
            return []
        vswhere = (
            Path(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"))
            / "Microsoft Visual Studio"
            / "Installer"
            / "vswhere.exe"
        )
        if vswhere.is_file():
            out = Utils.capture_output([str(vswhere), "-all", "-prerelease", "-property", "installationPath"]) or ""
            paths = [Path(line.strip()) for line in out.splitlines() if line.strip()]
            if paths:
                return sorted(paths, key=MsvcTool._get_toolset_key, reverse=True)
        hits = []
        for var in ("ProgramFiles", "ProgramFiles(x86)"):
            base = os.environ.get(var)
            if not base:
                continue
            for vs in sorted((Path(base) / "Microsoft Visual Studio").glob("*/*"), reverse=True):
                if (vs / "Common7").is_dir():
                    hits.append(vs)
        return sorted(hits, key=MsvcTool._get_toolset_key, reverse=True)

    @staticmethod
    def _get_toolset_key(vs: Path) -> tuple:
        """按 VC/Tools/MSVC 的最高版本排序，避免 vswhere 先给 VS2019 而 Qt 6.12 要 VS2022。"""
        msvc = vs / "VC" / "Tools" / "MSVC"
        nums: list[tuple[int, ...]] = []
        if msvc.is_dir():
            for d in msvc.iterdir():
                if d.is_dir():
                    try:
                        nums.append(tuple(int(x) for x in d.name.split(".")))
                    except ValueError:
                        continue
        return max(nums) if nums else (0,)

    @classmethod
    def find_under(cls, rel: str) -> Path | None:
        """在所有 VS 实例里找某个相对路径，返回最新实例里的第一个命中。"""
        for vs in cls.find_instances():
            candidate = vs / rel
            if candidate.is_file():
                return candidate
        return None

    @staticmethod
    def _parse_version_from_path(vs: Path) -> str | None:
        """VS 实例的 VC 工具集版本：VC\\Auxiliary\\Build\\Microsoft.VCToolsVersion.default.txt"""
        f = vs / "VC" / "Auxiliary" / "Build" / "Microsoft.VCToolsVersion.default.txt"
        try:
            txt = f.read_text(encoding="utf-8", errors="ignore").strip()
        except OSError:
            return None
        return txt or None

    def _find_instance(self) -> tuple[Path, str] | None:
        for vs in self.find_instances():
            v = self._parse_version_from_path(vs)
            if v:
                return vs, v
        return None

    def detect_version(self, root: Path | None = None) -> str | None:
        hit = self._find_instance()
        return hit[1] if hit else None

    def get_resolved_path(self) -> str | None:
        hit = self._find_instance()
        return str(hit[0]) if hit else None

    def get_health_record(self) -> dict:
        """来源固定 system：MSVC 只可能来自系统装的 VS，我们不往 .ps-deps 里装编译器。"""
        expr = self.m.get_tool_version("msvc")
        v = self.detect_version()
        return {
            "tool": self.name,
            "require": expr,
            "actual": v or "缺",
            "source": "system" if v else "none",
            "ok": DepsManifest.is_version_match(v, expr),
        }

    def install(self) -> None:
        """winget 装 VS 2022 Build Tools 最小负载（MSVC + Windows SDK + 自带 CMake/Ninja）。"""
        if not PLATFORM.is_windows:
            raise RuntimeError("msvc 只在 Windows 上有意义")
        winget = shutil.which("winget")
        if not winget:
            raise RuntimeError(
                "缺 winget，无法自动装 MSVC；手工装 VS 2022 Build Tools（勾“使用 C++ 的桌面开发”）："
                "https://aka.ms/vs/17/release/vs_buildtools.exe"
            )
        Utils.log("winget 安装 VS 2022 Build Tools（MSVC + Windows SDK，约 1-2 GB，视网络 5-15 分钟）...")
        r = Utils.run(
            [
                winget,
                "install",
                "--id",
                "Microsoft.VisualStudio.2022.BuildTools",
                "-e",
                "--accept-package-agreements",
                "--accept-source-agreements",
                "--silent",
                "--override",
                "--quiet --wait --norestart --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended",
            ]
        )
        if r.returncode != 0:
            raise RuntimeError(
                f"VS Build Tools 安装失败（winget 返回 {r.returncode}）；"
                "手工装法见 https://aka.ms/vs/17/release/vs_buildtools.exe"
            )
        if not self.detect_version():
            raise RuntimeError("winget 报告成功但找不到 VC 工具集；装完请新开终端（环境未刷新）后重跑")
        Utils.log(f"MSVC {self.detect_version()} 已就位：{self.get_resolved_path()}")

    def get_vcvars_path(self) -> Path | None:
        """这份 VS 实例里的 vcvars64.bat；找不到返回 None（没装 VS 是正常状态）。"""
        return self.find_under("VC/Auxiliary/Build/vcvars64.bat")

    def get_vcvars_env(self) -> dict[str, str]:
        """跑一次 vcvars64，取回它设置的编译环境（PATH / INCLUDE / LIB / LIBPATH 等）。

        Linux 没有 MSVC，返回空；找不到 VS 也返回空，由 check 报缺，不在生成 env 时抛异常。
        """
        vcvars = self.get_vcvars_path()
        if vcvars is None:
            return {}
        try:
            # 直接给 cmd /c 传带引号的长命令会被 /s 的引号规则吃掉；落一个临时 .bat
            # 再执行，路径里有空格或括号也稳。
            with tempfile.NamedTemporaryFile("w", suffix=".bat", delete=False, encoding="mbcs", errors="replace") as fh:
                fh.write("@echo off\n")
                fh.write(f'call "{vcvars}" >nul 2>&1\n')
                fh.write("if errorlevel 1 exit /b 1\n")
                fh.write("set\n")
                bat = fh.name
            try:
                r = subprocess.run(
                    [os.environ.get("ComSpec", "cmd.exe"), "/d", "/c", bat],
                    capture_output=True,
                    text=True,
                    encoding="utf-8",
                    errors="replace",
                    timeout=60,
                )
            finally:
                Path(bat).unlink(missing_ok=True)
        except (OSError, UnicodeError, subprocess.TimeoutExpired):
            return {}
        if r.returncode != 0:
            return {}
        env: dict[str, str] = {}
        for line in r.stdout.splitlines():
            if "=" not in line:
                continue
            k, v = line.split("=", 1)
            if k and not k.startswith("="):
                env[k] = v
        # vcvars 的 `set` 会把当前进程的整份环境都吐出来（CUA_*、PSModulePath 等）。
        # 只留编译器/链接器真正需要的键，避免 env 文件被无关变量污染。
        keep = {
            "PATH",
            "INCLUDE",
            "LIB",
            "LIBPATH",
            "VCINSTALLDIR",
            "VCTOOLSINSTALLDIR",
            "VCTOOLSVERSION",
            "VSINSTALLDIR",
            "WINDOWSSDKDIR",
            "WINDOWSSDKVERSION",
            "UCRTCONTENTROOT",
            "UNIVERSALCRTSDKDIR",
            "WINDOWSSDKBINPATH",
            "VSCMD_ARG_TGT_ARCH",
            "VSCMD_ARG_HOST_ARCH",
            "VSCMD_VER",
        }
        env = {k: v for k, v in env.items() if k.upper() in keep}
        path_key = next((k for k in env if k.lower() == "path"), "")
        if path_key:
            orig = [d for d in os.environ.get("PATH", "").split(os.pathsep) if d]
            parts = [d for d in env[path_key].split(os.pathsep) if d]
            # vcvars 是在现有 PATH 前面插入自己的一组目录；尾部若是原始 PATH，
            # 就去掉，避免 env 文件里再抄一遍整条系统 PATH。
            if orig and len(parts) > len(orig):
                tail = [d.lower() for d in parts[-len(orig) :]]
                if tail == [d.lower() for d in orig]:
                    parts = parts[: -len(orig)]
            env[path_key] = os.pathsep.join(parts)
        if path_key:
            return env
        return {}


class QtTool(ToolBase):
    name = "qt"
    download_sources = (
        DownloadSources(  # aqt 的 arch 名随平台变：Linux 是 linux_gcc_64（6.8 起，落盘目录仍是 gcc_64），
            # Windows 是 win64_msvc2022_64。写成映射而不是单值，否则 Windows 会拿 Linux 名去装。
            # 版本写下限：install 取 6.8.3 去装，外部自备 Qt（实测 6.12）只要不低于它就算过。
            # ABI 不在这里存第二份：aqt 的 arch 名只由 QtTool.get_default_abi()
            # 提供（Windows 是 win64_msvc2022_64，Linux 是 linux_gcc_64），双份常量必然漂移。
            urls={
                # Qt 官方在线安装源（aqt 拉 metadata/包）
                "qt": {
                    "official": "https://download.qt.io",
                    "mirrors": ["https://mirrors.aliyun.com/qt"],
                },
                # aqtinstall 本身从 pypi 装。
                "pypi": {
                    "official": "https://pypi.org/simple",
                    "mirrors": [
                        "https://mirrors.aliyun.com/pypi/simple/",
                        "https://pypi.tuna.tsinghua.edu.cn/simple",
                    ],
                },
            },
        )
    )
    check_order = 6

    def get_qt_dir(self) -> Path | None:
        """abi 只喂 aqt（6.8 起 linux_gcc_64），落盘目录名未必跟随，
        按「版本目录下含 Qt6Config.cmake 的子目录」扫描，对命名漂移免疫。

        Qt 只有受管安装这一个来源（<PS_DEPS_ROOT>/toolchain/qt）。仓库内不再放
        第二份「免安装兜底」：那种目录由人工投放，setup.py 既不装也不卸，版本与
        toolchain.json 的门禁脱钩，且放在 build/ 下会被 `rm -rf build` 一并删掉。"""
        ver = self.m.get_pinned_version("qt")
        vdir = self.p.qt / ver
        if not vdir.is_dir():
            return None
        for d in sorted(vdir.iterdir()):
            if (d / "lib" / "cmake" / "Qt6" / "Qt6Config.cmake").is_file():
                return d
        return None

    def get_abi_name(self) -> str:
        """aqt 的 arch 名 = 与机器上真实编译器配套的那份 Qt。

        Linux 固定 linux_gcc_64；Windows 按实际编译器走：有 MSVC 就用
        win64_msvc2022_64，没有就报"先装 msvc"，绝不静默装一份 ABI 不配套的
        Qt（这种包能下载成功，但链接期才炸成 LNK2038）。PS_QT_ABI 可显式覆盖。
        """
        override = os.environ.get("PS_QT_ABI", "").strip()
        if override:
            return override
        if PLATFORM.is_windows and not MsvcTool(self.m, self.root).detect_version():
            raise RuntimeError(
                "没找到 MSVC：Windows 的 Qt 预编译包必须与编译器 ABI 配套。\n"
                "先装编译器：python tools/setup/setup.py install msvc"
                "（用 winget 装 VS 2022 Build Tools 最小负载），或手工装 VS 后重跑。"
            )
        return self.get_default_abi()

    @staticmethod
    def get_default_abi() -> str:
        """aqt 的 arch 名缺省值（无 PS_QT_ABI 覆盖时用）。

        Windows 取与 MSVC 配套的官方预编译包；MinGW 那套暂不作为默认
        （见 docs/develop/building.md）。Linux 只有 gcc 一种。
        """
        return "win64_msvc2022_64" if PLATFORM.is_windows else "linux_gcc_64"

    def install(self) -> None:
        """用 aqt 装 Qt。失败要清掉半截目录，否则下次会误判成已装。
        成功后的 env.sh 刷新由编排器统一做（组件间副作用显式化，不在组件里藏）。"""
        p, m = self.p, self.m
        qver = m.get_pinned_version("qt")
        host = PLATFORM.name
        abi = self.get_abi_name()
        if host == "windows" and not abi.startswith("win"):
            raise RuntimeError(f"qt.abi={abi} 不是 Windows 的 aqt arch 名（可用 PS_QT_ABI 覆盖，如 win64_msvc2022_64）")
        archives = m.get_tool_field("qt", "archives", default=["qtbase", "qtsvg", "qttools", "icu"])
        if existing := self.get_qt_dir():
            Utils.log(f"Qt {qver} 已存在：{existing}")
            return
        if not shutil.which("aqt"):
            # aqtinstall 的版本在 requirements，装它归 python 组件；装完仍缺才算失败。
            PythonTool(self.m, self.root).install_packages(["aqtinstall"])
            Utils.prepend_path(p.get_bin_dirs())
            if not shutil.which("aqt"):
                raise RuntimeError("缺 aqt：先跑 install python（venv 里装 aqtinstall）")

        qt_root = p.qt
        qt_root.mkdir(parents=True, exist_ok=True)
        qt_src = m.get_sources("qt")
        for base in [*qt_src.get("mirrors", []), qt_src.get("official", ""), ""]:
            Utils.log(f"尝试 Qt 源：{base or '官方'}")
            cmd = ["aqt", "install-qt", host, "desktop", qver, abi, "-O", qt_root]
            # aqt 的 --archives 是 nargs='*'，重复传 flag 只保留最后一个（实测只装 icu）。
            # 必须一次性把所有归档名跟在同一个 --archives 后面。
            cmd += ["--archives", *archives]
            if base:
                cmd += ["--base", base]
            r = Utils.run(cmd, timeout=INSTALL_MAX_TIME)
            # 成功条件：退出码 0 且 Qt6Config.cmake 已落盘；aqt 可能中断后仍返回 0。
            if r.returncode == 0 and self.get_qt_dir():
                break
            Utils.log(f"该源不可用或安装不完整（exit={r.returncode}），清理残留后换下一个")
            shutil.rmtree(qt_root / qver, ignore_errors=True)
        else:
            raise RuntimeError("Qt 下载失败（检查网络与 aqt 源）")
        installed_dir = self.get_qt_dir()
        if not installed_dir:
            raise RuntimeError(f"Qt 安装后仍找不到 {qver}/{abi}")
        Utils.log(f"Qt 已安装：{installed_dir}")

    def uninstall(self) -> None:
        ver = self.m.get_pinned_version("qt")
        self._remove([self.p.qt / ver])

    @staticmethod
    def _is_prefix(d: Path) -> bool:
        """认前缀的唯一判据：含 Qt6 的 CMake 包配置。目录名/版本号一律不作数。"""
        return (d / "lib" / "cmake" / "Qt6" / "Qt6Config.cmake").is_file()

    @staticmethod
    def _parse_prefix_version(qdir: Path) -> str | None:
        """从 Qt 的 CMake 包里抠版本。Qt6 把版本号写在 Qt6Core 子目录的
        Qt6CoreConfigVersionImpl.cmake（set(PACKAGE_VERSION "6.12.0")），
        不在 lib/cmake/Qt6/Qt6ConfigVersion.cmake——读错路径会一直"缺版本"。"""
        for f in (
            qdir / "lib" / "cmake" / "Qt6Core" / "Qt6CoreConfigVersionImpl.cmake",
            qdir / "lib" / "cmake" / "Qt6Core" / "Qt6CoreConfigVersion.cmake",
            qdir / "lib" / "cmake" / "Qt6" / "Qt6ConfigVersion.cmake",
        ):
            if not f.is_file():
                continue
            txt = f.read_text(encoding="utf-8", errors="replace")
            m = re.search(r'(?:set\()?PACKAGE_VERSION\s+"([^"]+)"', txt)
            if m:
                return m.group(1)
        return None

    @staticmethod
    def _find_roots() -> list[Path]:
        """扫描已知 Qt 安装根的两级子目录，不遍历整盘。"""
        if PLATFORM.is_windows:
            env = os.environ
            roots = [Path("C:/Qt"), Path("D:/Qt"), Path("E:/Qt")]
            for var in ("ProgramFiles", "ProgramFiles(x86)", "USERPROFILE"):
                if env.get(var):
                    roots.append(Path(env[var]) / "Qt")
            if env.get("LOCALAPPDATA"):
                roots.append(Path(env["LOCALAPPDATA"]) / "Programs" / "Qt")
            # 自定义安装目录：只看盘符下一层的 "<任意目录>/Qt"，不递归。
            for drive in ("C:/", "D:/", "E:/"):
                try:
                    for child in Path(drive).iterdir():
                        if child.is_dir() and (child / "Qt").is_dir():
                            roots.append(child / "Qt")
                except (OSError, PermissionError):
                    continue
            return roots
        home = Path(os.environ.get("HOME") or Path.home())
        return [home / "Qt", Path("/opt/Qt")]

    @staticmethod
    def _is_msvc_build(qdir: Path) -> bool:
        """Windows 上只有 MSVC 构建的 Qt 能与 MSVC 编译器配套：import 库是 Qt6Core.lib。
        MinGW 构建只有 lib/libQt6Core.a，配 MSVC 能 configure 通过、链接期才炸
        （LNK2038），所以在发现阶段就排掉。非 Windows 一律算通过。"""
        if not PLATFORM.is_windows:
            return True
        return (qdir / "lib" / "Qt6Core.lib").is_file()

    def _find_external(self) -> list[Path]:
        """在已知根里找所有合法 Qt 前缀：<root>/<版本>/<架构>/lib/cmake/Qt6。"""
        hits: list[Path] = []
        for root in self._find_roots():
            if not root.is_dir():
                continue
            for ver_dir in sorted(root.iterdir()):
                if not ver_dir.is_dir():
                    continue
                for arch_dir in sorted(ver_dir.iterdir()):
                    if self._is_prefix(arch_dir):
                        hits.append(arch_dir)
        return hits

    def _find_pkgmgr(self) -> list[Path]:
        """vcpkg 装出来的 Qt：installed/<triplet>/lib/cmake/Qt6。只读探测，不驱动包管理器。"""
        candidates = []
        if os.environ.get("VCPKG_ROOT"):
            candidates.append(Path(os.environ["VCPKG_ROOT"]))
        candidates += [Path("C:/vcpkg"), Path("D:/vcpkg"), Path(os.environ.get("HOME") or "") / "vcpkg"]
        hits: list[Path] = []
        for c in candidates:
            installed = c / "installed"
            if not installed.is_dir():
                continue
            for triplet in sorted(installed.iterdir()):
                if triplet.is_dir() and self._is_prefix(triplet):
                    hits.append(triplet)
        return hits

    def find_prefix(self) -> tuple[Path, str] | None:
        """Qt 前缀的唯一发现链，返回 (目录, 来源)。顺序固定，来源供 check/CMake 打印：
        cache/env（用户显式指定） → 受管前缀（install 装出来的） → 已知安装根 → 包管理器。"""
        for var, src in (("PS_QT_DIR", "env"), ("QTDIR", "env")):
            val = os.environ.get(var)
            if val and self._is_prefix(Path(val)):
                return Path(val), src
        for entry in os.environ.get("CMAKE_PREFIX_PATH", "").split(os.pathsep):
            if entry and self._is_prefix(Path(entry)):
                return Path(entry), "env"
        managed = self.get_qt_dir()
        if managed:
            return managed, ("managed" if managed.is_relative_to(self.root) else "repo-deps")
        # 多个扫描命中时取版本最高的：装了 6.8 和 6.12 就该用 6.12，而不是字典序第一个。
        scanned = self._find_external() + self._find_pkgmgr()
        if PLATFORM.is_windows:
            kept = [q for q in scanned if self._is_msvc_build(q)]
            if len(kept) != len(scanned):
                # 常见场景：机器上只有 Qt 在线安装器的 MinGW 组件。不猜、不硬配，
                # 直接当没装——后续 install 会装一份 MSVC 版。
                Utils.log(f"忽略 {len(scanned) - len(kept)} 份非 MSVC 构建的 Qt（与 MSVC 编译器 ABI 不配套）")
            scanned = kept
        if scanned:

            def key(p: Path) -> tuple:
                return (DepsManifest.parse_version(self._parse_prefix_version(p) or "0"), str(p))

            best = max(scanned, key=key)
            return best, "scan"
        return None

    def get_prefix_dir(self) -> Path | None:
        """只要前缀目录，来源不要——写 env / IDE 配置的调用方用这个。"""
        hit = self.find_prefix()
        return hit[0] if hit else None

    def detect_version(self, root: Path | None = None) -> str | None:
        """Qt 没有版本号命令：只看受管前缀在不在，在就给目录（卸载与 dry-run 的判据）。

        "这台机器能用哪份 Qt"是另一个问题，由 find_prefix 的完整发现链回答；
        这里只答"我们装的那份在不在"，否则外部自备的 Qt 会让 uninstall all 误删自己。
        root 只为与基类签名对齐。
        """
        q = self.get_qt_dir()
        return str(q) if q else None

    def get_resolved_path(self) -> str | None:
        hit = self.find_prefix()
        return str(hit[0]) if hit else None

    def get_health_record(self) -> dict:
        """受管 Qt 按钉版判（我们装的，必须确定）；外部自备 Qt 按同一条版本表达式判——
        manifest 写的是 `>=6.8.3`，所以 6.12 这种更新的合法安装不会被判死。"""
        expr = self.m.get_tool_version("qt")
        qver = DepsManifest.split_expr(expr)[1]
        hit = self.find_prefix()
        if hit is None:
            return {"tool": "qt", "require": expr, "actual": "缺", "source": "none", "ok": False}
        qdir, src = hit
        if src in ("managed", "repo-deps"):
            return {"tool": "qt", "require": qver, "actual": qver, "source": src, "ok": True}
        v = self._parse_prefix_version(qdir)
        return {
            "tool": "qt",
            "require": expr,
            "actual": v or "缺版本",
            "source": src,
            "ok": DepsManifest.is_version_match(v, expr),
        }

    def get_env_entries(self, row: dict) -> dict[str, str]:
        """Qt 前缀进 PS_QT_DIR 与 CMAKE_PREFIX_PATH；非 Windows 再把 lib 前置到 LD_LIBRARY_PATH。"""
        path = row["path"]
        if not path:
            return {}
        env = {"PS_QT_DIR": path}
        old_prefix = [d for d in os.environ.get("CMAKE_PREFIX_PATH", "").split(os.pathsep) if d and d != path]
        env["CMAKE_PREFIX_PATH"] = os.pathsep.join([path, *old_prefix])
        if not PLATFORM.is_windows:
            lib = str(Path(path) / "lib")
            old_ld = [d for d in os.environ.get("LD_LIBRARY_PATH", "").split(os.pathsep) if d and d != lib]
            env["LD_LIBRARY_PATH"] = os.pathsep.join([lib, *old_ld])
        return env

    def get_prepare_entry(self, row: dict, cc: str | None, from_cli: bool, warnings: list[str]) -> dict:
        """Qt 这一段结论：路径/来源/ABI，外加 ABI 与编译器不匹配的预警。

        ABI 名必须问 Aqt（只喂安装用），落盘目录名只作提示——两者不是一回事，
        混在一起会让 6.12 这类改名后的目录被误判。
        """
        abi = ""
        if row["path"]:
            try:
                abi = self.get_abi_name()
            except RuntimeError as e:
                warnings.append(f"Qt ABI 无法确定：{e}")
        qt: dict[str, Any] = {
            "ok": row["ok"],
            "path": row["path"],
            "actual": row["actual"],
            "source": row["source"],
            "abi": abi,
        }
        if from_cli and qt["path"]:
            # 前缀由 -DPS_QT_DIR 给出：来源标 cache，CMake 侧据此不覆盖用户的 -D。
            qt["source"] = "cache"
            row["source"] = "cache"
        if qt["path"] and cc:
            dirname = Path(qt["path"]).name.lower()
            msvc_cc = Path(cc).name.lower() in ("cl", "cl.exe", "clang-cl", "clang-cl.exe")
            if msvc_cc and "msvc" not in dirname:
                warnings.append(
                    f"Qt 前缀目录名 {dirname} 不像 MSVC ABI（期望 msvc*_64），而当前编译器是 MSVC，"
                    "链接期可能报 LNK2038/runtime mismatch；换一份 msvc 的 Qt：-DPS_QT_DIR=<…/msvc2022_64>"
                )
            elif not msvc_cc and "msvc" in dirname:
                warnings.append(
                    f"Qt 前缀目录名 {dirname} 是 MSVC ABI，但当前编译器不是 MSVC（同一份 Qt 不能跨 ABI 复用）"
                )
        return qt

    def install_hint(self) -> str:
        return "python tools/setup/setup.py install qt   # 或 cmake -DPS_QT_DIR=<Qt 前缀（含 lib/cmake/Qt6）>"


# ---------- 系统包：apt 与 git ----------
# 这两个都是系统里本来就有的东西：装不装、怎么装由平台定，不进受管目录。


class AptTool(ToolBase):
    """apt 包管理器（Linux）：声明 apt 源与包清单，缺了就补装。

    download_sources 只给 sources 汇总提供 apt 源默认值；本类不进 Director.install_order
    （那是受管组件的编排顺序），也不体检（check_order=-1）——系统包缺没缺由各组
    件自己的提示与 check 红项暴露，本类只负责"缺了就装"这一个动作。
    """

    name = "apt"
    check_order = -1  # 不体检：系统包不归本内核判红绿

    # Qt 6 编译运行所需的 GL/X11/xcb 开发包：装的、提示用户装的都是这一份清单。
    APT_PACKAGES = (
        "build-essential",
        "ccache",  # CcacheTool 在 Linux 上要求系统先有 ccache，交给这一层统一装
        "libgl1-mesa-dev",
        "libegl1-mesa-dev",
        "libxkbcommon-dev",
        "libxcb-cursor0",
        "libxcb-icccm4",
        "libxcb-image0",
        "libxcb-keysyms1",
        "libxcb-randr0",
        "libxcb-render-util0",
        "libxcb-shape0",
        "libxcb-xinerama0",
        "libxkbcommon-x11-0",
        "libfontconfig1",
        "libdbus-1-3",
    )

    download_sources = DownloadSources(
        urls={
            "apt": {
                "official": "http://archive.ubuntu.com/ubuntu",
                "mirrors": [
                    "https://mirrors.ustc.edu.cn/ubuntu",
                    "https://mirrors.aliyun.com/ubuntu",
                ],
            }
        },
    )

    def install(self) -> None:
        """Linux：按缺失检测后补装 APT_PACKAGES；Windows 没有这一层，直接返回。"""
        if PLATFORM.is_windows:
            return
        missing = []
        for pkg in AptTool.APT_PACKAGES:
            r = Utils.run(["dpkg-query", "-W", "-f=${Status}", pkg], capture_output=True, text=True)
            if "install ok installed" not in r.stdout:
                missing.append(pkg)
        if not missing:
            Utils.log("系统 apt 依赖齐备")
            return
        if not shutil.which("sudo") or Utils.run(["sudo", "-n", "true"]).returncode != 0:
            raise RuntimeError(f"缺系统依赖 {missing}，先执行：sudo apt-get install -y {' '.join(missing)}")
        # 裸机的 apt 索引可能为空/过期，直接 install 会报 Unable to locate package。
        # 先 update 刷新索引，再装；update 失败也照常往下走，让 install 的错误信息给出指引。
        Utils.log("apt 更新索引：apt-get update")
        Utils.run(["sudo", "-n", "env", "DEBIAN_FRONTEND=noninteractive", "apt-get", "update", "-qq"])
        Utils.log(f"apt 安装：{' '.join(missing)}")
        r = Utils.run(
            ["sudo", "-n", "env", "DEBIAN_FRONTEND=noninteractive", "apt-get", "install", "-y", "-qq", *missing]
        )
        if r.returncode != 0:
            raise RuntimeError("apt 安装失败，按上方提示手动补齐")


class GitTool(ToolBase):
    """git：二进制 + 仓库 hooks 配置，git 的知识只在这一个类里。

    不进 Director.install_order（全量 install 的第 0 步单独装它），也不体检（check_order=-1）：
    缺 git 时直接给指引，而不是让整轮体检红掉。
    """

    name = "git"
    check_order = -1  # 不体检：缺 git 由全量 install 拦，不做红项
    download_sources = DownloadSources(urls={})

    def detect_version(self, root: Path | None = None) -> str | None:
        which, _ = self.find_executable()
        return Utils.parse_version_output([which, "--version"], r"git version (\S+)") if which else None

    @staticmethod
    def is_hooks_installed() -> tuple[bool, str]:
        """core.hooksPath 指向本仓库 .githooks 且 hook 可执行。"""
        try:
            inside = (
                subprocess.run(
                    ["git", "-C", str(REPO.root), "rev-parse", "--is-inside-work-tree"],
                    capture_output=True,
                    text=True,
                    encoding="utf-8",
                    errors="replace",
                ).stdout.strip()
                == "true"
            )
        except OSError:
            return True, "skipped"
        if not inside or not REPO.githooks.is_dir():
            return True, "skipped"  # 非工作树跳过（不报错），对齐 bash
        cur = ""
        try:
            cur = subprocess.run(
                ["git", "-C", str(REPO.root), "config", "--get", "core.hooksPath"],
                capture_output=True,
                text=True,
                encoding="utf-8",
                errors="replace",
            ).stdout.strip()
        except OSError:
            pass
        if not cur:
            return False, "未设置"
        cur_abs = Path(os.path.abspath(os.path.join(REPO.root, cur) if not os.path.isabs(cur) else cur))
        want = REPO.githooks.resolve()
        ok = (
            cur_abs.resolve() == want
            and (REPO.githooks / "pre-commit").is_file()
            and (REPO.githooks / "pre-push").is_file()
        )
        return ok, cur

    @staticmethod
    def is_worktree() -> bool:
        """判断仓库根是否在 git 工作树内（挂载 hooks 的前置条件）。"""
        try:
            r = Utils.run(
                ["git", "-C", str(REPO.root), "rev-parse", "--is-inside-work-tree"], capture_output=True, text=True
            )
            return r.stdout.strip() == "true"
        except OSError:
            return False

    @staticmethod
    def mount_hooks() -> bool:
        """把 core.hooksPath 指向仓库 .githooks，并保证 hook 可执行。"""
        if not REPO.git.exists() and not GitTool.is_worktree():
            Utils.log("非 Git 工作树，跳过 Git hooks 安装")
            return True
        if not REPO.githooks.is_dir():
            Utils.log("未发现 .githooks（独立环境安装），跳过 Git hooks 安装")
            return True
        for h in ("pre-commit", "pre-push"):
            if not (REPO.githooks / h).is_file():
                raise RuntimeError(f"缺 hook 文件：{REPO.githooks / h}")
        r = Utils.run(
            ["git", "-C", str(REPO.root), "config", "--local", "core.hooksPath", ".githooks"],
            capture_output=True,
            text=True,
        )
        if r.returncode != 0:
            raise RuntimeError(f"git config core.hooksPath 设置失败：{r.stderr.strip()}")
        (REPO.githooks / "pre-commit").chmod(0o755)
        (REPO.githooks / "pre-push").chmod(0o755)
        Utils.log("已注册 Git hooks：core.hooksPath=.githooks")
        return True

    def install(self) -> None:
        """缺 git 时按平台给安装指引；仅 Linux 有免密 sudo 时才代装。"""
        if shutil.which("git"):
            return
        if PLATFORM.is_windows:
            raise RuntimeError(
                "缺 git：winget install --id Git.Git 安装后重跑，或 https://git-scm.com/download/win 手动下载"
            )
        if not shutil.which("sudo") or Utils.run(["sudo", "-n", "true"]).returncode != 0:
            raise RuntimeError("缺 git 且无免密 sudo，先执行后重跑：sudo apt-get install -y git")
        r = Utils.run(["sudo", "-n", "apt-get", "install", "-y", "-qq", "git"])
        if r.returncode != 0:
            raise RuntimeError("git 安装失败，请手动执行：sudo apt-get install -y git")

    def get_health_record(self) -> dict:
        """git-hook 这一行：hooks 是否指向本仓库 .githooks。字段形状只在本类定义。"""
        ok, cur = self.is_hooks_installed()
        return {"tool": "git-hook", "require": ".githooks", "actual": cur, "source": "local", "ok": ok}

    def resolve(self, override: str = "") -> dict:
        """git-hook 的解析记录：没有落点路径，其余与体检行一致（hook 无覆盖概念）。"""
        rec = self.get_health_record()
        rec["path"] = ""
        return rec

    @staticmethod
    def ensure_hooks(messages: list[str]) -> tuple[bool, str, str]:
        """Git hooks 必须在位：缺就挂一次，再复查；仍缺只记消息，不改变整体结论。"""
        ok, cur = GitTool.is_hooks_installed()
        action = "already"
        if not ok:
            try:
                GitTool.mount_hooks()
                action = "mounted"
            except Exception as e:
                messages.append(f"Git hooks 挂载失败：{e}")
            ok, cur = GitTool.is_hooks_installed()
        if not ok:
            messages.append("Git hooks 仍未就位（python tools/setup/setup.py repair）")
        return ok, cur, action


# ---------- 导演：排顺序、跑表、渲染；判定一概归各组件 ----------


class Director:
    """导演：把各组件自己算好的结论排成顺序、跑完、渲染，自己不替任何人做判定。

    三件事归它：
      - 安装/卸载：三张 Step 表 + install_order。顺序本身就是语义（先编译器 ABI 再 Qt、
        装完先自检再挂入口），所以只写在类里，调用方只管"跑哪张表"。
      - 体检/门禁：check / repair / prepare 只排序、遍历、拼接；缺件怎么补、
        环境变量怎么给、记录长什么样，全由对应 Tool 自己回答。
      - 互斥：动环境根的编排（install / repair / uninstall）自己持锁，锁是导演的事。
    只读的 check 不装东西、不写文件；repair 只重新接线，不碰安装态。
    """

    @dataclass(frozen=True)
    class Step:
        """计划里的一步：跑一个动作。severity=warn 的失败记一行继续，fatal 的立即上抛。"""

        name: str
        run: Callable[[], object]
        severity: str = "fatal"
        log_as: str = ""  # 失败日志的前缀，缺省用 name

    # 全量编排顺序：先编译器 ABI（msvc）再 Qt——Windows 上选哪份 Qt 由实际编译器决定。
    install_order = ("python", "cmake", "ninja", "ccache", "actionlint", "prettier", "msvc", "rust", "qt")
    lock_stale_after = 7200  # 锁里写了 pid；文件又超过 2 小时，按上次 Ctrl-C 的残留处理

    def __init__(self, m: DepsManifest, root: Path):
        self.m = m
        self.root = root
        self.p = EnvPathLayout(root)
        self.tools = ToolRegistry.get_tools(m, root)

    # ---- 互斥 ----

    @contextlib.contextmanager
    def lock_root(self, timeout: float = 30.0):
        """占住环境根：两个终端同时 install 会各自 rmtree 同一个 toolchain/<x>，最终装出半套。"""
        lock = self.root / ".ps-setup.lock"
        lock.parent.mkdir(parents=True, exist_ok=True)
        deadline = time.monotonic() + timeout
        fd = -1
        while fd < 0:
            try:
                fd = os.open(lock, os.O_CREAT | os.O_EXCL | os.O_WRONLY)
                os.write(fd, str(os.getpid()).encode())
            except FileExistsError:
                try:
                    stale = time.time() - lock.stat().st_mtime > self.lock_stale_after
                    pid = lock.read_text(encoding="utf-8", errors="ignore").strip() or "?"
                except OSError:
                    stale, pid = True, "?"
                if stale:
                    Utils.log(f"清掉残留锁 {lock}（pid={pid}，超过 2 小时）")
                    lock.unlink(missing_ok=True)
                    continue
                if time.monotonic() > deadline:
                    raise RuntimeError(
                        f"另一个 ps-setup 正在操作 {self.root}（pid={pid}）；等它结束，或确认无进程后删 {lock}"
                    ) from None
                time.sleep(0.5)
        try:
            yield
        finally:
            os.close(fd)
            lock.unlink(missing_ok=True)

    # ---- 三张计划表 ----

    def get_install_plan(
        self, names: list[str] | None = None, skip_system: bool = False, only: list[str] | None = None
    ) -> list[Step]:
        """这次装哪些、什么顺序：顺序只认 install_order，names 只做过滤。

        only 只给 python 用：只补 requirements 里这几项，不重跑整批。
        """
        unknown = [n for n in (names or []) if n not in self.tools]
        if unknown:
            raise RuntimeError(f"未知组件 {'/'.join(unknown)}（可选：{'/'.join(self.tools)}）")
        steps: list[Director.Step] = []
        # --only 是补 pip 包，系统包与它无关，别顺手动 apt
        if not PLATFORM.is_windows and not skip_system and not only and os.environ.get("PS_SKIP_SYSTEM") != "1":
            steps.append(
                Director.Step("系统依赖", AptTool(self.m, self.root).install, "warn", "系统依赖（可手动补齐后重跑）")
            )
        for name in self.install_order:
            if names and name not in names:
                continue
            # msvc 是 Windows 专属：全量安装时非 Windows 必须跳过，否则它的 install
            # 必抛「只在 Windows 上有意义」被计为失败项，让干净环境 install 返回 1。
            if name == "msvc" and not PLATFORM.is_windows:
                continue
            if name == "python" and only:
                # only 只走 PythonTool.install_packages(only)：不重跑整批 requirements
                tool = cast(PythonTool, self.tools[name])
                steps.append(Director.Step(name, partial(tool.install_packages, only), "warn", f"{name} 安装失败"))
                continue
            steps.append(Director.Step(name, self.tools[name].install, "warn", f"{name} 安装失败"))
        # 单项补装后 env.sh 可能是“无 Qt”时生成的，刷新让 PS_QT_DIR/CMAKE_PREFIX_PATH 跟上
        if (not names or "qt" in names) and QtTool(self.m, self.root).get_qt_dir() and (self.root / "env.sh").is_file():
            steps.append(Director.Step("qt-env", lambda: Entrypoints(self.m, self.root).write_env_sh()))
        return steps

    def get_post_install_plan(self) -> list[Director.Step]:
        """装完之后固定要做的几件事，顺序即语义：有红项就不许挂入口。"""
        return [
            Director.Step("env", lambda: Entrypoints(self.m, self.root).write_env_sh()),
            Director.Step("ccache", lambda: CcacheTool.write_conf(self.root)),
            Director.Step("hooks", lambda: GitTool.mount_hooks(), "warn", "hooks"),
            Director.Step("check", lambda: self.report()),
            Director.Step("mount", lambda: Entrypoints(self.m, self.root).mount_all()),
        ]

    def get_uninstall_plan(self, names: list[str]) -> list[Director.Step]:
        """卸载也是同一张表的反向用法：一个组件一步。"""
        return [Director.Step(n, self.tools[n].uninstall) for n in names]

    def run_steps(self, steps: list[Director.Step]) -> int:
        """按顺序跑完，返回失败步数；warn 的失败不打断后面的步。"""
        fails = 0
        for step in steps:
            try:
                step.run()
            except Exception as e:
                if step.severity == "fatal":
                    raise
                Utils.log(f"{step.log_as or step.name}：{e}")
                fails += 1
        return fails

    # ---- 门面：三条改动环境根的动作（各自持锁） ----

    def run_install(
        self, names: list[str] | None = None, skip_system: bool = False, only: list[str] | None = None
    ) -> int:
        """装（names 为空则全量 + 收尾），返回失败步数；全量失败直接上抛。
        全量的第 0 步是 git：hooks 与后续下载都靠它，裸机也得先有。
        only 是 python 的 pip 包子集：只补这几项，不整批重装。"""
        if only and names != ["python"]:
            raise RuntimeError("--only 只用于 install python（只补 requirements 里指定的包）")
        with self.lock_root():
            self.p.make_dirs()
            if names:
                return self.run_steps(self.get_install_plan(names, skip_system, only))
            fails = self.run_steps(
                [Director.Step("git", GitTool(self.m, self.root).install, "warn" if skip_system else "fatal", "git")]
            )
            fails += self.run_steps(self.get_install_plan(skip_system=skip_system))
            fails += self.run_steps(self.get_post_install_plan())
        if fails:
            raise RuntimeError(f"完成，但有 {fails} 项失败：按上方提示补齐后重跑 install")
        Utils.log("完成。新开终端 / VSCode / Windows Terminal 即已就绪，可直接 cmake --preset default")
        return 0

    def repair(self) -> int:
        """只修接线：env 文件、薄壳、git hooks、终端入口；不装不卸不体检。"""
        with self.lock_root():
            steps = [
                Director.Step("env", lambda: Entrypoints(self.m, self.root).write_env_all()),
                Director.Step("shells", lambda: ShellShims(self.m).write_shells(None), "warn", "薄壳重生成失败"),
                Director.Step("hooks", lambda: GitTool.mount_hooks(), "warn", "hooks"),
                Director.Step("mount", lambda: Entrypoints(self.m, self.root).mount_all()),
            ]
            return self.run_steps(steps)

    def run_uninstall(self, names: list[str], force: bool) -> int:
        """只删 toolchain 和 bin 链接；env.sh、profile 挂载、git hooks 都留着。
        系统 Python / 系统 cmake 不动。非交互场景必须 --force；交互场景给确认提示。"""
        if names == ["all"]:
            names = [n for n in self.install_order if self.tools[n].detect_version() is not None]
            if not names:
                Utils.log("没有已安装的受管组件可卸载")
                return 0
        unknown = [n for n in names if n not in self.tools]
        if unknown:
            raise RuntimeError(f"未知组件 {'/'.join(unknown)}（可选：{'/'.join(self.tools)} 或 all）")
        if not force:
            if not sys.stdin.isatty():
                raise RuntimeError(f"非交互卸载需显式 --force：uninstall {' '.join(names)} --force")
            r = input(f"确认卸载受管组件 {' '.join(names)}？（env.sh/挂载不受影响）[y/N] ")
            if r.strip().lower() not in ("y", "yes"):
                Utils.log("已取消")
                return 0
        with self.lock_root():
            self.run_steps(self.get_uninstall_plan(names))
        Utils.log("卸载完成。env.sh 可能含已卸载组件的路径，重跑 repair 刷新（挂载与系统组件不受影响）")
        return 0

    # ---- 体检与门禁 ----

    def get_ordered_tools(self) -> list[ToolBase]:
        """体检表顺序：有 check_order 且当前平台适用。"""
        return sorted(
            (t for t in self.tools.values() if t.check_order >= 0 and t.is_applicable()), key=lambda t: t.check_order
        )

    def report(self) -> None:
        """打印体检表；有红项就抛错（安装收尾的最后一道）。"""
        rows, ok = self.check()
        print(self.render_table(rows))
        if not ok:
            raise RuntimeError("体检未过：按上方提示补齐后重跑 install")

    def check(self, only: str | None = None) -> tuple[list[dict], bool]:
        """逐项体检，返回 (records, all_ok)。record 的字段就是 --json 的输出（含落点 path）。
        only 指定单项时只出该行（git-hook 除外）。"""
        rows = [t.resolve() for t in self.get_ordered_tools()]
        rows.append(self.tools["git"].resolve())
        if only:
            if only == "git-hook":
                rows = [r for r in rows if r["tool"] == "git-hook"]
            elif only in self.tools:
                rows = [r for r in rows if r["tool"] == only]
            else:
                raise RuntimeError(f"未知组件 {only}（可选：{'/'.join(self.tools)} 或 git-hook）")
        return rows, all(r["ok"] for r in rows)

    def resolve(self, name: str) -> dict:
        """单个组件的解析记录（体检 + 路径）。CMake 门禁在 configure 期消费它，
        --json 输出必须纯净：不带日志行、不带表格。"""
        if name == "git-hook":
            return self.tools["git"].resolve()
        if name not in self.tools:
            raise RuntimeError(f"未知组件 {name}（可选：{'/'.join(self.tools)} 或 git-hook）")
        return self.tools[name].resolve()

    def render_detail(self, rows: list[dict]) -> str:
        """check 的文本版：先一张表，再逐项列落点路径，最后给失败项的修法。

        修法由各组件自己的 install_hint() 回答，这里只负责摆位置。
        """
        lines = [self.render_table(rows), ""]
        pkgs = next((r.get("packages") for r in rows if r.get("tool") == "python"), None)
        if pkgs:
            lines.append("  python 包（requirements）：")
            for q in pkgs:
                lines.append(
                    "    {:<16} {:<10} {:<6} {}".format(q["name"], q["actual"], q["kind"], "✓" if q["ok"] else "✗")
                )
            miss = [q["name"] for q in pkgs if not q["ok"]]
            if miss:
                lines.append(
                    "    缺/不符：{} → python tools/setup/setup.py install python --only {}".format(
                        "、".join(miss), " ".join(miss)
                    )
                )
            lines.append("")
        lines.append("  落点：")
        for r in rows:
            fallback = "（未找到）" if not r["ok"] else "（不适用）"
            lines.append("    {:<8} {:<10} {}".format(r["tool"], f"({r['source']})", r["path"] or fallback))
        bad = [r for r in rows if not r["ok"]]
        if bad:
            lines += ["", "  修法："]
            for r in bad:
                name = r["tool"]
                fix = (
                    self.tools[name].install_hint()
                    if name in self.tools
                    else f"python tools/setup/setup.py install {name}"
                )
                lines.append(f"    {name:<8} {fix}")
        return "\n".join(lines)

    @staticmethod
    def render_table(rows: list[dict]) -> str:
        """把体检记录渲染成对齐文本表。"""
        lines = ["  {:<8} {:<10} {:<12} {:<10} {}".format("工具", "实测", "要求", "来源", "结果")]
        for r in rows:
            lines.append(
                "  {:<8} {:<10} {:<12} {:<10} {}".format(
                    r["tool"], r["actual"], r["require"], r["source"], "✓" if r["ok"] else "✗"
                )
            )
        return "\n".join(lines)

    # ---- prepare：一次算出 CMake configure 需要的全部结论（JSON 交接）----

    def _install_missing(
        self,
        scan: Callable[[], list[dict]],
        allow_install: bool,
        messages: list[str],
        warnings: list[str],
    ) -> tuple[list[dict], list[str], list[str]]:
        """缺件则按 install_order 补装一次，返回 (复查后的 rows, 仍缺的, 装过的)。

        补装后必须重新扫一遍：装了不等于装对（版本不满足、装到别的 ABI 都会留缺）。
        """
        rows = scan()
        missing = [r["tool"] for r in rows if not r["ok"]]
        installed: list[str] = []
        if missing and allow_install:
            messages.append(f"缺少 [{', '.join(missing)}]，按 install_order 自动安装")
            fails = self.run_steps(self.get_install_plan(missing))
            if fails:
                warnings.append(f"{fails} 个组件安装失败（日志见上），安装后仍缺请按 check 的修法补齐")
            installed = list(missing)
            Utils.prepend_path(self.p.get_bin_dirs())
            rows = scan()
            missing = [r["tool"] for r in rows if not r["ok"]]
        if missing:
            messages.append(f"仍有缺失：{', '.join(missing)}（python tools/setup/setup.py check 看修法）")
        return rows, missing, installed

    def _build_env(self, rows: list[dict]) -> dict:
        """configure 期要注入的环境：受管 bin 前置、扫描命中的父目录，再叠加各组件自己声明的变量。

        只在此处拼 PATH：CMake 侧不再自己猜目录，避免两边各拼一份导致顺序不同。
        PS_QT_DIR / RUSTUP_HOME 这些由各自 Tool 的 get_env_entries() 回答，这里只负责合并。
        """
        scanned: list[str] = []
        for rec in rows:
            if rec["ok"] and rec["source"] == "scan" and rec["tool"] != "qt" and rec["path"]:
                parent = str(Path(rec["path"]).parent)
                if parent not in scanned:
                    scanned.append(parent)
        head = [str(d) for d in self.p.get_bin_dirs()] + scanned
        tail = [d for d in os.environ.get("PATH", "").split(os.pathsep) if d and d not in head]
        env = {
            "PS_DEPS_ROOT": str(self.root),
            "PATH": os.pathsep.join(head + tail),
            "CCACHE_DIR": str(self.p.ccache_conf_dir),
        }
        # 倒序遍历：qt、rust 排在体检表尾，它们的变量就落在 PATH 之后，键序与既有输出一致。
        for rec in reversed(rows):
            env.update(self.tools[rec["tool"]].get_env_entries(rec))
        return env

    @staticmethod
    def _collect_rows(ordered: list[ToolBase], override: str) -> list[dict]:
        """逐项 resolve 出体检记录；显式覆盖由各组件在自己的 resolve 里认领。"""
        return [t.resolve(override) for t in ordered]

    def prepare(self, cc: str | None = None, allow_install: bool = True, qt_from_cli: bool = False) -> dict:
        """configure 期的唯一入口：体检 → 缺件补装 → 复查 → 算环境变量 → Qt → hooks → ccache。

        判定口径与 check 完全一致（同一个 resolve），这里只是把 check / install / repair /
        串成一次调用，并把结果整理成 CMake 能直接落地的形状——CMake 只读这份 JSON，
        不再自己扫盘、读 git config 或各装各的组件。
        """
        self.p.make_dirs()
        ordered = self.get_ordered_tools()
        messages: list[str] = []
        warnings: list[str] = []
        scan = partial(self._collect_rows, ordered, os.environ.get("RUSTUP_TOOLCHAIN", ""))
        rows, missing, installed = self._install_missing(scan, allow_install, messages, warnings)

        hook_ok, hook_cur, hook_action = GitTool.ensure_hooks(messages)

        qt_row = next(
            (r for r in rows if r["tool"] == "qt"), {"ok": False, "path": "", "actual": "缺", "source": "none"}
        )
        qt = cast(QtTool, self.tools["qt"]).get_prepare_entry(qt_row, cc, qt_from_cli, warnings)

        env = self._build_env(rows)

        ccache = cast(CcacheTool, self.tools["ccache"]).get_configure_state(cc)
        if ccache["reason"]:
            messages.append(f"ccache：{ccache['reason']}")
        elif ccache["probe"] == "ok":
            messages.append(
                f"ccache 实测命中：hits {ccache['hits_before']} -> {ccache['hits_after']}（CCACHE_DIR={ccache['dir']}）"
            )

        ok = all(r["ok"] for r in rows) and qt["ok"] and bool(qt["path"]) and hook_ok
        if ok and not missing:
            messages.insert(0, f"环境自检通过（{len(rows)} 项）")
        return {
            "ok": ok,
            "platform": "windows" if PLATFORM.is_windows else "linux",
            "ps_deps_root": str(self.root),
            "missing": missing,
            "installed": installed,
            "tools": rows,
            "env": env,
            "qt": qt,
            "git_hook": {"ok": hook_ok, "actual": hook_cur, "action": hook_action},
            "ccache": ccache,
            "messages": messages,
            "warnings": warnings,
        }


# ---------- 薄壳与入口 ----------


class ShellShims:
    """仓库里的薄壳（ubunt.sh / windows.ps1）：只负责搞到 Python 解释器，再把参数原样 exec 内核。

    模板与版本常量都归这里：常量从清单的 python artifacts 渲染，不手写。
    生成物被跟踪，所以 verify_shells 只比对不落盘——pre-commit 与门禁靠它拦手改。
    """

    def __init__(self, m: DepsManifest):
        self.m = m

    # 薄壳只把参数交给内核：版本常量从清单渲染，不手写。改了版本跑 repair 重生成。
    SH = """#!/usr/bin/env bash
# ubunt.sh — Linux 薄壳，由 repair 生成，勿手改。
# 找到 Python 就把参数原样交给 setup.py。
# 改 Python 版本后重跑：python3 tools/setup/setup.py repair
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
PS_DEPS_ROOT="${PS_DEPS_ROOT:-$HOME/.ps-deps}"
TOOL_PY="$ROOT/tools/setup/setup.py"

log() { echo "[ps-setup] $*"; }

# 日常路径：venv 已就绪，直接进内核
VENV_PY="$PS_DEPS_ROOT/toolchain/python/venv/bin/python"
if [ -x "$VENV_PY" ]; then
  exec "$VENV_PY" "$TOOL_PY" "$@"
fi

# venv 没了但解释器还在，先用它进内核（install 会补建 venv）
PBS_PY="$PS_DEPS_ROOT/toolchain/python/pbs/python/bin/python3"
if [ -x "$PBS_PY" ]; then
  exec "$PBS_PY" "$TOOL_PY" "$@"
fi

# 只有 git 走 apt；没免密 sudo 就打印命令让用户自己装
if ! command -v git >/dev/null 2>&1; then
  if command -v sudo >/dev/null 2>&1 && sudo -n true 2>/dev/null; then
    sudo DEBIAN_FRONTEND=noninteractive apt-get install -y -qq git
  else
    log "缺 git 且无免密 sudo，先执行后重跑：sudo apt-get install -y git"
    exit 1
  fi
fi

# 下载 pbs 解释器，解压到环境根，不碰系统 Python
case "$(uname -m)" in
  x86_64) FILE="{file_linux_x86}"; SHA="{sha_linux_x86}" ;;
  aarch64|arm64) FILE="{file_linux_a64}"; SHA="{sha_linux_a64}" ;;
  *) log "不支持的架构 $(uname -m)（受管 Qt/Python 只发布 x86_64/aarch64）"; exit 1 ;;
esac
PBS_DST="$PS_DEPS_ROOT/toolchain/python/pbs"
REL="{tag}/$FILE"
TMP="$(mktemp)"; OK=0
for M in {mirrors_bash}; do
  log "尝试 Python 源：$(echo "$M" | sed -E 's#https?://([^/]+).*#\\1#')"
  if curl -fsSL --connect-timeout 8 --max-time 600 --speed-limit 10240 --speed-time 30 \
    --retry 1 -o "$TMP" "${M%/}/$REL"; then
    [ "$(sha256sum "$TMP" | cut -d' ' -f1)" = "$SHA" ] || { log "  sha256 不符，换下一源"; continue; }
    OK=1; break
  fi
done
if [ "$OK" = 0 ]; then
  log "受管 Python 下载失败（$FILE，期望 sha256=$SHA）"
  log "可手动下载 $REL 解压到 $PBS_DST"; exit 1
fi
mkdir -p "$PBS_DST"
tar -xzf "$TMP" -C "$PBS_DST"        # pbs 顶层自带 python/ 目录
rm -f "$TMP"
[ -x "$PBS_PY" ] || { log "Python 解压后不可执行，检查 $PBS_DST"; exit 1; }
log "受管 Python 已就位：$PBS_PY（sha256 校验通过）"
exec "$PBS_PY" "$TOOL_PY" "$@"
"""

    PS1 = """# windows.ps1 — Windows 薄壳，由 repair 生成，勿手改。
# 找到 Python 就把参数原样交给 setup.py。
# ExecutionPolicy 拦 .ps1 时：powershell -ExecutionPolicy Bypass -File tools\\setup\\windows.ps1
# 或直接用 tools\\setup\\windows.bat。
# 改 Python 版本后重跑：python3 tools/setup/setup.py repair
$ErrorActionPreference = "Stop"
$RepoRoot = Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path))
$DepsRoot = if ($env:PS_DEPS_ROOT) { $env:PS_DEPS_ROOT } else { "$env:USERPROFILE\\.ps-deps" }
$ToolPy = Join-Path $RepoRoot "tools\\setup\\setup.py"
$File = "{file_win_x86}"
$Sha = "{sha_win_x86}"
$Tag = "{tag}"

function Write-Log($msg) { Write-Host "[ps-setup] $msg" }

# venv 已就绪，直接进内核
$VenvPy = Join-Path $DepsRoot "toolchain\\python\\venv\\Scripts\\python.exe"
if (Test-Path $VenvPy) {
    & $VenvPy $ToolPy @args
    exit $LASTEXITCODE
}

# venv 没了但解释器还在，先用它进内核
$PbsDst = Join-Path $DepsRoot "toolchain\\python\\pbs"
$PbsPy = Join-Path $PbsDst "python\\python.exe"
if (Test-Path $PbsPy) {
    & $PbsPy $ToolPy @args
    exit $LASTEXITCODE
}

# 下载 pbs 解释器并解压；Win10 1803+ 自带 tar.exe，不用装第三方工具
$Rel = "$Tag/$File"
$Tmp = Join-Path $env:TEMP $File
$Got = $false
foreach ($M in ({mirrors_ps})) {
    $Url = $M.TrimEnd("/") + "/" + $Rel
    Write-Log "尝试 Python 源：$([uri]$Url | Select-Object -ExpandProperty Host)"
    try {
        Invoke-WebRequest -Uri $Url -OutFile $Tmp -UseBasicParsing -TimeoutSec 600
        $hash = (Get-FileHash $Tmp -Algorithm SHA256).Hash.ToLower()
        if ($hash -ne $Sha) { Write-Log "  sha256 不符，换下一源"; continue }
        $Got = $true
        break
    } catch { Write-Log "  失败：$($_.Exception.Message)" }
}
if (-not $Got) {
    Write-Log "受管 Python 下载失败（$File，期望 sha256=$Sha）"
    Write-Log "可手动下载 $Rel 解压到 $PbsDst"
    exit 1
}
New-Item -ItemType Directory -Force -Path $PbsDst | Out-Null
tar -xf $Tmp -C $PbsDst        # pbs 顶层自带 python/ 目录；Win10 1803+ 自带 tar.exe
Remove-Item $Tmp -Force
if (-not (Test-Path $PbsPy)) { Write-Log "Python 解压后不可执行，检查 $PbsDst"; exit 1 }
Write-Log "受管 Python 已就位：$PbsPy（sha256 校验通过）"
& $PbsPy $ToolPy @args
exit $LASTEXITCODE
"""

    # ---------- overwrite：tools/setup 薄壳 ----------

    def build_shell_consts(self) -> dict:
        """薄壳常量直接取 python 的三条 artifacts（文件名/哈希同处一条），不再从 pbs 摊平表里翻。"""
        arts = {
            "linux_x86": DepsManifest.get_tool_artifact("python", "linux", "x86_64"),
            "linux_a64": DepsManifest.get_tool_artifact("python", "linux", "aarch64"),
            "win_x86": DepsManifest.get_tool_artifact("python", "windows", "x86_64"),
        }
        tags = {str(a["version"]).split("+", 1)[-1] for a in arts.values()}
        if len(tags) != 1:
            raise RuntimeError(f"toolchain.json 的 python 产物构建标识不一致：{sorted(tags)}")
        py_src = self.m.get_sources("python")
        mirrors = [*py_src.get("mirrors", []), py_src.get("official", "")]  # 官方直连兜底
        c = {"tag": tags.pop(), "mirrors_bash": " ".join(f'"{u}"' for u in mirrors)}
        c["mirrors_ps"] = ", ".join(f'"{u}"' for u in mirrors)  # PowerShell 数组须逗号分隔
        for key, a in arts.items():
            c[f"file_{key}"] = a["file"]
            c[f"sha_{key}"] = a["sha256"]
        return c

    @staticmethod
    def build_shell_text(tpl: str, c: dict) -> str:
        """占位符替换（不用 str.format：ps1 模板含字面 { }，会误伤）。"""
        for k, v in c.items():
            tpl = tpl.replace("{" + k + "}", str(v))
        return tpl

    def get_shell_targets(self, target: str | None) -> list[tuple[str, str]]:
        """待渲染的 (文件名, 正文) 列表；pbs 常量缺失时拒绝生成。"""
        c = self.build_shell_consts()
        if not all([c["tag"], c["file_linux_x86"], c["file_win_x86"], c["sha_linux_x86"], c["sha_win_x86"]]):
            raise RuntimeError("清单缺 python 的 artifacts（构建标识/文件名/sha256），无法生成薄壳")
        targets: list[tuple[str, str]] = []
        if target in (None, "ubunt", "sh", "all"):
            targets.append(("ubunt.sh", self.build_shell_text(self.SH, c)))
        if target in (None, "windows", "ps1", "all"):
            targets.append(("windows.ps1", self.build_shell_text(self.PS1, c)))
        return targets

    @staticmethod
    def encode_shell_bytes(name: str, body: str, prev: bytes | None) -> bytes:
        """按文件既有习惯编码：.ps1 带 BOM；既有文件用 CRLF 就继续用 CRLF。

        仓库里的 .ps1 是 CRLF（Windows 侧检出习惯），无条件写 LF 会让
        repair 每次都产生整文件 diff，漂移校验也就没意义了。
        """
        enc = "utf-8-sig" if name.endswith(".ps1") else "utf-8"
        if prev is not None and b"\r\n" in prev:
            body = body.replace("\n", "\r\n")
        return body.encode(enc)

    def verify_shells(self, target: str | None = None) -> list[str]:
        """只比对不落盘：返回与仓库文件不一致的薄壳名（空列表表示一致）。

        生成物被跟踪却没人拦手改，就永远会漂：pre-commit 与门禁调这个。
        """
        bad: list[str] = []
        for name, body in self.get_shell_targets(target):
            f = REPO.setup / name
            if not f.is_file():
                bad.append(f"{name}（缺文件）")
            elif f.read_bytes() != self.encode_shell_bytes(name, body, f.read_bytes()):
                bad.append(name)
        return bad

    def write_shells(self, target: str | None = None, out_dir: Path | None = None) -> list[Path]:
        """渲染 ubunt.sh / .ps1 到 tools/；pbs 常量缺失时拒绝生成。"""
        targets = self.get_shell_targets(target)
        d = out_dir or REPO.setup
        written = []
        for name, body in targets:
            f = d / name
            # Windows PowerShell 5.1 只有带 BOM 才按 UTF-8 读 .ps1；编码/换行见 encode_shell_bytes。
            f.write_bytes(self.encode_shell_bytes(name, body, f.read_bytes() if f.is_file() else None))
            if name.endswith(".sh"):
                f.chmod(0o755)
            Utils.log(f"已生成 {f}")
            written.append(f)
        return written


class Entrypoints:
    """开发环境入口：这台机器上“怎么进到这个仓库的开发环境”，成品都由这里写出去。

    三类写入策略，各自只动自己该动的地方：
      - overwrite      整份重写自造文件：env.sh / env.ps1 / env.bat、WT fragment
      - guarded_block  只在标记块内追加：$PROFILE / .bashrc，块外一个字不动
      - merge_json     只改受管键：WT defaultProfile、VSCode 用户 settings.json
    Git hooks 不是写文件，改的是仓库配置 core.hooksPath，单独一段。
    仓库薄壳归 ShellShims，不在这里。
    全部幂等；调用方不需要知道文件在哪、什么编码。
    """

    # ---------- 一处写全 ----------

    # .bashrc / $PROFILE 里的受管块：只动这两行之间的内容，块外一个字不改。
    MARK_BEGIN = "# >>> ps-setup env >>>"
    MARK_END = "# <<< ps-setup env <<<"

    @staticmethod
    def _validate_wt_settings(text: str, guid: str) -> None:
        """WT settings.json 是 JSONC（带注释），不能 json.loads：
        只检查括号配平与新键在位，够挡住"插错位置把文件写坏"。"""
        if text.count("{") != text.count("}"):
            raise ValueError("花括号不配平")
        if f'"defaultProfile": "{guid}"' not in text.replace("\n", " "):
            raise ValueError("defaultProfile 未写入")

    def __init__(self, m: DepsManifest | None = None, root: Path | None = None):
        self.m = m or DepsManifest()
        self.root = root or EnvPathLayout.get_default_root()
        self.p = EnvPathLayout(self.root)

    # ---------- 用户配置：备份 → 校验 → 必要时还原 ----------

    def _backup_user_config(self, path: Path) -> Path | None:
        """改用户自己的配置前留一份 <file>.ps-setup.bak（只保留最近一份，不堆垃圾）。"""
        if not path.is_file():
            return None
        bak = path.with_name(path.name + ".ps-setup.bak")
        try:
            shutil.copy2(path, bak)
        except OSError as e:
            Utils.log(f"备份 {path} 失败（{e}），放弃修改以免丢配置")
            raise
        return bak

    def _write_user_config(self, path: Path, text: str, validate: Callable[[str], None] | None = None) -> None:
        """写用户配置：先备份、后校验，校验不过自动还原。

        这些文件属于用户（.bashrc / VSCode settings / Windows Terminal settings），
        写坏一次就是白屏或终端起不来，所以宁可失败也不能留下半截内容。
        """
        old = path.read_text(encoding="utf-8", errors="ignore") if path.is_file() else None
        bak = self._backup_user_config(path)
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")
        if validate is None:
            return
        try:
            validate(text)
        except Exception as e:
            if old is not None:
                path.write_text(old, encoding="utf-8")
            raise RuntimeError(f"{path} 写入后校验失败（{e}），已还原" + (f"，备份 {bak}" if bak else "")) from e

    # ---------- overwrite：env.sh / env.ps1 / env.bat ----------

    @staticmethod
    def _quote_ps(value: str) -> str:
        """PowerShell 单引号字面量：内部单引号写两遍。"""
        return "'" + value.replace("'", "''") + "'"

    def build_rust_lines(self) -> list[str]:
        """只有受管 cargo 才覆盖 RUSTUP_HOME/CARGO_HOME，
        否则用系统 ~/.cargo（覆盖成空目录会让 rustup shim 找不到 toolchain）。
        「算」交给 RustTool.get_env_values()，这里只按 mode 出 sh 文本。"""
        vals = RustTool(self.m, self.root).get_env_values()
        if vals["mode"] == "managed":
            return [
                f'export RUSTUP_HOME="{vals["rustup_home"]}"',
                f'export CARGO_HOME="{vals["cargo_home"]}"',
                'export PATH="' + str(vals["cargo_bin"]) + ':$PATH"',
            ]
        if vals["mode"] == "system":
            return ['export PATH="' + str(vals["cargo_bin"]) + ':$PATH"']
        return []

    def build_env_body(self) -> str:
        """shell 要导出的环境变量文本。"""
        p, root = self.p, self.root
        lines = [f'export PS_DEPS_ROOT="{root}"']
        lines.append(f'export PATH="{p.bin}:{p.venv_bin}:{p.ccache_bin_dir}:$PATH"')
        qt = QtTool(self.m, self.root).get_prefix_dir()
        if qt:
            lines.append(f'export PS_QT_DIR="{qt}"')
            lines.append('export CMAKE_PREFIX_PATH="$PS_QT_DIR${CMAKE_PREFIX_PATH:+:$CMAKE_PREFIX_PATH}"')
            lines.append('export LD_LIBRARY_PATH="$PS_QT_DIR/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"')
        lines.append(f'export CCACHE_DIR="{p.ccache_cache}"')
        lines.extend(self.build_rust_lines())
        return "\n".join(lines)

    def write_env_sh(self) -> Path:
        """写 env.sh（临时文件 + 原子替换），同一 shell 重复 source 只在首次生效。"""
        root = self.root
        f = root / "env.sh"
        tmp = root / "env.sh.tmp"
        root.mkdir(parents=True, exist_ok=True)
        body = (
            f'# 由 tools/setup/setup.py 生成；非交互 shell 用 . "{f}" 引入。\n'
            "# 同一个 shell 里重复 source 只在首次生效，不层层追加 PATH。\n"
            'if [ -z "${PS_DEPS_ENV_LOADED:-}" ]; then\n' + self.build_env_body() + "\nexport PS_DEPS_ENV_LOADED=1\n"
            "fi\n"
        )
        tmp.write_text(body, encoding="utf-8")
        tmp.replace(f)
        return f

    def write_env_ps1(self) -> Path:
        """生成 Windows PowerShell 版 env，结构与 env.sh 一致。
        除受管工具链外，把 vcvars64 的编译器环境也一并落进来：project() 在
        DevEnvCheck 之前就要探测编译器，只准备 PATH/Qt 会在 configure 第一步失败。"""
        p, root = self.p, self.root
        qt = QtTool(self.m, self.root).get_prefix_dir()
        msvc = MsvcTool(self.m, self.root).get_vcvars_env()
        msvc_path = next((v for k, v in msvc.items() if k.lower() == "path"), "")
        f = root / "env.ps1"
        root.mkdir(parents=True, exist_ok=True)
        base_path = f"{p.bin};{p.venv_bin};{p.ccache_bin_dir}"
        lines = [
            "# 由 tools/setup/setup.py 生成；PowerShell 用 . <路径> 引入。",
            "# 同一个会话里重复加载只生效一次，不层层追加 PATH。",
            "if (-not $env:PS_DEPS_ENV_LOADED) {",
            f'  $env:PS_DEPS_ROOT = "{root}"',
            f"  $env:PATH = {self._quote_ps(base_path + (';' + msvc_path if msvc_path else ''))} + ';' + $env:PATH",
        ]
        for key, value in msvc.items():
            if key.lower() in ("path", "ps_deps_env_loaded"):
                continue
            lines.append(f"  $env:{key} = {self._quote_ps(value)}")
        if qt:
            lines += [
                f'  $env:PS_QT_DIR = "{qt}"',
                '  $env:CMAKE_PREFIX_PATH = "$env:PS_QT_DIR"',
                # 这里不写 LD_LIBRARY_PATH：Windows 的动态链接器不读它，且 Qt 的 DLL 在
                # bin 不在 lib。运行库由 cmake/RuntimeDeploy.cmake 的 windeployqt 负责。
            ]
        lines += [
            f'  $env:CCACHE_DIR = "{p.ccache_cache}"',
            '  $env:PS_DEPS_ENV_LOADED = "1"',
            "}",
        ]
        f.write_text("\n".join(lines) + "\n", encoding="utf-8-sig")
        return f

    def write_env_bat(self) -> Path:
        """生成 cmd 版 env，给双击/批处理用。先 call vcvars64，再叠加受管 PATH；
        调用方在同一 cmd 里 call 本文件，之后直接跑 cmake。"""
        p, root = self.p, self.root
        qt = QtTool(self.m, self.root).get_prefix_dir()
        vcvars = MsvcTool(self.m, self.root).get_vcvars_path()
        vcvars_arg = str(vcvars) if vcvars else ""
        lines = [
            "@echo off",
            "rem 由 tools/setup/setup.py 生成；cmd 用 call 引入。",
            "if defined PS_DEPS_ENV_LOADED goto :eof",
        ]
        if vcvars_arg:
            lines.append(f'call "{vcvars_arg}" >nul 2>&1')
        lines += [
            f'set "PS_DEPS_ROOT={root}"',
            f'set "PATH={p.bin};{p.venv_bin};{p.ccache_bin_dir};%PATH%"',
        ]
        if qt:
            lines += [f'set "PS_QT_DIR={qt}"', 'set "CMAKE_PREFIX_PATH=%PS_QT_DIR%"']
        lines += [f'set "CCACHE_DIR={p.ccache_cache}"', "set PS_DEPS_ENV_LOADED=1"]
        f = root / "env.bat"
        f.write_text("\n".join(lines) + "\r\n", encoding="utf-8")
        return f

    def write_env_all(self) -> list[Path]:
        """按平台把 env 文件写全：sh 全平台，ps1/bat 只在 Windows 有意义。"""
        out = [self.write_env_sh()]
        if PLATFORM.is_windows:
            out += [self.write_env_ps1(), self.write_env_bat()]
        return out

    # ---------- overwrite：Windows Terminal fragment ----------

    @staticmethod
    def _get_wt_settings_paths() -> list[Path]:
        """Windows Terminal 的 settings.json：Store 版与 unpackaged 版都可能存在。"""
        base = Path(os.environ.get("LOCALAPPDATA", ""))
        return [
            p
            for p in (
                base / "Packages" / "Microsoft.WindowsTerminal_8wekyb3d8bbwe" / "LocalState" / "settings.json",
                base / "Microsoft" / "Windows Terminal" / "settings.json",
            )
            if p.is_file()
        ]

    def mount_wt_fragment(self) -> str | None:
        """Windows Terminal fragments（官方挂载点，不碰用户 settings.json；未装 WT 静默降级）。
        profile 的 commandline 直接加载 env.ps1，不依赖用户是否启用了 PowerShell profile。"""
        if not PLATFORM.is_windows:
            return None  # Linux 无对应物，$PROFILE 已覆盖
        base = Path(os.environ.get("LOCALAPPDATA", "")) / "Microsoft" / "Windows Terminal" / "Fragments" / "PlotScope"
        # Store 版 WT 的 settings.json 在 Packages 下，unpackaged 版才在 Microsoft\Windows Terminal；
        # 不能只看后者目录是否存在，否则 Store 版会被误判成“未安装”。
        if not self._get_wt_settings_paths() and shutil.which("wt.exe") is None:
            Utils.log("未检测到 Windows Terminal，跳过 fragment（$PROFILE 已覆盖 WT 标签页）")
            return None
        base.mkdir(parents=True, exist_ok=True)
        frag = base / "fragment.json"
        guid = "{3a6f2d4c-9b1e-5c7a-8d2f-0e4b6c8a1d3f}"
        env_ps1 = self.root / "env.ps1"
        profile = {
            "guid": guid,
            "name": "PlotScope Dev",
            "commandline": f'powershell.exe -NoLogo -NoExit -Command ". {self._quote_ps(str(env_ps1))}"',
            "startingDirectory": str(REPO.root),
        }
        logo = REPO.logo
        if logo.is_file():  # 无图标资源就不写该键，别留 icon:null
            profile["icon"] = str(logo)
        frag.write_text(json.dumps({"profiles": [profile]}, ensure_ascii=False, indent=2), encoding="utf-8")
        Utils.log(f"Windows Terminal fragment：{frag}")
        self.mount_wt_default(guid)
        return str(frag)

    # ---------- guarded_block：shell 启动文件 ----------

    def build_marker_block(self, posix: bool) -> str:
        """标记块内用实际 PS_DEPS_ROOT 展开（根路径可覆盖原则，不硬编码 HOME）。"""
        if posix:
            f = self.root / "env.sh"
            return f'{Entrypoints.MARK_BEGIN}\n[ -f "{f}" ] && . "{f}"\n{Entrypoints.MARK_END}\n'
        f = self.root / "env.ps1"
        return f'{Entrypoints.MARK_BEGIN}\nif (Test-Path "{f}") {{ . "{f}" }}\n{Entrypoints.MARK_END}\n'

    @staticmethod
    def _get_powershell_profiles() -> list[Path]:
        """Windows PowerShell 与 pwsh 的 $PROFILE。不能只读进程里的 PROFILE：
        ps-setup 常由 cmd / 薄壳拉起，那里没有 PROFILE 变量。"""
        found: list[Path] = []
        if os.environ.get("PROFILE"):
            found.append(Path(os.environ["PROFILE"]))
        for exe in ("powershell.exe", "pwsh.exe"):
            path = shutil.which(exe)
            if not path:
                continue
            out = Utils.capture_output([path, "-NoProfile", "-Command", "$PROFILE"])
            if out:
                found.append(Path(out))
        if PLATFORM.is_windows and not found:
            # 兜底：Windows PowerShell 5.1 的固定位置（OneDrive 文档目录除外）。
            found.append(Path.home() / "Documents" / "WindowsPowerShell" / "Microsoft.PowerShell_profile.ps1")
        seen: set[str] = set()
        out_list: list[Path] = []
        for f in found:
            key = str(f).lower()
            if key not in seen:
                seen.add(key)
                out_list.append(f)
        return out_list

    def mount_profile(self, posix: bool | None = None) -> list[str]:
        """往 shell 启动文件追加标记块（Linux .bashrc / Windows $PROFILE），重复调用不会叠加。
        只追加、可卸载，不覆盖用户已有配置。"""
        posix = (not PLATFORM.is_windows) if posix is None else posix
        if posix:
            targets = [Path.home() / ".bashrc"]
            block = self.build_marker_block(True)
            begin = Entrypoints.MARK_BEGIN
        else:
            targets = self._get_powershell_profiles()
            block = self.build_marker_block(False)
            begin = "# >>> ps-setup env >>>"
        done = []
        for f in targets:
            f.parent.mkdir(parents=True, exist_ok=True)
            text = f.read_text(encoding="utf-8", errors="ignore") if f.is_file() else ""
            if begin in text:
                Utils.log(f"标记块已存在，跳过：{f}")
                done.append(str(f))
                continue
            self._write_user_config(f, (text + "\n" + block) if text else block)
            Utils.log(f"已写入 {f}")
            done.append(str(f))
        return done

    # ---------- merge_json：WT defaultProfile / VSCode 用户设置 ----------

    def mount_wt_default(self, guid: str) -> None:
        """把 WT 的 defaultProfile 指到 PlotScope Dev，新开窗口直接进已备好环境的终端。
        只改这一个键，保留用户其它配置；解析失败就跳过，不覆盖整个 settings.json。"""
        for f in self._get_wt_settings_paths():
            try:
                text = f.read_text(encoding="utf-8")
            except OSError as e:
                Utils.log(f"读 {f} 失败（{e}），跳过 WT 默认终端")
                continue
            m = re.search(r'"defaultProfile"\s*:\s*"([^"]+)"', text)
            if m:
                current = m.group(1)
                if current.lower() == guid.lower():
                    Utils.log(f"WT 默认终端已是 PlotScope Dev：{f}")
                else:
                    Utils.log(f"WT 已有默认终端（{current}），保留用户选择；可在设置里手动选 PlotScope Dev")
                continue
            new, n = re.subn(r"\{", '{\n    "defaultProfile": "' + guid + '",', text, count=1)
            if n != 1:
                Utils.log(f"{f} 未找到可替换的 defaultProfile，跳过")
                continue
            try:
                self._write_user_config(f, new, validate=lambda t: self._validate_wt_settings(t, guid))
            except (OSError, RuntimeError) as e:
                Utils.log(f"写 {f} 失败（{e}），跳过 WT 默认终端，可在设置里手动选 PlotScope Dev")
                continue
            Utils.log(f"WT 新窗口默认进入 PlotScope Dev：{f}")

    @staticmethod
    def _get_vscode_user_settings() -> Path:
        """VSCode 用户级 settings.json。写这里而不是仓库 .vscode/settings.json：
        后者是受版本控制的团队配置，不能塞进本机绝对路径和临时环境变量。"""
        if PLATFORM.is_windows:
            return Path(os.environ.get("APPDATA", "")) / "Code" / "User" / "settings.json"
        return Path.home() / ".config" / "Code" / "User" / "settings.json"

    def mount_vscode(self) -> str:
        """在 VSCode 用户设置里注册一个默认终端 profile，打开终端即加载 env.ps1。

        只改受管键，幂等；不碰仓库里的 .vscode/settings.json。CMake Tools 由用户在
        已备好环境的终端里启动，或直接用终端跑 cmake；不再往用户设置里灌 MSVC
        全量环境，避免影响其它工作区。
        """
        f = self._get_vscode_user_settings()
        profile_key = (
            "terminal.integrated.profiles.windows" if PLATFORM.is_windows else "terminal.integrated.profiles.linux"
        )
        default_key = (
            "terminal.integrated.defaultProfile.windows"
            if PLATFORM.is_windows
            else "terminal.integrated.defaultProfile.linux"
        )
        if PLATFORM.is_windows:
            # 用实际环境根，兼容 PS_DEPS_ROOT 自定义；单引号字面量避免路径注入。
            env_ps1 = self.root / "env.ps1"
            command = f"$p = {self._quote_ps(str(env_ps1))}; if (Test-Path $p) {{ . $p }}"
            profile = {"path": "powershell.exe", "args": ["-NoLogo", "-NoExit", "-Command", command]}
        else:
            profile = {"path": "bash", "args": ["-l"]}
        cur: dict = {}
        if f.is_file():
            try:
                cur = json.loads(f.read_text(encoding="utf-8"))
                if not isinstance(cur, dict):
                    raise ValueError("顶层非对象")
            except (OSError, ValueError) as e:
                Utils.log(f"{f} 解析失败（{e}），跳过 VSCode 终端注册，请手动加 profile: PlotScope Dev")
                return str(f)
        profiles = cur.get(profile_key)
        if not isinstance(profiles, dict):
            profiles = {}
        profiles["PlotScope Dev"] = profile
        cur[profile_key] = profiles
        if not cur.get(default_key):
            cur[default_key] = "PlotScope Dev"
        f.parent.mkdir(parents=True, exist_ok=True)
        text = json.dumps(cur, ensure_ascii=False, indent=2) + "\n"
        if not f.is_file() or f.read_text(encoding="utf-8") != text:
            self._write_user_config(f, text, validate=lambda t: json.loads(t))
            Utils.log(f"VSCode 默认终端已注册：{f}")
        else:
            Utils.log(f"VSCode 配置已就位，跳过：{f}")
        return str(f)

    # ---------- 一处写全 ----------

    def mount_all(self) -> None:
        """挂载各入口（shell 启动文件 / WT / .vscode），并生成对应平台的 env 文件。"""
        self.write_env_all()
        self.mount_profile()
        self.mount_wt_fragment()
        self.mount_vscode()
        Utils.log("挂载完成。新开终端 / VSCode 重开仓库即生效")


# ---------- 入口 ----------

# ---------- 只读导出口径：给 CI / 打包取确切版本 ----------


@dataclass(frozen=True)
class CliContext:
    """子命令的公共上下文：已经读好的清单 + 环境根。"""

    m: DepsManifest
    root: Path


class Cli:
    """命令行：参数解析、子命令派发、退出码。"""

    # 每个子命令只做“取上下文 → 调下层 → 收结果”，不实现安装或写文件逻辑。

    @staticmethod
    def cmd_check(ctx: CliContext, args: argparse.Namespace, names: list[str]) -> int:
        if len(names) > 1:
            raise RuntimeError(f"check 只接受一个组件名，实际给了 {' '.join(names)}")
        director = Director(ctx.m, ctx.root)
        rows, ok = director.check(only=names[0] if names else None)
        if args.json:
            print(json.dumps({"ok": ok, "ps_deps_root": str(ctx.root), "tools": rows}, ensure_ascii=False, indent=2))
        else:
            print(director.render_detail(rows))
        return 0 if ok else 1

    @staticmethod
    def cmd_prepare(ctx: CliContext, args: argparse.Namespace, names: list[str]) -> int:
        # JSON 走 stdout 或 --out 文件；日志（含子进程输出）让到 stderr，两边不串。
        with Utils.log_to(sys.stderr):
            rep = Director(ctx.m, ctx.root).prepare(
                cc=args.cc or None,
                allow_install=not args.no_install,
                qt_from_cli=bool(args.qt_dir),
            )
            text = json.dumps(rep, ensure_ascii=False, indent=2)
            if args.out:
                Path(args.out).parent.mkdir(parents=True, exist_ok=True)
                Path(args.out).write_text(text + "\n", encoding="utf-8")
                Utils.log(f"门禁结论：{args.out}")
            else:
                print(text)
                sys.stdout.flush()
        return 0 if rep["ok"] else 1

    @staticmethod
    def cmd_update(ctx: CliContext | None, args: argparse.Namespace, names: list[str]) -> int:
        """update 只读清单：不碰 PS_DEPS_ROOT、不改 env，stdout 必须是纯数据。"""
        if args.update_hashes:
            return DepsManifest.update_hashes(names, write=bool(args.write))
        vals = DepsManifest.get_exact_versions()
        if args.json:
            print(json.dumps(vals, ensure_ascii=False, indent=2))
        else:
            print(f"{'tool':<11}版本")
            for k, v in vals.items():
                print(f"{k:<11}{v}")
        return 0

    @staticmethod
    def cmd_repair(ctx: CliContext, args: argparse.Namespace, names: list[str]) -> int:
        gen = ShellShims(ctx.m)
        if args.check:
            bad = gen.verify_shells(None)
            if bad:
                print("薄壳与清单不一致：" + "、".join(bad) + "；跑 setup repair 重新生成", file=sys.stderr)
                return 1
            Utils.log("薄壳与清单一致")
            return 0
        return 0 if Director(ctx.m, ctx.root).repair() == 0 else 1

    @staticmethod
    def cmd_uninstall(ctx: CliContext, args: argparse.Namespace, names: list[str]) -> int:
        if not names:
            raise RuntimeError("用法：uninstall <name|all>（可选：python/cmake/ninja/ccache/rust/qt/all）")
        if args.dry_run:
            picks = Director.install_order if names == ["all"] else names
            for n in picks:
                Utils.log(f"将卸载 {n}（受管目录：{ctx.root}/toolchain/{n}）")
            Utils.log("dry-run：未改动任何文件")
            return 0
        return Director(ctx.m, ctx.root).run_uninstall(names, force=args.force)

    @staticmethod
    def cmd_install(ctx: CliContext, args: argparse.Namespace, names: list[str]) -> int:
        director = Director(ctx.m, ctx.root)
        only = list(args.only or [])
        if only and names != ["python"]:
            raise RuntimeError("--only 只用于 install python（只补 requirements 里指定的包）")
        if args.dry_run:
            targets = names or ["git", *Director.install_order]
            for n in targets:
                Utils.log(f"将安装 {n}（当前 {director.tools[n].detect_version() or '缺'}）")
            if only:
                Utils.log(f"只补 pip 包：{'、'.join(only)}")
            Utils.log("dry-run：未改动任何文件")
            return 0
        return 0 if director.run_install(names, skip_system=args.skip_system, only=only) == 0 else 1

    # 动词清单与顺序：build_parser 的 help 列表、psc 一级命令都从这里取。
    VERBS = ("install", "uninstall", "check", "repair", "update", "prepare")
    INTERNAL_VERBS = ("prepare",)

    @staticmethod
    def _parser_base():
        """顶层 ``setup`` parser 与其子命令的环境开关容器。

        三个环境路径开关两边都认（`setup --root X install qt` 与
        `setup install qt --root X` 等价），子命令侧的缺省用 SUPPRESS，
        避免把全局侧已解析到的值冲掉。
        """
        # git 式：全局开关在子命令前，子命令自己的开关在子命令后。
        ap = argparse.ArgumentParser(
            prog="setup",
            description="开发环境守卫：install 装 / uninstall 卸 / check 体检 / repair 修接线 / update 版本清单",
            epilog="prepare 是 configure 门禁，手工也能跑；用 --help-all 看清单。",
        )
        ap.add_argument("--version", action="version", version=f"setup {DepsManifest.get_app_version()}")
        ap.add_argument("--help-all", action="store_true", help="列出 help 里不显示的内部接口")
        env_flags = (
            ("--root", "环境根；缺省按 $PS_DEPS_ROOT 或 ~/.ps-deps（门禁会把 -DPS_DEPS_ROOT 的值传进来）"),
            ("--qt-dir", "Qt 前缀（等价 -DPS_QT_DIR：命令行给出的前缀按 cache 处理，不被自动发现覆盖）"),
            ("--ccache-dir", "ccache 缓存目录（等价 -DCCACHE_DIR；缺省 $PS_DEPS_ROOT/caches/ccache）"),
        )
        common = argparse.ArgumentParser(add_help=False)
        for flag, text in env_flags:
            ap.add_argument(flag, default="", help=text)
            common.add_argument(flag, default=argparse.SUPPRESS, help=text)
        sub = ap.add_subparsers(dest="command", metavar="<命令>", title="子命令")
        return ap, sub, common

    @staticmethod
    def add_verb_parser(sub, common, verb: str) -> argparse.ArgumentParser:
        """注册一个动词的参数 —— 动词参数的唯一定义处，setup 与 psc 共用同一份。"""
        hidden = argparse.SUPPRESS

        if verb == "install":
            p = sub.add_parser("install", parents=[common], help="装组件（不给组件就全量）")
            p.add_argument(
                "names",
                nargs="*",
                metavar="组件",
                help="cmake / ninja / ccache / python / rust / qt / msvc / git / actionlint / prettier",
            )
            p.add_argument("--dry-run", action="store_true", help="只列出将做什么，不改磁盘")
            p.add_argument(
                "--only",
                nargs="+",
                default=[],
                metavar="包",
                help="配 python 用：只补 requirements 里这几项（版本仍取 requirements）",
            )
            p.add_argument("--skip-system", action="store_true", help=hidden)
        elif verb == "uninstall":
            p = sub.add_parser("uninstall", parents=[common], help="卸组件（all=全部）")
            p.add_argument("names", nargs="+", metavar="组件", help="组件名；all=全部")
            p.add_argument("--dry-run", action="store_true", help="只列出将做什么，不改磁盘")
            p.add_argument("--force", action="store_true", help="跳过确认")
        elif verb == "check":
            p = sub.add_parser("check", parents=[common], help="体检：实测 / 要求 / 来源 / 落点 / 修法")
            p.add_argument("names", nargs="*", metavar="组件", help="只查某一样时给组件名；不给=全查")
            p.add_argument("--json", action="store_true", help="机器可读输出")
        elif verb == "repair":
            p = sub.add_parser("repair", parents=[common], help="修接线：env 文件 / 薄壳 / git hooks / 终端入口")
            p.add_argument("--check", action="store_true", help=hidden)
        elif verb == "update":
            p = sub.add_parser(
                "update", parents=[common], help="版本清单：列版本；--update-hashes [--write] 回写 sha256"
            )
            p.add_argument("names", nargs="*", metavar="组件")
            p.add_argument("--json", action="store_true", help="机器可读输出")
            p.add_argument("--update-hashes", action="store_true", help="重算 artifacts 的 sha256（默认只报差异）")
            p.add_argument("--write", action="store_true", help="与 --update-hashes 配合：确认后写回 toolchain.json")
        elif verb == "prepare":
            p = sub.add_parser("prepare", parents=[common], help=hidden)
            p.add_argument("--cc", default="", help=hidden)
            p.add_argument("--out", default="", help=hidden)
            p.add_argument("--no-install", action="store_true", help=hidden)
        else:
            raise KeyError(f"未定义的 setup 动词：{verb}")
        return p

    @staticmethod
    def build_parser() -> argparse.ArgumentParser:
        ap, sub, common = Cli._parser_base()
        for verb in Cli.VERBS:
            Cli.add_verb_parser(sub, common, verb)
        # argparse 对子命令不认 SUPPRESS（会原样打出 ==SUPPRESS==），直接把内部接口从清单里摘掉
        sub._choices_actions = [a for a in sub._choices_actions if a.dest not in Cli.INTERNAL_VERBS]
        return ap

    @staticmethod
    def subparser(verb: str) -> argparse.ArgumentParser:
        """单个动词的完整 parser（含全局环境开关），给 psc 的一级命令渲染 help 与校验参数用。"""
        _, sub, common = Cli._parser_base()
        return Cli.add_verb_parser(sub, common, verb)

    @staticmethod
    def render_all_commands() -> str:
        """--help-all：把用户命令与内部接口一起列出（返回文本，由 main 打印）。"""
        lines = [
            "用户命令：",
            "  install [组件…]       装组件；不给组件=全量（含 env / hooks / 自检 / 入口挂载）",
            "  uninstall [组件|all]  卸受管组件；不动系统工具与 env / 挂载",
            "  check [组件]          体检：实测 / 要求 / 来源 / 落点 / 修法",
            "  repair                修接线：env 文件 / 薄壳 / git hooks / 终端入口（--check 只比对薄壳）",
            "  update [组件…]        版本清单：列版本；--update-hashes [--write] 回写 sha256",
            "内部接口（configure 门禁，不在 --help 里显示）：",
            "  prepare               configure 一次算完（--cc / --out / --no-install）",
        ]
        return "\n".join(lines)

    @staticmethod
    def get_error_hint(msg: str) -> str:
        """按错误类别给下一步动作；匹配不上就不加戏。"""
        hints = (
            ("缺版本清单", "检查仓库根 toolchain.json 是否被删或未检出"),
            ("sha256 不符", "包内容与清单不符：先确认镜像是否被替换；自己升级过版本就加 --write 重建哈希"),
            ("下载失败", "所有镜像与直连都不可用：检查网络/代理，或按提示手动下载后重跑"),
            ("另一个 ps-setup", "等它结束；确认无进程后删 <root>/.ps-setup.lock"),
        )
        for key, hint in hints:
            if key in msg:
                return hint
        return ""

    @staticmethod
    def main(argv: list[str] | None = None) -> int:
        parser = Cli.build_parser()
        args = parser.parse_args(argv)
        if args.help_all:
            print(Cli.render_all_commands())
            return 0
        if not args.command:
            # 没有子命令就只打 help，不替用户默认跑 check：git 式命令不做隐式动作。
            parser.print_help()
            return 2

        cmd = args.command
        names = list(getattr(args, "names", []))  # prepare / repair 没有位置参数

        if cmd == "update":
            return Cli.cmd_update(None, args, names)

        root = Path(args.root).expanduser() if args.root else EnvPathLayout.get_default_root()
        # -D 的下沉：命令行给出的值优先于环境变量，这里先落进本进程环境，
        # 后面的 EnvPathLayout / QtTool 就按"用户显式指定"处理，不用各写一套分支。
        if args.ccache_dir:
            os.environ["CCACHE_DIR"] = str(Path(args.ccache_dir).expanduser())
        if args.qt_dir:
            os.environ["PS_QT_DIR"] = str(Path(args.qt_dir).expanduser())
        Utils.prepend_path(EnvPathLayout(root).get_bin_dirs())  # 受管 bin 目录入进程 PATH，命令一律按名字解析
        try:
            m = DepsManifest()  # 第一次真正读清单；缺/坏清单在这里就变成一句话，不是裸栈
        except RuntimeError as e:
            print(f"[ps-setup] {e}", file=sys.stderr)
            return 1
        # --json / prepare 的输出必须纯净（供门禁/CI 消费），日志一律让路。
        json_out = getattr(args, "json", False)  # install/uninstall/repair 的子命令没有这个开关
        if not ((json_out and cmd in ("check", "update", "prepare")) or cmd == "prepare"):
            Utils.log(f"工具链版本：{m.source}")

        handler = COMMANDS.get(cmd)
        if handler is None:  # 上面的 update 分支已校验过，这里只是兜底
            raise RuntimeError(f"未知子命令 {cmd}")
        try:
            return handler(CliContext(m, root), args, names)
        except Exception as e:
            # 不只 RuntimeError：解压损坏包会抛 zipfile.BadZipFile、落盘失败抛 OSError，
            # 这些逃到顶层就是裸 traceback。统一成一行 [ps-setup]；KeyboardInterrupt 不受影响
            # （BaseException 不经过这里）。PS_SETUP_DEBUG=1 时仍重抛，保留完整栈供排查。
            print(f"[ps-setup] {type(e).__name__}: {e}", file=sys.stderr)
            hint = Cli.get_error_hint(str(e))
            if hint:
                print(f"[ps-setup] 下一步：{hint}", file=sys.stderr)
            if os.environ.get("PS_SETUP_DEBUG"):
                raise
            return 1


# 一个子命令一个函数，main 只做参数解析与分发。
COMMANDS = {
    "check": Cli.cmd_check,
    "repair": Cli.cmd_repair,
    "prepare": Cli.cmd_prepare,
    "install": Cli.cmd_install,
    "uninstall": Cli.cmd_uninstall,
}


if __name__ == "__main__":
    sys.exit(Cli.main())
