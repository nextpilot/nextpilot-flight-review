"""解包：zip / tar.gz，带路径穿越防护。文件怎么安全落地只在这里。"""

from __future__ import annotations

import os
import shutil
import sys
import tarfile
import zipfile
from pathlib import Path

from runtime import log


def extract_zip(zip_path: Path, dst: Path) -> None:
    """zip 解压，带 zip-slip 防护：逐条解析目标路径，落在 dst 之外就跳过。

    extractall() 在 3.12 之前不做路径检查；包里出现 ..\\ 或绝对路径时能写到 dst 之外。
    """
    dst.mkdir(parents=True, exist_ok=True)
    root = dst.resolve()
    with zipfile.ZipFile(zip_path) as f:
        for info in f.infolist():
            target = (dst / info.filename).resolve()
            if target != root and root not in target.parents:
                log.info(f"跳过安装包里的可疑成员：{info.filename}")
                continue
            if info.is_dir():
                target.mkdir(parents=True, exist_ok=True)
                continue
            target.parent.mkdir(parents=True, exist_ok=True)
            with f.open(info) as src, open(target, "wb") as out:
                shutil.copyfileobj(src, out)


def extract_tarball(tarball: Path, dst: Path, strip: bool = True) -> None:
    """tar.gz 解压，带路径穿越防护。strip=True 时剥掉一层顶层目录（uv/pbs 惯例）。"""
    dst.mkdir(parents=True, exist_ok=True)
    with tarfile.open(tarball, "r:gz") as t:
        for member in t.getmembers():
            if strip:
                parts = member.name.split("/", 1)
                if len(parts) < 2 or not parts[1]:
                    continue  # 顶层目录本身跳过
                member.name = parts[1]
            if member.name.startswith("/") or ".." in Path(member.name).parts:
                raise ValueError(f"安装包含可疑路径：{member.name}")
            # 链接成员的纵深防御：链接本身路径正常，但指向目标可能在 dst 之外。
            # 不能一律跳过——pbs 的 python/python3 入口正是软链，跳过后解释器不可执行。
            # 改为「校验解析目标不逃出 dst」后原样落盘；逃出的一律拒绝。
            if member.issym() or member.islnk():
                if member.issym():
                    # 相对软链相对「链接所在目录」解析；绝对软链一律拒绝。
                    target = Path(member.linkname)
                    if target.is_absolute():
                        raise ValueError(f"安装包含绝对软链：{member.name} -> {member.linkname}")
                    resolved = (dst / member.name).parent / target
                else:
                    # 硬链目标相对归档根（即 dst）解析。
                    resolved = dst / member.linkname
                root = dst.resolve()
                try:
                    inside = os.path.commonpath([str(resolved.resolve()), str(root)]) == str(root)
                except ValueError:
                    inside = False
                if not inside:
                    raise ValueError(f"安装包链接逃出目标目录：{member.name} -> {member.linkname}")
                log.info(f"保留安全的链接成员：{member.name} -> {member.linkname}")
            # set_attrs 是 3.12 才加的参数；清单声明 >=3.10，低版本不能传。
            # 两个分支都自己补 chmod：set_attrs=False 不落任何模式位，pbs 的 python
            # 会变成 644 不可执行（Linux 上直接判"解压后不可执行"）。
            if sys.version_info >= (3, 12):
                t.extract(member, dst, set_attrs=False, filter="data")
            else:
                t.extract(member, dst)
            out = dst / member.name
            if out.exists() and not out.is_symlink() and (member.isfile() or member.isdir()):
                # 模式取归档里的权限位（0o777 掩掉 setuid/setgid/sticky），
                # 既保住可执行位，也不让安装包往系统里塞特殊位。
                out.chmod(member.mode & 0o777)
