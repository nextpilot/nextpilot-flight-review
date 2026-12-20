"""psc 一级命令：打包 —— 脚本是唯一真源，psc 只是同一份脚本的入口。

``tools/pack`` 下的脚本各自可直跑（CI 与本地都这么用），``psc pack`` 只做路由：
把目标映射到脚本、按脚本 usage 摆好参数，子进程统一走 ``runtime.proc``。脚本行为
不在这里复制一份，改打包逻辑只改脚本。
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

# tools/ 进 sys.path：命令模板在 runtime 底座里，脚本方式直跑也能 import。
if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from runtime import proc  # noqa: E402
from runtime.command import Command  # noqa: E402
from runtime.env import get_platform  # noqa: E402

#: 目标 → 脚本名。Windows 走 PowerShell，其余走 bash（脚本自己校验宿主平台）。
SCRIPTS = {
    "linux": "pack-linux.sh",
    "deb": "pack-deb.sh",
    "appimage": "pack-appimage.sh",
    "macos": "pack-macos.sh",
    "windows": "pack-windows.ps1",
}

#: 接受第三个位置参数（Qt 目录）的目标。
QT_TARGETS = frozenset({"appimage", "macos"})


def get_default_target() -> str:
    """当前平台对应的目标：Windows 出 NSIS，macOS 出 dmg，其余按 Linux 便携包。"""
    platform = get_platform()
    if platform == "windows":
        return "windows"
    if platform == "darwin":
        return "macos"
    return "linux"


class Pack(Command):
    """``psc pack``：按目标调 ``tools/pack`` 下对应的打包脚本。"""

    name = "pack"
    summary = "打包（linux / deb / appimage / macos / windows）"

    def configure(self, parser: argparse.ArgumentParser) -> None:
        parser.add_argument(
            "--target",
            choices=tuple(SCRIPTS),
            default=get_default_target(),
            help="打包目标，默认当前平台",
        )
        parser.add_argument("--build-dir", default="", help="构建目录，默认 <repo>/build")
        parser.add_argument("--out-dir", default="", help="输出目录，默认 <repo>/dist")
        parser.add_argument("--qt-dir", default="", help="Qt 目录（appimage / macos / windows 用）")

    def run(self, argv: list[str], repo_root: Path) -> int:
        args = self.parser().parse_args(argv)
        script = Path(repo_root) / "tools" / "pack" / SCRIPTS[args.target]
        return proc.run(self._command(args, script), root=repo_root).returncode

    @staticmethod
    def _command(args: argparse.Namespace, script: Path) -> list[str]:
        """按各脚本自己的用法摆参数：bash 走位置参数，PowerShell 走具名参数。"""
        if args.target == "windows":
            cmd = ["powershell", "-ExecutionPolicy", "Bypass", "-File", str(script)]
            for flag, value in (("-BuildDir", args.build_dir), ("-OutDir", args.out_dir), ("-QtDir", args.qt_dir)):
                if value:
                    cmd += [flag, value]
            return cmd
        positional = [args.build_dir, args.out_dir]
        if args.target in QT_TARGETS:
            positional.append(args.qt_dir)
        return ["bash", str(script), *positional]
