"""qt：Qt SDK 前缀的扫描与 aqt 安装，申报 PS_QT_DIR。"""

from __future__ import annotations

import argparse
import os
import re
import shutil
import sys
from pathlib import Path
from typing import Any

# tools/ 进 sys.path：脚本方式直跑与 psc 按包名加载都能 import 底座。
if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from runtime import env, log, proc  # noqa: E402
from runtime.env import PLATFORM, find_command  # noqa: E402
from runtime.toolchain import (  # noqa: E402
    DepsManifest,
    DownloadSources,
    ToolBase,  # noqa: E402
)

from setup.msvc import MsvcTool  # noqa: E402
from setup.python import PythonTool  # noqa: E402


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
    stage = "sdk"
    category = "sdk"
    #: Qt 前缀可以由命令行显式给出（等价 -DPS_QT_DIR），门面据此加开关；来源标 cache。
    cli_flags = (("--qt-dir", "Qt 前缀（等价 -DPS_QT_DIR：命令行给出的前缀按 cache 处理）", "PS_QT_DIR"),)
    prepare_key = "qt"
    prepare_default = {"ok": False, "path": "", "actual": "缺", "source": "none", "abi": ""}
    prepare_gate = True
    #: Qt 是 SDK 前缀（含 lib/cmake/Qt6），不是可执行目录，扫到的路径不进 PATH。
    scan_on_path = False

    def get_qt_dir(self) -> Path | None:
        """abi 只喂 aqt（6.8 起 linux_gcc_64），落盘目录名未必跟随，
        按「版本目录下含 Qt6Config.cmake 的子目录」扫描，对命名漂移免疫。

        Qt 只有受管安装这一个来源（<PS_DEPS_ROOT>/toolchain/qt）。仓库内不再放
        第二份「免安装兜底」：那种目录由人工投放，本组件既不装也不卸，版本与
        toolchain.json 的门禁脱钩，且放在 build/ 下会被 `rm -rf build` 一并删掉。"""
        ver = self.m.get_pinned_version("qt")
        vdir = self.home / ver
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
                "先装编译器：psc install msvc"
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
        m = self.m
        qver = m.get_pinned_version("qt")
        host = PLATFORM.name
        abi = self.get_abi_name()
        if host == "windows" and not abi.startswith("win"):
            raise RuntimeError(f"qt.abi={abi} 不是 Windows 的 aqt arch 名（可用 PS_QT_ABI 覆盖，如 win64_msvc2022_64）")
        archives = m.get_tool_field("qt", "archives", default=["qtbase", "qtsvg", "qttools", "icu"])
        if existing := self.get_qt_dir():
            log.info(f"Qt {qver} 已存在：{existing}")
            return
        if not find_command("aqt"):
            # aqtinstall 的版本在 requirements，装它归 python 组件；装完仍缺才算失败。
            PythonTool(self.m, self.root).install_packages(["aqtinstall"])
            env.prepend_path(env.get_bin_dirs(self.root))
            if not find_command("aqt"):
                raise RuntimeError("缺 aqt：先跑 install python（venv 里装 aqtinstall）")

        qt_root = self.home
        qt_root.mkdir(parents=True, exist_ok=True)
        qt_src = m.get_sources("qt")
        for base in [*qt_src.get("mirrors", []), qt_src.get("official", ""), ""]:
            log.info(f"尝试 Qt 源：{base or '官方'}")
            cmd = ["aqt", "install-qt", host, "desktop", qver, abi, "-O", str(qt_root)]
            # aqt 的 --archives 是 nargs='*'，重复传 flag 只保留最后一个（实测只装 icu）。
            # 必须一次性把所有归档名跟在同一个 --archives 后面。
            cmd += ["--archives", *archives]
            if base:
                cmd += ["--base", base]
            r = proc.run(cmd, budget="install")
            # 成功条件：退出码 0 且 Qt6Config.cmake 已落盘；aqt 可能中断后仍返回 0。
            if r.returncode == 0 and self.get_qt_dir():
                break
            log.info(f"该源不可用或安装不完整（exit={r.returncode}），清理残留后换下一个")
            shutil.rmtree(qt_root / qver, ignore_errors=True)
        else:
            raise RuntimeError("Qt 下载失败（检查网络与 aqt 源）")
        installed_dir = self.get_qt_dir()
        if not installed_dir:
            raise RuntimeError(f"Qt 安装后仍找不到 {qver}/{abi}")
        log.info(f"Qt 已安装：{installed_dir}")

    def uninstall(self) -> None:
        ver = self.m.get_pinned_version("qt")
        self._remove([self.home / ver])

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
                log.info(f"忽略 {len(scanned) - len(kept)} 份非 MSVC 构建的 Qt（与 MSVC 编译器 ABI 不配套）")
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

    def check(self) -> dict:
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

    def get_env_entries(self, row: dict | None = None) -> dict[str, str]:
        """Qt 前缀进 PS_QT_DIR；前缀目录本身不改别的变量（追加项走 get_env_prepend）。"""
        path = (row or self.resolve())["path"]
        return {"PS_QT_DIR": path} if path else {}

    def get_env_prepend(self, row: dict | None = None) -> dict[str, list[str]]:
        """前缀进 CMAKE_PREFIX_PATH（非 Windows 再把 lib 前置到 LD_LIBRARY_PATH）。

        只给片段、不带用户原来的值：生成物里写成 `<片段>${VAR:+:$VAR}`，不固化旧值。
        """
        path = (row or self.resolve())["path"]
        if not path:
            return {}
        prepend = {"CMAKE_PREFIX_PATH": [path]}
        if not PLATFORM.is_windows:
            prepend["LD_LIBRARY_PATH"] = [str(Path(path) / "lib")]
        return prepend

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

    def prepare(self, row: dict, args: argparse.Namespace, messages: list[str], warnings: list[str]) -> dict:
        """configure 期的 Qt 结论交给本类回答：门面只负责把它放进 JSON 的同名键里。"""
        return self.get_prepare_entry(row, getattr(args, "cc", "") or None, bool(getattr(args, "qt_dir", "")), warnings)

    def install_hint(self) -> str:
        return "psc install qt   # 或 cmake -DPS_QT_DIR=<Qt 前缀（含 lib/cmake/Qt6）>"


if __name__ == "__main__":
    raise SystemExit(QtTool.main())
