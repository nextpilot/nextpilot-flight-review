"""取受管产物：按清单选源 → 取字节 → sha256 → 解包。

清单（``manifest.py``）回答「要哪个产物、相对路径是什么、sha256 是多少」，本模块把
它落到本地；字节搬运在 ``utilities/fetch.py``、解包在 ``utilities/archive.py``。
依赖是单向的：本模块用清单与通用件，通用件不认识清单。

组件只声明三件事：要哪个产物（``name``）、落到哪（``into`` / ``file``）、是什么包
（``archive``）；选哪条镜像、重试几次、哈希怎么校、怎么安全解开都在这一层。
"""

from __future__ import annotations

import shutil
import tempfile
from pathlib import Path

from runtime.utilities.archive import extract_tarball, extract_zip
from runtime.utilities.fetch import fetch_from_sources

from .manifest import DepsManifest


def _bases(m: DepsManifest, kind: str) -> list[str]:
    """某个源类型下按优先级排好的基址；末尾补空串表示直连（无前缀）。"""
    src = m.get_sources(kind)
    out = [*src.get("mirrors", []), *src.get("prefixes", [])]
    official = src.get("official", "")
    if official:
        out.append(official)
    out.append("")
    return out


def _source_bases(m: DepsManifest, sources, kind: str | None) -> list[str]:
    """组件声明了哪些源类型，就按声明顺序把它们拼成一条候选基址表。"""
    if kind:
        return _bases(m, kind)
    kinds = list(sources.urls) if sources is not None else []
    if not kinds:
        raise ValueError("fetch_artifact 需要 sources 或 kind 之一，否则不知道从哪下")
    bases: list[str] = []
    for k in kinds:
        for b in _bases(m, k):
            if b not in bases:
                bases.append(b)
    return bases


def fetch_artifact(
    m: DepsManifest,
    name: str,
    *,
    into: Path | None = None,
    file: Path | None = None,
    sources=None,
    kind: str | None = None,
    os_name: str | None = None,
    arch: str | None = None,
    archive: str = "zip",
    strip: bool = True,
    budget: str = "download",
    label: str = "",
) -> dict:
    """取受管产物并落地，返回清单里的产物记录。"""
    a = DepsManifest.get_tool_artifact(name, os_name, arch)
    rel = DepsManifest.build_asset_rel(name, a)
    bases = _source_bases(m, sources, kind)
    tmp = Path(tempfile.mkdtemp(prefix=f"ps-{name}-"))
    try:
        dest = file or (tmp / rel.rsplit("/", 1)[-1])
        fetch_from_sources(bases, rel, dest, str(a.get("sha256", "") or ""), label or name, budget=budget)
        if archive == "none":
            if file is None:
                raise ValueError("archive='none' 时必须给 file，否则下载的字节没有落点")
            return a
        if into is None:
            raise ValueError("解包必须给 into 目录")
        into.mkdir(parents=True, exist_ok=True)
        if archive == "zip":
            extract_zip(dest, into)
        elif archive == "tar":
            extract_tarball(dest, into, strip=strip)
        else:
            raise ValueError(f"未知包类型 {archive!r}（zip / tar / none）")
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return a
