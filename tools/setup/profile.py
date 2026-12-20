"""setup.profile：shell 启动文件挂载目标（.bashrc / $PROFILE）。

只在标记块内追加，块外一个字不动；重复调用不叠加，可卸载。
标记块里用实际环境根展开（根路径可覆盖，不硬编码 HOME）。
"""

from __future__ import annotations

import os
import sys
from pathlib import Path

# tools/ 进 sys.path：脚本方式直跑与 psc 按包名加载都能 import 底座。
if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from runtime import log, proc  # noqa: E402
from runtime.env import PLATFORM, find_command  # noqa: E402
from runtime.toolchain import ToolBase  # noqa: E402
from runtime.utilities import userconfig  # noqa: E402

#: 受管块的两行边界：块外一个字不改。
MARK_BEGIN = "# >>> ps-setup env >>>"
MARK_END = "# <<< ps-setup env <<<"


def get_powershell_profiles() -> list[Path]:
    """Windows PowerShell 与 pwsh 的 $PROFILE。不能只读进程里的 PROFILE：
    psc 常由 cmd / 入口壳拉起，那里没有 PROFILE 变量。"""
    found: list[Path] = []
    if os.environ.get("PROFILE"):
        found.append(Path(os.environ["PROFILE"]))
    for exe in ("powershell.exe", "pwsh.exe"):
        path = find_command(exe)
        if not path:
            continue
        out = proc.capture_output([path, "-NoProfile", "-Command", "$PROFILE"])
        if out:
            found.append(Path(out))
    if PLATFORM.is_windows and not found:
        # 兜底：Windows PowerShell 5.1 的固定位置（OneDrive 文档目录除外）。
        found.append(Path.home() / "Documents" / "WindowsPowerShell" / "Microsoft.PowerShell_profile.ps1")
    seen: set[str] = set()
    out_list: list[Path] = []
    for f in found:
        key = str(f).lower()
        if key not in seen:
            seen.add(key)
            out_list.append(f)
    return out_list


class ProfileMount(ToolBase):
    """shell 启动文件：Linux 写 .bashrc，Windows 写各 $PROFILE。"""

    name = "profile"
    visible = False

    def build_block(self, posix: bool) -> str:
        if posix:
            f = self.root / "env.sh"
            return f'{MARK_BEGIN}\n[ -f "{f}" ] && . "{f}"\n{MARK_END}\n'
        f = self.root / "env.ps1"
        return f'{MARK_BEGIN}\nif (Test-Path "{f}") {{ . "{f}" }}\n{MARK_END}\n'

    def mount(self) -> None:
        """往 shell 启动文件追加标记块，重复调用不会叠加。"""
        posix = not PLATFORM.is_windows
        targets = [Path.home() / ".bashrc"] if posix else get_powershell_profiles()
        block = self.build_block(posix)
        for f in targets:
            f.parent.mkdir(parents=True, exist_ok=True)
            text = f.read_text(encoding="utf-8", errors="ignore") if f.is_file() else ""
            if MARK_BEGIN in text:
                log.info(f"标记块已存在，跳过：{f}")
                continue
            userconfig.write(f, (text + "\n" + block) if text else block)
            log.info(f"已写入 {f}")
