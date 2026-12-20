"""apt：Linux 系统包的补装入口，源与包清单在本文件声明。"""

from __future__ import annotations

import sys
from pathlib import Path

# tools/ 进 sys.path：脚本方式直跑与 psc 按包名加载都能 import 底座。
if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from runtime import log, proc  # noqa: E402
from runtime.env import PLATFORM, find_command  # noqa: E402
from runtime.toolchain import (  # noqa: E402
    DownloadSources,  # noqa: E402
    ToolBase,  # noqa: E402
)


class AptTool(ToolBase):
    """apt 包管理器（Linux）：声明 apt 源与包清单，缺了就补装。

    download_sources 只给 sources 汇总提供 apt 源默认值；本类排在 ``system`` 阶段
    （最先装），但不体检（category 留空）——系统包缺没缺由各组件自己的提示与 check 红项
    暴露，本类只负责"缺了就装"这一个动作。
    """

    name = "apt"
    stage = "system"  # 系统包最先：受管组件缺的系统依赖都在这一层兜

    def is_applicable(self) -> bool:
        """Windows 没有 apt：不参与安装表，也不体检。"""
        return not PLATFORM.is_windows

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
            r = proc.run(["dpkg-query", "-W", "-f=${Status}", pkg], capture_output=True, text=True)
            if "install ok installed" not in r.stdout:
                missing.append(pkg)
        if not missing:
            log.info("系统 apt 依赖齐备")
            return
        if not find_command("sudo") or proc.run(["sudo", "-n", "true"]).returncode != 0:
            raise RuntimeError(f"缺系统依赖 {missing}，先执行：sudo apt-get install -y {' '.join(missing)}")
        # 裸机的 apt 索引可能为空/过期，直接 install 会报 Unable to locate package。
        # 先 update 刷新索引，再装；update 失败也照常往下走，让 install 的错误信息给出指引。
        log.info("apt 更新索引：apt-get update")
        proc.run(["sudo", "-n", "env", "DEBIAN_FRONTEND=noninteractive", "apt-get", "update", "-qq"])
        log.info(f"apt 安装：{' '.join(missing)}")
        r = proc.run(
            ["sudo", "-n", "env", "DEBIAN_FRONTEND=noninteractive", "apt-get", "install", "-y", "-qq", *missing]
        )
        if r.returncode != 0:
            raise RuntimeError("apt 安装失败，按上方提示手动补齐")


if __name__ == "__main__":
    raise SystemExit(AptTool.main())
