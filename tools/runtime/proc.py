"""子进程执行封装 —— 统一「日志落盘 / 超时 / 缺命令 / 失败只看尾部」。

缺命令归一为 127、超时归一为 124（与 shell 习惯一致），调用方按退出码判结果。
"""

from __future__ import annotations

import subprocess
import sys
from pathlib import Path


def run(
    cmd: list[str],
    *,
    root: Path | None = None,
    log: Path | None = None,
    timeout: int | None = None,
    env: dict[str, str] | None = None,
    capture_output: bool = False,
    text: bool = True,
    check: bool = False,
    **kwargs,
) -> subprocess.CompletedProcess:
    """跑一条命令。给了 ``log`` 就整段落到该文件，否则按 capture_output 决定去向。"""
    cwd = root or Path.cwd()
    if log is not None:
        log.parent.mkdir(parents=True, exist_ok=True)
        with log.open("wb") as handle:
            try:
                return subprocess.run(
                    cmd,
                    cwd=cwd,
                    env=env,
                    stdout=handle,
                    stderr=subprocess.STDOUT,
                    timeout=timeout,
                    check=check,
                    **kwargs,
                )
            except FileNotFoundError:
                handle.write(f"缺少命令：{cmd[0]}\n".encode())
                return subprocess.CompletedProcess(cmd, 127)
            except subprocess.TimeoutExpired:
                handle.write(f"超时：{timeout}s\n".encode())
                return subprocess.CompletedProcess(cmd, 124)

    try:
        result = subprocess.run(
            cmd,
            cwd=cwd,
            env=env,
            capture_output=capture_output,
            text=text,
            timeout=timeout,
            check=check,
            **kwargs,
        )
    except FileNotFoundError:
        print(f"缺少命令：{cmd[0]}", file=sys.stderr)
        return subprocess.CompletedProcess(cmd, 127)
    except subprocess.TimeoutExpired:
        print(f"超时：{timeout}s", file=sys.stderr)
        return subprocess.CompletedProcess(cmd, 124)
    if result.returncode and not capture_output:
        output = (result.stdout or "") + (result.stderr or "")
        lines = output.strip().splitlines()
        if lines:
            print("\n".join(lines[-30:]))
    return result
