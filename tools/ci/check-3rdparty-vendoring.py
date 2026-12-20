#!/usr/bin/env python3
"""vendored 第三方库漂移校验：目录内容等于基线，差异登记在 VENDOR.md。

用法：
    tools/ci/check-3rdparty-vendoring.py                    # 三库全查（默认）
    tools/ci/check-3rdparty-vendoring.py --lib lua          # 只校验一个库
    tools/ci/check-3rdparty-vendoring.py --lib all --gen    # 联网取基线 tarball，重算清单
"""

from __future__ import annotations

import argparse
import hashlib
import os
import re
import subprocess
import sys
import tarfile
import urllib.request
from dataclasses import dataclass
from pathlib import Path

# tools/ 进 sys.path：检查器模板在 runtime 底座里，脚本方式直跑也能 import。
_TOOLS = Path(__file__).resolve().parents[1]
if str(_TOOLS) not in sys.path:
    sys.path.insert(0, str(_TOOLS))

from runtime.checker import Checker  # noqa: E402
from runtime.result import Result, failed, passed  # noqa: E402
from runtime.scope import Context  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
LIBS_ALL = ["ads", "doctest", "lexilla", "lua", "saribbon", "scintilla"]
MANIFEST_NAME = "vendor.sha256"
DOC_NAME = "VENDOR.md"
META = {DOC_NAME, MANIFEST_NAME}
FAIL = 0


@dataclass
class Lib:
    name: str
    vendor: str
    url_tmpl: str

    @property
    def manifest(self) -> Path:
        return ROOT / self.vendor / MANIFEST_NAME

    @property
    def doc(self) -> Path:
        return ROOT / self.vendor / DOC_NAME

    @property
    def cache(self) -> Path:
        return ROOT / "build" / "vendor-cache" / self.name


LIBS = {
    "ads": Lib(
        "ads",
        "src/3rdparty/ads",
        "https://codeload.github.com/githubuser0xFFFF/Qt-Advanced-Docking-System/tar.gz/%s",
    ),
    "doctest": Lib(
        "doctest",
        "src/3rdparty/doctest",
        "https://codeload.github.com/doctest/doctest/tar.gz/v%s",
    ),
    "lua": Lib("lua", "src/3rdparty/lua", "https://www.lua.org/ftp/lua-%s.tar.gz"),
    "saribbon": Lib(
        "saribbon",
        "src/3rdparty/saribbon",
        "https://codeload.github.com/czyt1988/SARibbon/tar.gz/%s",
    ),
    # HPND：官方站 GET 常被 CDN 拦，--gen 联网时用 SourceForge 镜像的 .tgz（与 zip 同源）。
    "scintilla": Lib(
        "scintilla",
        "src/3rdparty/scintilla",
        "https://netix.dl.sourceforge.net/project/scintilla/scintilla/%s/scintilla569.tgz",
    ),
    "lexilla": Lib(
        "lexilla",
        "src/3rdparty/lexilla",
        "https://netix.dl.sourceforge.net/project/scintilla/lexilla/%s/lexilla560.tgz",
    ),
}


def bad(message: str) -> None:
    global FAIL
    print(f"[FAIL] {message}")
    FAIL += 1


def git(*args: str, text: bool = True) -> subprocess.CompletedProcess:
    return subprocess.run(
        ["git", *args],
        cwd=ROOT,
        capture_output=True,
        text=text,
        check=False,
    )


def sha_stream(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def sha_file(path: Path) -> str:
    return sha_stream(path.read_bytes())


def sha_git(path: str) -> str | None:
    result = git("cat-file", "blob", f":{path}", text=False)
    if result.returncode:
        return None
    return sha_stream(result.stdout)


def lib_files(lib: Lib) -> list[str]:
    result = git("ls-files", "--", lib.vendor)
    prefix = lib.vendor.rstrip("/") + "/"
    return [line[len(prefix) :] for line in result.stdout.splitlines() if line.startswith(prefix)]


def doc_text(lib: Lib) -> str:
    return lib.doc.read_text(encoding="utf-8", errors="replace") if lib.doc.is_file() else ""


def doc_baseline(lib: Lib) -> str:
    match = re.search(r"基线(?:提交|版本)：`[^`]+`", doc_text(lib))
    if not match:
        return ""
    return match.group(0).split("：", 1)[1].strip("`")


def is_meta(path: str) -> bool:
    return path in META


def print_patch_local(lib: Lib) -> None:
    entries = []
    for line in lib.manifest.read_text(encoding="utf-8").splitlines():
        parts = line.split()
        if parts and parts[0] in {"patch", "local"}:
            entries.append(parts[-1])
    print(f"   {lib.name} patch/local：{' '.join(entries)}")


def run_check(lib: Lib) -> int:
    if not lib.doc.is_file():
        bad(f"缺少 {lib.doc.relative_to(ROOT)}")
        return 1
    if not lib.manifest.is_file():
        bad(f"缺少 {lib.manifest.relative_to(ROOT)}（跑 --gen 生成）")
        return 1

    baseline = doc_baseline(lib)
    if not baseline:
        bad(f"{DOC_NAME} 里找不到「基线提交：`<sha>`」或「基线版本：`<ver>`」")
    manifest_text = lib.manifest.read_text(encoding="utf-8")
    match = re.search(r"^# baseline (\S+)", manifest_text, re.MULTILINE)
    mbaseline = match.group(1) if match else ""
    if mbaseline != baseline:
        bad(f"清单基线 {mbaseline} 与 {DOC_NAME} 基线 {baseline} 不一致（跑 --gen 重算）")

    lib.cache.mkdir(parents=True, exist_ok=True)
    files = set(lib_files(lib))
    declared: list[str] = []
    n_up = n_patch = n_local = 0
    doc = doc_text(lib)

    for raw in manifest_text.splitlines():
        line = raw.rstrip("\r")
        if not line or line.startswith("#"):
            continue
        parts = line.split()
        kind = parts[0] if parts else ""
        if kind == "upstream" and len(parts) >= 3:
            h, path = parts[1], parts[2]
            n_up += 1
        elif kind == "patch" and len(parts) >= 4:
            h, ho, path = parts[1], parts[2], parts[3]
            n_patch += 1
        elif kind == "local" and len(parts) >= 2:
            h = ho = ""
            path = parts[1]
            n_local += 1
        else:
            bad(f"清单行无法识别：{line}")
            continue

        declared.append(path)
        if path not in files:
            bad(f"清单声明但仓库里没有：{lib.vendor}/{path}（被 .gitignore 忽略或已删？）")
            continue
        actual = sha_git(f"{lib.vendor}/{path}")
        if actual is None:
            bad(f"读不了入库内容：{lib.vendor}/{path}")
            continue

        if kind == "upstream":
            if actual != h:
                bad(f"与基线不同且未登记：{lib.vendor}/{path}")
        elif kind == "patch":
            if actual == h:
                bad(f"补丁丢失（内容等于上游）：{lib.vendor}/{path}")
            elif actual != ho:
                bad(f"补丁内容变了且未重新登记（跑 --gen）：{lib.vendor}/{path}")
        if kind != "upstream" and not is_meta(path) and path not in doc:
            bad(f"{DOC_NAME} 未记载该条目：{path}")

    tree = {path for path in files if path != MANIFEST_NAME}
    declared_set = set(declared)
    for path in sorted(tree - declared_set):
        bad(f"未登记新增文件：{lib.vendor}/{path}")
    for path in sorted(declared_set - tree):
        bad(f"清单多出文件（源码已删？）：{lib.vendor}/{path}")

    ignored = git("ls-files", "--others", "--", lib.vendor).stdout.splitlines()
    ignored = [line[len(lib.vendor) + 1 :] for line in ignored if line.startswith(lib.vendor.rstrip("/") + "/")]
    if ignored:
        print(f"   [note] {lib.name} 未入库（不在清单内，可能是 .gitignore 命中）：", end="")
        print(" ".join(ignored))

    if n_up <= 0:
        bad("清单没有任何 upstream 行")
    if FAIL:
        return 1
    print(f"[ok] {lib.name} 基线 {baseline}：{n_up} 个文件与入库内容逐字节一致")
    print(f"[ok] {lib.name} 本地改写/补丁 {n_patch} 项、local {n_local} 项，均已在 {DOC_NAME} 登记")
    print_patch_local(lib)
    return 0


def download(url: str, target: Path) -> bool:
    part = target.with_suffix(target.suffix + ".part")
    try:
        with urllib.request.urlopen(url, timeout=120) as response, part.open("wb") as out:
            out.write(response.read())
        os.replace(part, target)
        return True
    except Exception as exc:  # noqa: BLE001
        print(f"[FAIL] 下载失败（--gen 需要网络）：{url}（{exc}）")
        part.unlink(missing_ok=True)
        return False


def run_gen(lib: Lib) -> int:
    if not lib.doc.is_file():
        bad(f"缺少 {lib.doc.relative_to(ROOT)}")
        return 1
    baseline = doc_baseline(lib)
    if not baseline:
        bad(f"{DOC_NAME} 里找不到基线")
        return 1

    lib.cache.mkdir(parents=True, exist_ok=True)
    url = lib.url_tmpl % baseline
    tgz = lib.cache / f"{baseline}.tgz"
    if not tgz.is_file():
        print(f"下载基线 tarball：{lib.name} @ {baseline}")
        if not download(url, tgz):
            return 1
    updir = lib.cache / f"extract-{baseline}"
    if not updir.is_dir():
        updir.mkdir(parents=True, exist_ok=True)
        try:
            with tarfile.open(tgz, "r:gz") as archive:
                archive.extractall(updir, filter="data")
        except (tarfile.TarError, OSError) as exc:
            bad(f"解包失败：{tgz}（{exc}）")
            return 1
    tops = sorted(path for path in updir.iterdir() if path.is_dir())
    if not tops:
        bad("tarball 解包后找不到顶层目录")
        return 1
    top = tops[0]

    doc = doc_text(lib)
    up: list[str] = []
    patch: list[str] = []
    local: list[str] = []
    dirty = 0

    for rel in sorted(lib_files(lib)):
        if rel == MANIFEST_NAME:
            continue
        source = top / rel
        if source.is_file():
            ours = sha_git(f"{lib.vendor}/{rel}")
            if ours is None:
                bad(f"读不了入库内容：{lib.vendor}/{rel}")
                continue
            theirs = sha_file(source)
            if git("diff", "--quiet", "--", f"{lib.vendor}/{rel}").returncode:
                dirty += 1
            if ours == theirs:
                up.append(f"upstream {ours} {rel}")
            elif is_meta(rel) or rel in doc:
                patch.append(f"patch {theirs} {ours} {rel}")
            else:
                bad(f"{lib.name}：与基线不同且 {DOC_NAME} 未登记：{rel}（先补台账再 --gen）")
        elif is_meta(rel) or rel in doc:
            local.append(f"local {rel}")
        else:
            bad(f"{lib.name}：上游没有且 {DOC_NAME} 未登记：{rel}")

    if FAIL:
        print("未写入清单：先修上面的登记问题")
        return 1
    if dirty:
        bad(f"{lib.name} 有 {dirty} 个文件工作区与入库不一致：清单按入库内容生成，先 git add 再 --gen")
        return 1

    lines = [
        "# 由 tools/ci/check-3rdparty-vendoring.py --gen 生成，勿手改。",
        f"# baseline {baseline}",
        "# upstream <sha256> <path>  与基线逐字节一致",
        "# patch    <基线sha256> <本仓sha256> <path>  本地改写/补丁",
        "# local   <path>            上游没有的文件",
        *sorted(patch),
        *sorted(local),
        *sorted(up),
    ]
    lib.manifest.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"[ok] {lib.name} 已写入 {lib.manifest.relative_to(ROOT)}（{len(lines)} 行）")
    return 0


class Vendoring(Checker):
    """vendored 库目录内容与基线一致，差异登记在 VENDOR.md。

    只在 ci 阶段跑：一次全量校验要十几秒（逐文件 sha256 + 与基线比对），
    占 push 门禁总时长大头。CI 侧有独立的 vendoring.yml 按路径触发，
    覆盖面与这里同等（都是离线哈希比对），push 阶段不必重复。
    """

    name = "3rdparty-vendoring"
    category = "guard"
    description = "校验 vendored 第三方库目录内容与基线一致，差异登记在 VENDOR.md"
    stages = ("ci",)

    def configure(self, parser: argparse.ArgumentParser) -> None:
        parser.add_argument("--check", action="store_true")
        parser.add_argument("--gen", action="store_true")
        parser.add_argument("--lib", choices=(*LIBS_ALL, "all"), default="all", help="库名，默认 all")

    def check(self, ctx: Context, args: argparse.Namespace) -> Result:
        global ROOT, FAIL
        ROOT = ctx.root
        FAIL = 0

        targets = LIBS_ALL if args.lib == "all" else [args.lib]
        mode = "gen" if args.gen else "check"

        for name in targets:
            lib = LIBS[name]
            print(f"\n== {name}（{lib.vendor}）==")
            if mode == "gen":
                run_gen(lib)
            else:
                run_check(lib)

        print()
        if FAIL:
            return failed(f"{FAIL} 项与基线不一致")
        return passed(f"{len(targets)} 个库" + (" 清单已重算" if mode == "gen" else ""))


if __name__ == "__main__":
    raise SystemExit(Vendoring().main())
