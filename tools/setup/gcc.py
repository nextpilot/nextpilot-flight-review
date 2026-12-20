"""gcc：Linux 编译器只做探测与指引，永不代装（系统组件）。"""

from __future__ import annotations

import sys
from pathlib import Path

# tools/ 进 sys.path：脚本方式直跑与 psc 按包名加载都能 import 底座。
if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from runtime import proc  # noqa: E402
from runtime.env import PLATFORM  # noqa: E402
from runtime.toolchain import (  # noqa: E402
    DownloadSources,  # noqa: E402
    ToolBase,  # noqa: E402
)


class GccTool(ToolBase):
    name = "gcc"
    download_sources = DownloadSources(urls={})  # 系统组件，apt 源见 AptTool
    category = "compiler"  # stage 留空：系统自带，不进自动安装表

    def is_applicable(self) -> bool:
        """Windows 没有 gcc：这条永远红会把整体体检判死（MSVC 由 CMake 的
        project() 编译探测兜底），因此该平台不显示、不参与 ok 判定。"""
        return not PLATFORM.is_windows

    def detect_version(self, root: Path | None = None) -> str | None:
        which, _ = self.find_executable()
        return proc.capture_output([which, "-dumpversion"]) if which else None

    def install(self) -> None:
        raise RuntimeError("gcc 属系统组件（不进受管目录）：sudo apt-get install -y build-essential")

    def uninstall(self) -> None:
        raise RuntimeError("gcc 属系统组件，uninstall 不碰系统（红线）")

    def install_hint(self) -> str:
        return "sudo apt-get install -y build-essential   # gcc 归系统包，内核不代装"


if __name__ == "__main__":
    raise SystemExit(GccTool.main())
