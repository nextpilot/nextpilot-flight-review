#!/usr/bin/env python3
"""从打包 stage 的 ELF 依赖推导 deb 的 Depends。

手写 Depends 会漂：二进制链接了 `libz.so.1` / `libsqlite3.so.0`，清单里却没有；
libqxcb 需要的一排 xcb 库更是随 Qt 版本变。少写一个，apt 装完照样起不来。
这里按真实 ELF 的 NEEDED 算，只把「包内没带的」交给 apt。

口径：
- 扫描 stage 里所有 ELF（两个二进制、lib/*.so*、plugins/**/*.so）；
- 包内已有同名 SONAME 的库不列依赖（它们随包分发）；
- glibc 下限从符号版本推导（`GLIBC_2.xx` 取最大），不用手写魔数；
- soname → 包名查 `packaging/linux/deb-deps.tsv`（`--gen` 用本机 ldconfig+dpkg 重新生成）；
- 查不到就报错，不退化成「少写一个也能过」。

用法：
    tools/pack/deb-depends.py --stage build/plotscope-0.1.0-linux-x86_64      # 打印 Depends
    tools/pack/deb-depends.py --stage ... --gen                               # 重生成映射表
退出码：0 = 全部可解析；1 = 有 soname 没有对应包；2 = 参数/环境问题。
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from runtime import proc  # noqa: E402
from runtime.env import find_command  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent.parent
MAP = ROOT / "packaging" / "linux" / "deb-deps.tsv"
LOADER = "ld-linux-x86-64.so.2"
NEEDED_RE = re.compile(r"\(NEEDED\).*\[(.+?)\]")
SONAME_RE = re.compile(r"\(SONAME\).*\[(.+?)\]")
GLIBC_RE = re.compile(r"GLIBC_(\d+)\.(\d+)")


def run(cmd: list[str], *, required: bool = False) -> str:
    """跑一个只读查询命令。required 用于解析 ELF 的关键步骤：
    解析失败必须当场报错，不能返回空串——空串会安静地少推导一条依赖。"""
    result = proc.run(cmd, capture_output=True, text=True, check=False)
    if required and result.returncode != 0:
        print(f"[deb-deps] 命令失败：{' '.join(cmd)}\n{result.stderr.strip()}", file=sys.stderr)
        raise SystemExit(2)
    return result.stdout


def elf_files(stage: Path) -> list[Path]:
    out: list[Path] = []
    for p in sorted(stage.rglob("*")):
        if p.is_file() and not p.is_symlink():
            with p.open("rb") as fh:
                if fh.read(4) == b"\x7fELF":
                    out.append(p)
    return out


def dynamic(path: Path) -> str:
    return run(["readelf", "-d", str(path)], required=True)


def needed_of(path: Path) -> set[str]:
    return set(NEEDED_RE.findall(dynamic(path)))


def soname_of(path: Path) -> str | None:
    m = SONAME_RE.search(dynamic(path))
    return m.group(1) if m else None


def glibc_floor(paths: list[Path]) -> str | None:
    """所有 ELF 里出现过的最高 GLIBC_x.y（版本定义在 libc 里，这里只看引用侧）。"""
    best: tuple[int, int] | None = None
    for p in paths:
        syms = run(["readelf", "--dyn-syms", "-W", str(p)], required=True)
        for major, minor in GLIBC_RE.findall(syms):
            cur = (int(major), int(minor))
            if best is None or cur > best:
                best = cur
    return f"{best[0]}.{best[1]}" if best else None


def load_map() -> dict[str, str]:
    data: dict[str, str] = {}
    if not MAP.is_file():
        return data
    for line in MAP.read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        parts = line.split()
        if len(parts) >= 2:
            data[parts[0]] = parts[1]
    return data


def resolve_host(soname: str) -> str | None:
    """本机反查：ldconfig 找真实文件 → dpkg -S 找属主包。"""
    if not (find_command("ldconfig") and find_command("dpkg")):
        return None
    for line in run(["ldconfig", "-p"]).splitlines():
        fields = line.split()
        if not fields or fields[0] != soname:
            continue
        path = fields[-1]
        # dpkg 的清单记的是 /lib/...（usrmerge 后实际文件在 /usr/lib），
        # 直接用 soname 当模式最稳；反查路径只作兜底。
        for pattern in (soname, run(["readlink", "-f", path]).strip() or path):
            out = run(["dpkg", "-S", pattern]).strip()
            if ":" in out:
                return out.split(":", 1)[0]
    return None


def external_needs(stage: Path) -> tuple[list[Path], set[str]]:
    elfs = elf_files(stage)
    # 所有带 SONAME 的 ELF 都算「包内提供」：插件将来若互相引用，也不该被算成外部依赖。
    bundled = {s for s in (soname_of(p) for p in elfs) if s}
    bundle_files = {p.name for p in elfs}
    need: set[str] = set()
    for p in elfs:
        need |= needed_of(p)
    return elfs, need - bundled - bundle_files - {LOADER}


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description="推导/重生成 deb Depends")
    ap.add_argument("--stage", required=True, type=Path, help="pack-linux.sh 产出的 stage 目录")
    ap.add_argument("--gen", action="store_true", help="重生成 packaging/linux/deb-deps.tsv")
    args = ap.parse_args(argv)

    if not args.stage.is_dir():
        print(f"[deb-deps] 找不到 stage：{args.stage}", file=sys.stderr)
        return 2
    if not find_command("readelf"):
        print("[deb-deps] 缺 readelf（binutils）", file=sys.stderr)
        return 2

    elfs, external = external_needs(args.stage)
    floor = glibc_floor(elfs)
    mapping = load_map()

    if args.gen:
        # 保留全部已有行：本机没装的包（CI 才用到，如 libxcb-cursor0）也要留住，
        # 否则每次 --gen 都把手工补的映射删掉，CI 的 Qt 6.8 插件就会缺依赖。
        rows = dict(mapping)
        for s in sorted(external):
            pkg = resolve_host(s) or mapping.get(s)
            if pkg:
                rows[s] = pkg
        header = [
            "# soname<TAB>包名 —— deb Depends 的映射表，由 tools/pack/deb-depends.py --gen 生成。",
            "# 手工补行只用于本机没装的包（按 Debian 命名约定：libxcb-icccm.so.4 → libxcb-icccm4）。",
        ]
        MAP.parent.mkdir(parents=True, exist_ok=True)
        MAP.write_text(
            "\n".join(header + [f"{k}\t{v}" for k, v in sorted(rows.items())]) + "\n",
            encoding="utf-8",
        )
        print(f"[deb-deps] 写入 {MAP.relative_to(ROOT)}（{len(rows)} 条）")
        return 0

    missing = sorted(s for s in external if s not in mapping)
    if missing:
        print("[deb-deps] 以下 soname 没有对应包（补 packaging/linux/deb-deps.tsv）：", file=sys.stderr)
        for s in missing:
            print(f"  {s}", file=sys.stderr)
        return 1

    if floor is None and elfs:
        print("[deb-deps] 警告：没能从符号版本推导 glibc 下限，Depends 将只有裸 libc6", file=sys.stderr)
    packages = sorted({mapping[s] for s in external} - {"libc6"})
    head = f"libc6 (>= {floor})" if floor else "libc6"
    print(", ".join([head, *packages]))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
