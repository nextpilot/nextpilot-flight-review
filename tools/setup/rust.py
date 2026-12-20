"""rust：rustup-init 装 stable 工具链，供内核 crate 编译。"""

from __future__ import annotations

import os
import sys
from functools import lru_cache
from pathlib import Path

# tools/ 进 sys.path：脚本方式直跑与 psc 按包名加载都能 import 底座。
if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from runtime import env, log, proc, toolchain  # noqa: E402
from runtime.env import (  # noqa: E402
    PLATFORM,  # noqa: E402
    REPO,
    RepoPathLayout,
)
from runtime.toolchain import (  # noqa: E402  # noqa: E402
    DepsManifest,
    DownloadSources,
    ToolBase,  # noqa: E402
)
from runtime.utilities.fetch import fetch_file, test_reachable  # noqa: E402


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
    stage = "compiler"
    category = "language"

    #: rust 自己的落点：cargo / rustup 两个家都钉在 home 下（RUSTUP_HOME / CARGO_HOME 指这里）。
    @property
    def cargo_home(self) -> Path:
        return self.home / "cargo"

    @property
    def cargo_bin(self) -> Path:
        return self.cargo_home / "bin"

    @property
    def rustup_home(self) -> Path:
        return self.home / "rustup"

    @staticmethod
    @lru_cache(maxsize=4)
    def read_channel(toml_path: Path) -> str:
        """读 rust-toolchain.toml 的 channel（真源在清单域 read_rust_channel）。"""
        return toolchain.read_rust_channel(toml_path)

    @staticmethod
    def pick_source(m: DepsManifest) -> dict:
        """轮询 sources.rust（dist_server/update_root 两件套），全不通回显 official。"""
        src = m.get_sources("rust")
        mirrors = [*src.get("mirrors", []), src.get("official", {})]
        if not mirrors:
            return {}
        for x in mirrors:
            root = x.get("update_root")
            if root and test_reachable(root, "release-stable.toml"):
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
            homes.extend([Path.home() / ".rustup", self.rustup_home])
            for rustup_home in homes:
                chains_dir = rustup_home / "toolchains"
                if not chains_dir.is_dir():
                    continue
                for d in sorted(chains_dir.glob(f"{channel}-*")):
                    cargo = d / "bin" / ("cargo.exe" if PLATFORM.is_windows else "cargo")
                    if cargo.is_file():
                        return proc.parse_version_output([str(cargo), "--version"], r"cargo (\S+)")
        which, _src = self.find_executable()  # 受管 cargo_bin 已在 PATH，系统 cargo 一般也在
        return proc.parse_version_output([which, "--version"], r"cargo (\S+)") if which else None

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

    def _child_env(self) -> dict[str, str]:
        """rustup / cargo 要的家目录：两个变量钉在受管家，其余继承当前进程环境。"""
        return {**os.environ, "RUSTUP_HOME": str(self.rustup_home), "CARGO_HOME": str(self.cargo_home)}

    def install(self) -> None:
        """装 rustup 和工程 channel，RUSTUP_HOME/CARGO_HOME 钉在环境根内。"""
        m = self.m
        want = self.get_channel() or m.get_pinned_version("rust")

        if env.detect_source("cargo", self.root) == "managed":
            if self.check()["ok"]:
                log.info(f"rust 已存在：{proc.capture_output(['cargo', '--version'])}")
                return
            # 受管 rustup 已在，但工程钉的 channel 没装：只补工具链，不重下 rustup。
            rustup = self.cargo_bin / ("rustup.exe" if PLATFORM.is_windows else "rustup")
            if rustup.is_file():
                log.info(f"补装 rust 工具链 {want}（受管 rustup 已在）")
                child = self._child_env()
                r = proc.run([str(rustup), "toolchain", "install", want], env=child, budget="install")
                if r.returncode == 0 and self.check()["ok"]:
                    log.info(f"rust 工具链就绪：{want}")
                    return
        self.home.mkdir(parents=True, exist_ok=True)
        picked = self.pick_source(m)
        child = self._child_env()
        if picked.get("dist_server"):
            child["RUSTUP_DIST_SERVER"] = picked["dist_server"]
        if picked.get("update_root"):
            child["RUSTUP_UPDATE_ROOT"] = picked["update_root"]
        args = ["-y", "--no-modify-path", "--default-toolchain", want]
        # 两个平台统一走 archive 的 rustup-init 二进制：Windows 是 .exe，Linux 是可执行
        # 文件。不再执行 sh.rustup.rs 的 shell 脚本——那种"下载来直接跑"的路径没法钉哈希。
        init_url, want_sha = self.find_rustup_installer(picked)
        # 防御性二次断言：rustup_installer 已经在缺哈希时抛错，这里再挡一道——
        # 任何分支都不得把未校验的可执行文件直接跑起来。
        if not want_sha:
            raise RuntimeError("rustup-init 缺 sha256：拒绝执行未校验的安装器")
        init = env.get_downloads_dir(self.root) / ("rustup-init.exe" if PLATFORM.is_windows else "rustup-init")
        init.parent.mkdir(parents=True, exist_ok=True)
        log.info(f"安装 rustup + {want} 到 {self.home}（installer={init_url}，sha256 校验）")
        fetch_file(init_url, init, sha256=want_sha, budget="rustup", label="rustup-init")
        if not PLATFORM.is_windows:
            init.chmod(0o755)
        r = proc.run([str(init), *args], env=child, budget="install")
        if r.returncode != 0 or env.detect_source("cargo", self.root) != "managed":
            raise RuntimeError("rustup 安装失败（见上方输出）")
        log.info(f"rust 已安装：{proc.capture_output(['cargo', '--version'])}")

    def check(self) -> dict:
        """以工程钉的 channel 为准（清单版本仅兜底），实测须精确等于该 channel。"""
        req = self.get_channel() or self.m.get_pinned_version("rust")
        v = self.detect_version(self.root)
        src = self.find_executable()[1] if v else "none"
        return {"tool": "rust", "require": req, "actual": v or "缺", "source": src, "ok": bool(v) and v == req}

    def get_env_entries(self, row: dict | None = None) -> dict[str, str]:
        """受管 rust 才有自己的家政目录；系统 cargo 用系统的，不加变量。"""
        if ((row or self.resolve())["source"]) != "managed":
            return {}
        return {"RUSTUP_HOME": str(self.rustup_home), "CARGO_HOME": str(self.cargo_home)}

    def path_entries(self) -> list[Path]:
        """受管 cargo 的 bin 要前置到 PATH；系统 cargo 用 ~/.cargo/bin，已在用户 PATH 上。"""
        if env.detect_source("cargo", self.root) == "managed":
            return [self.cargo_bin]
        return []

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
        return "psc install rust   # 或 rustup toolchain install <钉住的版本>"


if __name__ == "__main__":
    raise SystemExit(RustTool.main())
