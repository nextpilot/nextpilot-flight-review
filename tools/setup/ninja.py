"""ninja：构建后端二进制，受管安装到 <root>/toolchain/ninja/bin。"""

from __future__ import annotations

import sys
from pathlib import Path

# tools/ 进 sys.path：脚本方式直跑与 psc 按包名加载都能 import 底座。
if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from runtime import log, proc  # noqa: E402
from runtime.env import PLATFORM  # noqa: E402
from runtime.toolchain import (  # noqa: E402
    DepsManifest,
    DownloadSources,
    ToolBase,  # noqa: E402
    fetch_artifact,  # noqa: E402
)

from setup.msvc import MsvcTool  # noqa: E402


class NinjaTool(ToolBase):
    name = "ninja"
    download_sources = DownloadSources(
        urls={"github": {"prefixes": ["https://gh-proxy.com/", "https://ghfast.top/", "https://ghproxy.net/"]}},
    )
    stage = "build"
    category = "build"

    def detect_version(self, root: Path | None = None) -> str | None:
        which, _ = self.find_executable()
        return proc.capture_output([which, "--version"]) if which else None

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
        m = self.m
        exe, _src = self.find_executable()
        if exe:
            v = proc.capture_output([exe, "--version"])
            if v and DepsManifest.is_version_match(v, m.get_tool_version("ninja")):
                log.info(f"ninja {v} 已就位（沿用本机安装）：{exe}")
                return
        if not PLATFORM.is_windows:
            raise RuntimeError("缺 ninja：sudo apt-get install -y ninja-build 后重跑")
        a = fetch_artifact(
            m,
            "ninja",
            into=self.home / "bin",
            sources=self.download_sources,
            os_name="windows",
            arch="x86_64",
            archive="zip",
            label="ninja",
        )
        ver = str(a["version"])
        PLATFORM.make_executable_link(self.home / "bin" / "ninja.exe", self.bin / f"ninja{self.exe}")
        log.info(f"ninja {ver} 已就位：{self.home / 'bin'}")

    def uninstall(self) -> None:
        self._remove([self.home, self.bin / "ninja.exe", self.bin / "ninja"])


if __name__ == "__main__":
    raise SystemExit(NinjaTool.main())
