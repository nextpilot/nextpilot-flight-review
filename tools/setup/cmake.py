"""cmake：构建系统二进制，受管安装到 <root>/bin。"""

from __future__ import annotations

import sys
from pathlib import Path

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
    stage = "build"
    category = "build"

    def detect_version(self, root: Path | None = None) -> str | None:
        """受管 bin/venv 已在 PATH 最前，find_command 命中即受管版本；否则扫本机落点（VS 自带 CMake）。"""
        which, _ = self.find_executable()
        return proc.parse_version_output([which, "--version"], r"cmake version (\S+)") if which else None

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
        m = self.m
        expr = m.get_tool_version("cmake")
        want = DepsManifest.split_expr(expr)[1]
        cmake_link = self.bin / f"cmake{self.exe}"

        if cmake_link.is_file() or cmake_link.is_symlink():
            return  # 幂等
        vcm = self.detect_version(self.root)
        if vcm and DepsManifest.is_version_match(vcm, expr):
            return  # 受管/系统已达标
        # 版本只由清单给；pip 渠道归 python 组件，这里只决定装不装、装完怎么落盘。
        pkg = f"cmake=={want}"  # 清单写确切版本：pip 就装这一版，避免「当下最新」漂移
        PythonTool(self.m, self.root).install_package(pkg)
        env.prepend_path(env.get_bin_dirs(self.root))
        src = find_command("cmake")
        if not src:
            raise RuntimeError("cmake 装完却找不到可执行文件")
        PLATFORM.make_executable_link(Path(src), cmake_link)
        log.info(f"cmake 由 pip 装入 venv：{cmake_link}（{self.detect_version(self.root)}）")

    def uninstall(self) -> None:
        self._remove([self.bin / f"cmake{self.exe}"])
        PythonTool(self.m, self.root).uninstall_package("cmake")


if __name__ == "__main__":
    raise SystemExit(CmakeTool.main())
