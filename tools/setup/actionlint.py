"""actionlint：GitHub Actions workflow 静态检查器，受管安装并在 <root>/bin 建链接。"""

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
    stage = "build"
    category = "format"

    def detect_version(self, root: Path | None = None) -> str | None:
        which, _ = self.find_executable()
        if not which:
            return None
        out = proc.capture_output([which, "-version"])
        # -version 打出两行：版本号，然后是安装来源说明。只要第一行。
        return out.splitlines()[0].strip() if out else None

    def install(self) -> None:
        m = self.m
        exe, _src = self.find_executable()
        if exe:
            v = self.detect_version()
            if v and DepsManifest.is_version_match(v, m.get_tool_field("actionlint", "require", default="")):
                log.info(f"actionlint {v} 已就位（沿用本机安装）：{exe}")
                return
        windows_archive = PLATFORM.is_windows
        a = fetch_artifact(
            m,
            "actionlint",
            into=self.home / "bin",
            sources=self.download_sources,
            archive="zip" if windows_archive else "tar",
            # release 的 tar.gz 里只有一个顶层文件 actionlint，没有目录层，不能 strip。
            strip=False,
            label="actionlint",
        )
        ver = str(a["version"])
        binary = self.home / "bin" / f"actionlint{self.exe}"
        if not binary.exists():
            raise RuntimeError(f"actionlint 安装包解开后找不到可执行文件：{binary}")
        PLATFORM.make_executable_link(binary, self.bin / f"actionlint{self.exe}")
        log.info(f"actionlint {ver} 已就位：{self.home / 'bin'}")

    def uninstall(self) -> None:
        self._remove([self.home, self.bin / f"actionlint{self.exe}"])


if __name__ == "__main__":
    raise SystemExit(ActionlintTool.main())
