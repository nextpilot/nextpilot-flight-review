"""setup.vscode：VSCode 挂载目标（终端 profile）。

只改用户级 settings.json 里的受管键，不碰仓库 .vscode/settings.json
（后者受版本控制，不能塞本机绝对路径）。
"""

from __future__ import annotations

import json
import os
import sys
from pathlib import Path

# tools/ 进 sys.path：脚本方式直跑与 psc 按包名加载都能 import 底座。
if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from runtime import log  # noqa: E402
from runtime.env import PLATFORM  # noqa: E402
from runtime.toolchain import ToolBase  # noqa: E402
from runtime.utilities import userconfig  # noqa: E402

PROFILE_NAME = "PlotScope Dev"


def get_user_settings() -> Path:
    """VSCode 用户级 settings.json。"""
    if PLATFORM.is_windows:
        return Path(os.environ.get("APPDATA", "")) / "Code" / "User" / "settings.json"
    return Path.home() / ".config" / "Code" / "User" / "settings.json"


class VscodeMount(ToolBase):
    """VSCode：注册一个加载 env 的默认终端 profile。"""

    name = "vscode"
    visible = False

    def mount(self) -> None:
        """打开终端即加载 env.ps1；只改受管键，幂等。

        CMake Tools 由用户在已备好环境的终端里启动，或直接用终端跑 cmake；
        不往用户设置里灌 MSVC 全量环境，避免影响其它工作区。
        """
        f = get_user_settings()
        profile_key = (
            "terminal.integrated.profiles.windows" if PLATFORM.is_windows else "terminal.integrated.profiles.linux"
        )
        default_key = (
            "terminal.integrated.defaultProfile.windows"
            if PLATFORM.is_windows
            else "terminal.integrated.defaultProfile.linux"
        )
        if PLATFORM.is_windows:
            # 用实际环境根，兼容 PS_DEPS_ROOT 自定义；单引号字面量避免路径注入。
            env_ps1 = userconfig.quote_ps(str(self.root / "env.ps1"))
            command = f"$p = {env_ps1}; if (Test-Path $p) {{ . $p }}"
            profile = {"path": "powershell.exe", "args": ["-NoLogo", "-NoExit", "-Command", command]}
        else:
            profile = {"path": "bash", "args": ["-l"]}
        cur: dict = {}
        if f.is_file():
            try:
                cur = json.loads(f.read_text(encoding="utf-8"))
                if not isinstance(cur, dict):
                    raise ValueError("顶层非对象")
            except (OSError, ValueError) as e:
                log.info(f"{f} 解析失败（{e}），跳过 VSCode 终端注册，请手动加 profile: {PROFILE_NAME}")
                return
        profiles = cur.get(profile_key)
        if not isinstance(profiles, dict):
            profiles = {}
        profiles[PROFILE_NAME] = profile
        cur[profile_key] = profiles
        if not cur.get(default_key):
            cur[default_key] = PROFILE_NAME
        f.parent.mkdir(parents=True, exist_ok=True)
        text = json.dumps(cur, ensure_ascii=False, indent=2) + "\n"
        if not f.is_file() or f.read_text(encoding="utf-8") != text:
            userconfig.write(f, text, validate=lambda t: json.loads(t))
            log.info(f"VSCode 默认终端已注册：{f}")
        else:
            log.info(f"VSCode 配置已就位，跳过：{f}")
