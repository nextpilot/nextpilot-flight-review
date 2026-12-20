"""prettier：Markdown / JSON 格式化器，装进受管 node_modules 并挂 <root>/bin。"""

from __future__ import annotations

import os
import sys
from pathlib import Path

# tools/ 进 sys.path：脚本方式直跑与 psc 按包名加载都能 import 底座。
if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from runtime import log, proc  # noqa: E402
from runtime.env import PLATFORM, find_command  # noqa: E402
from runtime.toolchain import (  # noqa: E402
    DepsManifest,  # noqa: E402
    ToolBase,  # noqa: E402
)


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
    stage = "build"
    category = "format"

    def detect_version(self, root: Path | None = None) -> str | None:
        which, _ = self.find_executable()
        if not which:
            return None
        return proc.capture_output([which, "--version"])

    def install(self) -> None:
        m = self.m
        ver = m.get_pinned_version("prettier")
        exe, _src = self.find_executable()
        if exe:
            v = self.detect_version()
            if v and DepsManifest.is_version_match(v, ver):
                log.info(f"prettier {v} 已就位（沿用本机安装）：{exe}")
                return
        npm = find_command("npm")
        if not npm:
            raise RuntimeError("prettier 是 npm 包：先装 Node.js 18+（自带 npm），再跑 psc install prettier")
        self.home.mkdir(parents=True, exist_ok=True)
        log.info(f"npm install prettier@{ver} → {self.home}")
        r = proc.run(
            [npm, "install", "--prefix", str(self.home), "--no-save", "--no-audit", "--no-fund", f"prettier@{ver}"],
            cwd=self.home,
            check=False,
        )
        if r.returncode != 0:
            raise RuntimeError(f"npm install prettier@{ver} 失败（rc={r.returncode}）：检查 npm 源与网络")
        entry = self.home / "node_modules" / "prettier" / "bin" / "prettier.cjs"
        if not entry.is_file():
            raise RuntimeError(f"npm 装完找不到 prettier 入口：{entry}")
        dst = self.bin / ("prettier.cmd" if PLATFORM.is_windows else "prettier")
        dst.parent.mkdir(parents=True, exist_ok=True)
        # npm 的 .bin 存根按自身原位置（node_modules/.bin）解析 `..`；直接复制进 bin/ 会指向
        # 不存在的 <root>/prettier（实际装在 toolchain/prettier）。自写存根用相对自身位置的
        # 正确相对路径，内容纯 ASCII，不引入安装路径的码页问题。
        rel = os.path.relpath(entry, self.bin)
        if PLATFORM.is_windows:
            dst.write_text(f'@ECHO off\nnode "%~dp0{rel}" %*\n', encoding="ascii")
        else:
            dst.write_text(f'#!/bin/sh\nexec node "$(dirname "$0")/{Path(rel).as_posix()}" "$@"\n', encoding="ascii")
            dst.chmod(0o755)
        log.info(f"prettier {self.detect_version() or ver} 已就位：{dst}")

    def uninstall(self) -> None:
        self._remove([self.home, self.bin / ("prettier.cmd" if PLATFORM.is_windows else "prettier")])


if __name__ == "__main__":
    raise SystemExit(PrettierTool.main())
