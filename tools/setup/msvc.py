"""msvc：Windows MSVC 生成工具的发现与 winget 补装，Qt 的 ABI 依据它定。"""

from __future__ import annotations

import os
import sys
import tempfile
from pathlib import Path

# tools/ 进 sys.path：脚本方式直跑与 psc 按包名加载都能 import 底座。
if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from runtime import log, proc  # noqa: E402
from runtime.env import PLATFORM, find_command  # noqa: E402
from runtime.toolchain import (  # noqa: E402
    DepsManifest,
    DownloadSources,
    ToolBase,  # noqa: E402
)


def _dedup(parts: list[str]) -> list[str]:
    """目录列表去重：不区分大小写、保首次出现（Windows 路径大小写不敏感）。"""
    seen: set[str] = set()
    out: list[str] = []
    for p in parts:
        if not p:
            continue
        key = p.rstrip("\\/").lower()
        if key in seen:
            continue
        seen.add(key)
        out.append(p)
    return out


class MsvcTool(ToolBase):
    """Windows MSVC（VS 2022 / VS 2022 Build Tools）。

    Qt 的 aqt arch 必须匹配编译器 ABI，因此先定编译器，再定 Qt 包。
    无 VS 时用 winget 安装最小 C++ 生成工具。
    """

    name = "msvc"
    download_sources = DownloadSources(urls={})  # VS2015 起的 VC 工具集都是 14.x
    stage = "compiler"
    category = "compiler"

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
            out = proc.capture_output([str(vswhere), "-all", "-prerelease", "-property", "installationPath"]) or ""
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

    def check(self) -> dict:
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
        winget = find_command("winget")
        if not winget:
            raise RuntimeError(
                "缺 winget，无法自动装 MSVC；手工装 VS 2022 Build Tools（勾“使用 C++ 的桌面开发”）："
                "https://aka.ms/vs/17/release/vs_buildtools.exe"
            )
        log.info("winget 安装 VS 2022 Build Tools（MSVC + Windows SDK，约 1-2 GB，视网络 5-15 分钟）...")
        r = proc.run(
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
        log.info(f"MSVC {self.detect_version()} 已就位：{self.get_resolved_path()}")

    def get_env_entries(self, row: dict | None = None) -> dict[str, str]:
        """vcvars 设的编译变量（INCLUDE / LIB / …）；PATH 单独走 path_entries。"""
        return {k: v for k, v in self.get_vcvars_env().items() if k.lower() != "path"}

    def path_entries(self) -> list[Path]:
        """vcvars 的 PATH 拆分：这些目录必须前置，cl.exe / link.exe 才找得到。"""
        for key, value in self.get_vcvars_env().items():
            if key.lower() == "path":
                return [Path(d) for d in value.split(os.pathsep) if d]
        return []

    def env_pre_script(self) -> str:
        """cmd 版 env 只能靠 call vcvars 才拿到编译器环境（PowerShell 版直接写死变量）。"""
        vcvars = self.get_vcvars_path()
        return str(vcvars) if vcvars else ""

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
            # 编码必须用 cmd 的代码页（中文环境是 936/gbk）：Python 3.13 起已无 mbcs 别名，
            # 写成 mbcs 会抛 UnicodeError 被下面的 except 吞掉，编译器环境就静默变成空。
            codec = "gbk" if PLATFORM.is_windows else "utf-8"
            with tempfile.NamedTemporaryFile("w", suffix=".bat", delete=False, encoding=codec, errors="replace") as fh:
                fh.write("@echo off\n")
                fh.write(f'call "{vcvars}" >nul 2>&1\n')
                fh.write("if errorlevel 1 exit /b 1\n")
                fh.write("set\n")
                bat = fh.name
            try:
                r = proc.run(
                    [os.environ.get("ComSpec", "cmd.exe"), "/d", "/c", bat],
                    capture_output=True,
                    text=True,
                    codec=codec,
                    timeout=60,
                )
            finally:
                Path(bat).unlink(missing_ok=True)
        except (OSError, UnicodeError) as e:
            log.info(f"vcvars64 采集失败（{e}）：env 文件里将缺 MSVC 编译器变量")
            return {}
        if r.returncode != 0:
            detail = (r.stderr or r.stdout or "").strip().splitlines()
            log.info(
                f"vcvars64 采集失败（rc={r.returncode}）：{detail[0] if detail else '无输出'}；"
                "env 文件里将缺 MSVC 编译器变量"
            )
            return {}
        envs: dict[str, str] = {}
        for line in r.stdout.splitlines():
            if "=" not in line:
                continue
            k, v = line.split("=", 1)
            if k and not k.startswith("="):
                envs[k] = v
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
        envs = {k: v for k, v in envs.items() if k.upper() in keep}
        # vcvars 是在父进程环境上叠加：父进程若已 source 过本工具生成的 env 文件，
        # PATH/INCLUDE/LIB 会被再叠一遍，重复段越滚越多。逐键去重，保留首次出现。
        for key in list(envs):
            if key.upper() in ("PATH", "INCLUDE", "LIB", "LIBPATH"):
                envs[key] = os.pathsep.join(_dedup(envs[key].split(os.pathsep)))
        path_key = next((k for k in envs if k.lower() == "path"), "")
        if path_key:
            orig = [d for d in os.environ.get("PATH", "").split(os.pathsep) if d]
            parts = [d for d in envs[path_key].split(os.pathsep) if d]
            # vcvars 是在现有 PATH 前面插入自己的一组目录；尾部若是原始 PATH，
            # 就去掉，避免 env 文件里再抄一遍整条系统 PATH。
            if orig and len(parts) > len(orig):
                tail = [d.lower() for d in parts[-len(orig) :]]
                if tail == [d.lower() for d in orig]:
                    parts = parts[: -len(orig)]
            envs[path_key] = os.pathsep.join(parts)
        if path_key:
            return envs
        return {}


if __name__ == "__main__":
    raise SystemExit(MsvcTool.main())
