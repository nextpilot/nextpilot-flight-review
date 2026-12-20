#!/usr/bin/env python3
"""第三方许可台账校验：登记、文件、打包入口三处一致。"""

from __future__ import annotations

import argparse
import filecmp
import re
import sys
from pathlib import Path

# tools/ 进 sys.path：检查器模板在 runtime 底座里，脚本方式直跑也能 import。
_TOOLS = Path(__file__).resolve().parents[1]
if str(_TOOLS) not in sys.path:
    sys.path.insert(0, str(_TOOLS))

from runtime.checker import Checker  # noqa: E402
from runtime.result import Result, failed, passed  # noqa: E402
from runtime.scope import Context  # noqa: E402

NOTICES = "THIRD_PARTY_NOTICES.md"
LIC_DIR = "licenses"


class Licenses(Checker):
    """第三方许可台账：登记表、许可文件、打包入口三处一致。"""

    name = "licenses"
    category = "guard"
    description = "第三方许可台账校验：登记、文件、打包入口三处一致"
    stages = ("push", "ci")

    def check(self, ctx: Context, args: argparse.Namespace) -> Result:
        root = ctx.root
        problems: list[str] = []

        def bad(message: str) -> None:
            print(f"[licenses] 失败：{message}", file=sys.stderr)
            problems.append(message)

        notices = root / NOTICES
        lic_dir = root / LIC_DIR
        if not notices.is_file():
            bad(f"缺 {NOTICES}")
        if not (root / "LICENSE").is_file():
            bad("缺 LICENSE")
        if not lic_dir.is_dir():
            bad(f"缺 {LIC_DIR}/")

        referenced = (
            sorted(set(re.findall(rf"{LIC_DIR}/[A-Za-z0-9._+-]+\.txt", notices.read_text(encoding="utf-8"))))
            if notices.is_file()
            else []
        )
        if not referenced:
            bad(f"{NOTICES} 里没有任何 {LIC_DIR}/*.txt 引用")
        else:
            for rel in referenced:
                if not (root / rel).is_file():
                    bad(f"表里登记但文件不存在：{rel}")

        if lic_dir.is_dir():
            for path in sorted(lic_dir.glob("*.txt")):
                rel = f"{LIC_DIR}/{path.name}"
                if rel not in referenced:
                    bad(f"未登记进 {NOTICES}：{rel}")

        pair = [
            ("src/3rdparty/ads/LICENSE", f"{LIC_DIR}/LGPL-2.1-ADS.txt"),
            ("src/3rdparty/saribbon/LICENSE", f"{LIC_DIR}/MIT-SARibbon.txt"),
            ("src/3rdparty/mavlink/COPYING", f"{LIC_DIR}/MAVLink-COPYING.txt"),
        ]
        for src_rel, dst_rel in pair:
            src = root / src_rel
            dst = root / dst_rel
            if not src.is_file():
                bad(f"缺上游许可文件：{src_rel}")
            elif not dst.is_file():
                bad(f"缺许可副本：{dst_rel}")
            elif not filecmp.cmp(src, dst, shallow=False):
                bad(f"{dst_rel} 与 {src_rel} 不一致（上游许可变了要重新拷一份）")

        for rel in [
            "tools/pack/pack-linux.sh",
            "tools/pack/pack-deb.sh",
            "tools/pack/pack-appimage.sh",
            "tools/pack/pack-windows.ps1",
            "tools/pack/pack-macos.sh",
        ]:
            path = root / rel
            if not path.is_file():
                bad(f"缺打包脚本：{rel}")
                continue
            text = path.read_text(encoding="utf-8", errors="replace")
            if not re.search("LICENSE", text):
                bad(f"{rel} 没把 LICENSE 放进产物")
            if not re.search("licenses", text):
                bad(f"{rel} 没把 licenses/ 放进产物")
            if not re.search("THIRD_PARTY_NOTICES", text):
                bad(f"{rel} 没把 {NOTICES} 放进产物")

        nsi = root / "packaging/windows/installer.nsi"
        if not nsi.is_file():
            bad("缺 packaging/windows/installer.nsi")
        else:
            text = nsi.read_text(encoding="utf-8", errors="replace")
            if not re.search("MUI_PAGE_LICENSE", text):
                bad("packaging/windows/installer.nsi 缺许可页（MUI_PAGE_LICENSE）")
            if not re.search(r'File /r "\$\{STAGE\}', text):
                bad("packaging/windows/installer.nsi 的 Section 没有整目录安装 Stage（licenses/ 会漏）")

        if problems:
            return failed(f"{len(problems)} 处不一致")
        count = len(list(lic_dir.glob("*.txt"))) if lic_dir.is_dir() else 0
        return passed(f"{count} 份许可文本，表/目录/打包入口三处一致")


if __name__ == "__main__":
    raise SystemExit(Licenses().main())
