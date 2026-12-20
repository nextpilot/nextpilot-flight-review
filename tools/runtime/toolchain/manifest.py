"""清单：仓库根 toolchain.json 是唯一声明处，代码不放版本号。"""

from __future__ import annotations

import copy
import json
import re
import shutil
import tempfile
from functools import lru_cache
from pathlib import Path

from runtime import log
from runtime.env import PLATFORM, REPO, Platform

from ..utilities.fetch import fetch_from_sources, get_sha256
from .core import collect_sources, merge_dicts


def read_rust_channel(toml_path: Path) -> str:
    """读 rust-toolchain.toml 的 channel（rustup 与 CI 的原生入口）。"""
    if not toml_path.is_file():
        raise RuntimeError(f"缺 Rust 工具链声明：{toml_path}")
    m = re.search(r'channel\s*=\s*"([^"]+)"', toml_path.read_text(encoding="utf-8"))
    if not m:
        raise RuntimeError(f'{toml_path} 缺 channel = "..."')
    return m.group(1)


class DepsManifest:
    """工具链版本清单：仓库根 toolchain.json 为源，代码不含版本号。

    版本表达式语义与旧 bash 的 ver_split/ver_satisfy 一致：
        ">=3.24"  → (">=", "3.24")   按段比较
        "=6.8.3"  → ("=",  "6.8.3")  精确相等
        "3.24"    → (">=", "3.24")   无运算符默认 >=
    """

    source = "toolchain.json（仓库根）"

    #: sources 段的展示序（只影响产物清单怎么排，不参与任何判定）。
    source_order = ("pypi", "python", "github", "qt", "rust", "apt")

    def __init__(self):
        self.data = DepsManifest.build_default_manifest()
        self.tc = self.data["toolchains"]

    @staticmethod
    def split_expr(expr: str) -> tuple[str, str]:
        """拆版本表达式为 (比较符, 版本)：">=6.8" → (">=", "6.8")；无符号默认 ">="。"""
        expr = expr.strip()
        m = re.match(r"^(>=|==|=)\s*(.+)$", expr)
        if m:
            op = "=" if m.group(1) == "==" else m.group(1)  # == 与 = 同为精确匹配，不降级为 >=
            return op, m.group(2)
        return ">=", expr

    @staticmethod
    def parse_version(v: str) -> tuple[int, ...]:
        """抽取串中所有数字段作版本元组（"1.2.3rc1" → (1,2,3,1)），供逐位比较。"""
        return tuple(int(x) for x in re.findall(r"\d+", v))

    @classmethod
    def is_version_match(cls, actual: str | None, expr: str) -> bool:
        """实测版本是否满足要求："=" 走精确匹配，其余按数字段逐位比较（缺位补 0）。"""
        if not actual:
            return False
        op, num = cls.split_expr(expr)
        if op == "=":
            return actual == num
        a, b = cls.parse_version(actual), cls.parse_version(num)
        n = max(len(a), len(b))
        a += (0,) * (n - len(a))
        b += (0,) * (n - len(b))
        return a >= b

    def get_tool_field(self, name: str, key: str, default=None):
        """读某组件的一条字段（如 archives / requirements / configuration），缺就返回 default。

        `version` 不是清单字段：它由 require / rust 的 channel_from 现算，要版本用
        get_tool_version / get_pinned_version，别从这里翻。
        """
        entry = self.tc.get(name)
        if not isinstance(entry, dict) or key not in entry:
            return default
        return entry[key]

    def get_pinned_version(self, name: str) -> str:
        """该组件钉住的版本号（门禁表达式里 `>=` 之后那一段）。"""
        return DepsManifest.split_expr(DepsManifest.get_tool_version(name))[1]

    def get_sources(self, kind: str) -> dict:
        """读取顶层 sources.<kind>（由各 Tool.download_sources 汇总，清单里写了就覆盖）。"""
        return self.data.get("sources", {}).get(kind, {}) or {}

    @staticmethod
    @lru_cache(maxsize=1)
    def load_manifest() -> dict:
        """读仓库根 toolchain.json 全文：toolchains 是唯一版本来源，sources 可覆盖默认下载源。"""
        path = REPO.toolchain_json
        if not path.is_file():
            raise RuntimeError(f"缺版本清单 {path}：工具链版本只从它读，代码内没有默认值")
        try:
            data = json.loads(path.read_text(encoding="utf-8"))
        except json.JSONDecodeError as e:
            raise RuntimeError(f"{path} 解析失败：{e}") from e
        tc = data.get("toolchains")
        if not isinstance(tc, dict) or not tc:
            raise RuntimeError(f"{path} 缺 toolchains 段")
        return data

    @staticmethod
    def get_toolchains() -> dict[str, dict]:
        """只取 toolchains 段（多数调用方只关心组件定义）。

        lru_cache 保证同一进程只读一次盘；若在模块顶层加载，缺清单时连 `--help`
        都会抛 traceback（argparse 还没跑到），这个文件也无法被测试 import。
        """
        return DepsManifest.load_manifest()["toolchains"]

    @staticmethod
    def get_tool_entry(name: str) -> dict:
        e = DepsManifest.get_toolchains().get(name)
        if not isinstance(e, dict):
            raise RuntimeError(f"toolchain.json 缺组件 {name}")
        if "require" not in e and "channel_from" not in e:
            raise RuntimeError(f"toolchain.json 的 {name} 缺 require 或 channel_from")
        return e

    @staticmethod
    def get_tool_version(name: str) -> str:
        """门禁表达式（裸值默认按 >=）；rust 由 rust-toolchain.toml 的 channel 生成精确匹配。"""
        e = DepsManifest.get_tool_entry(name)
        if "channel_from" in e:
            return "=" + read_rust_channel(REPO.root / str(e["channel_from"]))
        req = str(e.get("require", ""))
        if not req:
            raise RuntimeError(f"toolchain.json 的 {name} 缺 require")
        return req

    @staticmethod
    def get_entry_artifacts(name: str, e: dict) -> list[dict]:
        """该工具的可下载产物表；受管下载的工具必须有，系统组件可以没有。"""
        arts = e.get("artifacts")
        if not isinstance(arts, list) or not arts:
            raise RuntimeError(f"toolchain.json 的 {name} 缺 artifacts（受管下载必须有具体产物）")
        for a in arts:
            for key in ("os", "arch", "version", "sha256"):
                if not a.get(key):
                    raise RuntimeError(f"toolchain.json 的 {name}.artifacts 缺 {key}：{a}")
        return arts

    @staticmethod
    def get_entry_artifact(name: str, e: dict, os_name: str, arch: str) -> dict:
        """按 os/arch 取一条产物记录（版本、文件名、哈希同处一条）。"""
        for a in DepsManifest.get_entry_artifacts(name, e):
            if a.get("os") == os_name and a.get("arch") == arch:
                return a
        raise RuntimeError(f"toolchain.json 的 {name} 缺 {os_name}/{arch} 产物")

    @staticmethod
    def get_tool_artifact(name: str, os_name: str | None = None, arch: str | None = None) -> dict:
        """当前平台（或指定 os/arch）的产物记录。"""
        os_key = os_name or PLATFORM.name
        try:
            return DepsManifest.get_entry_artifact(
                name, DepsManifest.get_tool_entry(name), os_key, arch or Platform.get_machine_arch()
            )
        except RuntimeError as e:
            if os_key not in ("linux", "windows"):
                raise RuntimeError(
                    f"{os_key} 不在自动化支持范围（清单只有 linux/windows 产物）：请自备 {name}，"
                    f"体检仍可用 `psc doctor`（系统安装的会被识别）"
                ) from e
            raise

    @staticmethod
    def build_asset_rel(name: str, a: dict) -> str:
        """产物「在下载基址之后」那一段：下载与回算哈希共用这一个出口。

        github 类工具返回完整 URL（与 `prefix + "/" + rel` 的拼接语义一致，
        prefix 为空时直接就是最终地址）；pbs 返回 `<构建标识>/<文件>`；
        rustup 返回 `archive/<版本>/<triple>/<rustup-init>`。
        """
        ver = str(a["version"])
        if name == "python":
            # pbs 的 URL 是 <构建标识>/<文件>，构建标识即版本号 "+" 之后那段
            return f"{ver.split('+', 1)[-1]}/{a['file']}"
        if name == "ninja":
            return f"https://github.com/ninja-build/ninja/releases/download/v{ver}/ninja-win.zip"
        if name == "ccache":
            return f"https://github.com/ccache/ccache/releases/download/v{ver}/ccache-{ver}-windows-x86_64.zip"
        if name == "actionlint":
            os_tag = "linux" if a["os"] == "linux" else "windows"
            ext = "tar.gz" if a["os"] == "linux" else "zip"
            return f"https://github.com/rhysd/actionlint/releases/download/v{ver}/actionlint_{ver}_{os_tag}_amd64.{ext}"
        if name == "rust":
            triple = f"{a['arch']}-pc-windows-msvc" if a["os"] == "windows" else f"{a['arch']}-unknown-linux-gnu"
            fname = "rustup-init.exe" if a["os"] == "windows" else "rustup-init"
            return f"archive/{ver}/{triple}/{fname}"
        raise RuntimeError(f"{name} 没有下载配方：asset_rel 只覆盖 python/ninja/ccache/rust/actionlint")

    @staticmethod
    def build_default_manifest() -> dict:
        """清单只有一份：toolchains 就是 toolchain.json 原样，sources 由各组件下载源汇总。

        不再把 artifacts 摊成 pbs/windows_version/sha256 第二套形状（那正是同一事实存
        多份的根源）；要产物调 get_tool_artifact()，要版本调 get_tool_version() / get_pinned_version()。
        文件里写了 sources 就覆盖同名 kind，便于临时换镜像。
        """
        data = copy.deepcopy(DepsManifest.load_manifest())  # 缓存返回的是同一份；下游可能改，先断开引用
        tc = data["toolchains"]
        # 组件键序直接跟 toolchain.json 的书写顺序：顺序只有清单一处，代码不再存一份名单。
        chains = dict(tc)
        sources = collect_sources()
        for kind, cfg in (data.get("sources") or {}).items():  # 文件里的覆盖优先
            sources[kind] = merge_dicts(sources.get(kind, {}), cfg)
        ordered = {name: sources[name] for name in DepsManifest.source_order if name in sources}
        ordered.update({k: v for k, v in sources.items() if k not in ordered})
        return {"toolchains": chains, "sources": ordered}

    @staticmethod
    def get_exact_versions() -> dict[str, str]:
        """可交给 CI 使用的确切版本：只导出「钉死」的组件。

        规则与清单语义一致：裸值（3.31.6）与 "=" 是钉死、要导出；">=" 是下限、不导出
        （CI 拿不到确切值，安装侧才用）；rust 走 rust-toolchain.toml 的 channel。
        这样新钉一个组件不用改这里，硬编码名单那套已经出过一次漏导。
        """
        out: dict[str, str] = {}
        for name, e in DepsManifest.get_toolchains().items():
            if "channel_from" in e:
                out[name] = read_rust_channel(REPO.root / str(e["channel_from"]))
                continue
            req = str(e.get("require", ""))
            if not req:
                continue
            op, num = DepsManifest.split_expr(req)
            if op == "=" or not req.lstrip().startswith((">=", "==")):
                out[name] = num
        return out

    @staticmethod
    def get_app_version() -> str:
        """发布版本读 versions.env（它只剩 PS_APP_VERSION），缺文件就标 unknown。"""
        versions = REPO.root / "versions.env"
        try:
            text = versions.read_text(encoding="utf-8")
        except OSError:
            return "0.0.0-unknown"
        hit = re.search(r"^PS_APP_VERSION=(\S+)", text, re.M)
        return hit.group(1) if hit else "0.0.0-unknown"

    @staticmethod
    def update_hashes(targets: list[str], write: bool = False) -> int:
        """重新下载受管产物，算出 sha256 与清单比对。

        默认只报告差异、不落盘：镜像被换或中间人换包时，无条件回写等于把远端内容
        当新真源盖章。确认差异来自你主动改的版本后，再加 --write 回写。
        """
        m = DepsManifest()
        path = REPO.toolchain_json
        data = json.loads(path.read_text(encoding="utf-8"))
        tc = data["toolchains"]
        picked = targets or ["python", "ninja", "ccache", "rust"]
        tmp = Path(tempfile.mkdtemp(prefix="ps-hash-"))
        pending: list[str] = []
        gh = [*m.get_sources("github").get("prefixes", []), ""]
        py = [*m.get_sources("python").get("mirrors", []), m.get_sources("python").get("official", "")]
        rust_roots = [
            m.get_sources("rust").get("official", {}).get("update_root", "https://static.rust-lang.org/rustup")
        ]
        rust_roots += [x.get("update_root") for x in m.get_sources("rust").get("mirrors", []) if x.get("update_root")]

        try:
            for name in picked:
                e = tc.get(name) or {}
                bases = py if name == "python" else (rust_roots if name == "rust" else gh)
                for a in e.get("artifacts") or []:
                    rel = DepsManifest.build_asset_rel(name, a)
                    f = tmp / f"{name}-{a['os']}-{a['arch']}-{rel.rsplit('/', 1)[-1]}"
                    fetch_from_sources(bases, rel, f, attempts=1)
                    digest = get_sha256(f)
                    if digest != a.get("sha256"):
                        pending.append(f"{name}.{a['os']}-{a['arch']}：{str(a.get('sha256'))[:12]} -> {digest[:12]}")
                        a["sha256"] = digest
                    f.unlink(missing_ok=True)
        finally:
            shutil.rmtree(tmp, ignore_errors=True)

        if not pending:
            log.info("哈希无变化")
            return 0
        for item in pending:
            log.info(f"待更新 {item}")
        if not write:
            log.info("以上差异未落盘：确认包来源无误（自己升级了版本）后，加 --write 回写 toolchain.json")
            return 0
        path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        log.info(f"已回写 {path}（{len(pending)} 条）")
        return 0
