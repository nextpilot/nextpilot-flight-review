"""子进程执行 —— tools 里起外部命令的唯一落点。

域脚本不直调 ``subprocess``：编码策略、退出码归一、时间预算、子进程环境都在这
一处施加，调用方只说"这是什么活、额外要哪个变量"。

    环境    make_child_env()   受管 bin 前置 + 额外变量一次拼好，调用方不抄全量 env
    执行    run()         通用：UTF-8 解码永不崩，缺命令 127、超时 124，调用方只看退出码
    落盘    run_logged()  日志落盘 + 同上归一，失败打尾部 30 行
    探测    probe()       只取一次输出，失败返回 None 不抛，秒级预算

时间预算按语义给（``BUDGETS``），调用方不写数字；确需精确控制仍可直接给 ``timeout``。
"""

from __future__ import annotations

import os
import re
import subprocess
import sys
from collections.abc import Mapping, Sequence
from pathlib import Path

from . import env as envmod

#: 时间预算：调用方说"这是哪类活"，秒数只在这里定义，组件不写数字。
BUDGETS = {
    "probe": 30,  # 取版本号这类秒级探测
    "rustup": 120,  # rustup-init 自身下载与自检
    "download": 600,  # 单个大包（Qt / pbs）
    "install": 900,  # aqt / rustup / pip / venv 这类安装器整段
}

#: 探测命令的时间预算：取版本号这种秒级操作，卡住就换下一个候选。
PROBE_TIMEOUT = BUDGETS["probe"]

#: 调用方要给返回值 / 异常 / 合流写类型时用这几个名字，不必各自 import subprocess。
CompletedProcess = subprocess.CompletedProcess
CalledProcessError = subprocess.CalledProcessError
TimeoutExpired = subprocess.TimeoutExpired
#: ``stderr=STDOUT``：把子进程 stderr 合到 stdout（落日志时用）。
STDOUT = subprocess.STDOUT


def make_child_env(
    *,
    prepend: Sequence[Path | str] = (),
    extra: Mapping[str, str] | None = None,
    base: Mapping[str, str] | None = None,
) -> dict[str, str]:
    """子进程环境：``os.environ`` 副本 + 受管 bin 前置 + 调用方额外要的变量。

    「某个执行需要特定环境变量」（python 目录、Qt bin、ninja…）只在这里拼一次：
    调用方给 ``prepend`` / ``extra``，不自己抄一份全量 env。``base`` 用于在别人
    已经拼好的环境上加（构建域把配置声明的变量作为 base 传进来）。
    """
    values = dict(base if base is not None else os.environ)
    dirs = [*_managed_bin_dirs(), *[str(p) for p in prepend]]
    if dirs:
        values["PATH"] = envmod.merge_path(dirs, values.get("PATH", ""))
    if extra:
        values.update({key: str(value) for key, value in extra.items() if value != ""})
    return values


def _managed_bin_dirs() -> list[str]:
    """受管 bin 目录；环境根算不出来（无 HOME 的极简环境）时返回空表，不抛。"""
    try:
        return [str(d) for d in envmod.get_bin_dirs()]
    except (OSError, RuntimeError, ValueError):
        return []


def run(cmd: Sequence[Path | str], **kwargs) -> subprocess.CompletedProcess:
    """跑一条命令并返回 CompletedProcess（不吞退出码、不解析输出）。

    Windows 中文控制台的子进程（reg.exe、本地化 git 等）按 ANSI 码页输出，
    ``text=True`` 默认按 utf-8 解码会 UnicodeDecodeError。统一 utf-8 + replace：
    解码永不崩，非 ASCII 尾巴变替换符（探测/拼路径只吃 ASCII）。确实按 ANSI 码页
    输出的（``cmd /c *.bat``）用 ``codec=`` 指定，编码策略只在这一处。

    ``env`` 不传时按 ``make_child_env()`` 拼（受管 bin 已前置）；``root=`` 是 ``cwd=`` 的
    别名，调用方给仓库根即可。

    起不来也归一成退出码：缺命令 127、超时 124——调用方只判 ``returncode``，
    不必各自写 try/except（这两条与 ``run_logged`` 同一口径）。
    """
    argv = [str(c) for c in cmd]
    if kwargs.pop("dry_run", False):
        print(f"[dry-run] {' '.join(argv)}")
        return subprocess.CompletedProcess(argv, 0)
    if "log" in kwargs or "budget" in kwargs:
        # 落盘与语义预算只在 run_logged 里实现，run 不做第二份。
        return run_logged(argv, **kwargs)
    if kwargs.get("env") is None:
        kwargs["env"] = make_child_env()
    if "root" in kwargs:
        kwargs.setdefault("cwd", kwargs.pop("root"))
    codec = kwargs.pop("codec", None)
    if codec:
        kwargs["text"] = True
        kwargs["encoding"] = codec
        kwargs["errors"] = "replace"
    elif kwargs.get("text"):
        kwargs.setdefault("encoding", "utf-8")
        kwargs.setdefault("errors", "replace")
    try:
        return subprocess.run(argv, **kwargs)
    except FileNotFoundError:
        return _aborted(argv, 127, f"缺少命令：{argv[0]}", quiet=bool(kwargs.get("capture_output")))
    except subprocess.TimeoutExpired:
        return _aborted(argv, 124, f"超时：{kwargs.get('timeout')}s", quiet=bool(kwargs.get("capture_output")))


def _aborted(cmd: list[str], rc: int, message: str, *, quiet: bool) -> subprocess.CompletedProcess:
    """子进程根本没跑起来时的结果：原因同时进 stderr，给调用方一个带退出码的空结果。

    ``quiet`` 用于已经 ``capture_output`` 的调用方——原因已在 ``stderr`` 里，
    再由调用方决定要不要打，避免同一句话印两遍。
    """
    if not quiet:
        print(message, file=sys.stderr)
    return subprocess.CompletedProcess(cmd, rc, stdout="", stderr=message)


def probe(cmd: Sequence[Path | str], *, timeout: int = PROBE_TIMEOUT, codec: str | None = None) -> str | None:
    """跑命令取 stdout；报错或超时返回 None（探测用，不抛异常打断体检）。"""
    try:
        result = run(cmd, capture_output=True, text=True, timeout=timeout, codec=codec)
        return result.stdout.strip() or None
    except (OSError, subprocess.TimeoutExpired):
        return None


def capture_output(cmd: Sequence[Path | str]) -> str | None:
    """``probe`` 的旧名，保留给既有调用方。"""
    return probe(cmd)


def parse_version_output(cmd: Sequence[Path | str], pattern: str, group: int = 1) -> str | None:
    """跑 cmd 后用正则从输出里抠版本号，匹配不到返回 None。"""
    out = probe(cmd)
    if not out:
        return None
    m = re.search(pattern, out, re.M)
    return m.group(group) if m else None


def run_logged(
    cmd: Sequence[Path | str],
    *,
    root: Path | None = None,
    log: Path | None = None,
    budget: str | None = None,
    timeout: int | None = None,
    env: Mapping[str, str] | None = None,
    capture_output: bool = False,
    text: bool = True,
    check: bool = False,
    codec: str | None = None,
    **kwargs,
) -> subprocess.CompletedProcess:
    """跑一条命令。给了 ``log`` 就整段落到该文件，否则按 capture_output 决定去向。

    ``budget`` 是语义时间预算（见 ``BUDGETS``）：调用方只说这是"安装"还是"探测"，
    秒数不出这一层；确需精确控制时仍可直接给 ``timeout``。
    """
    if budget is not None:
        if budget not in BUDGETS:
            raise ValueError(f"未知时间预算 {budget!r}，可用：{sorted(BUDGETS)}")
        timeout = BUDGETS[budget]
    cmd = [str(c) for c in cmd]
    cwd = root or kwargs.pop("cwd", None) or Path.cwd()
    if env is None:
        env = make_child_env()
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
        # text 与 encoding/errors 必须一起给：subprocess 的 overload 认字面量，
        # 拼成字典再展开就只剩一份口径（`text=True` 时 UTF-8 + replace 永不崩）。
        if text:
            result = subprocess.run(
                cmd,
                cwd=cwd,
                env=env,
                capture_output=capture_output,
                text=True,
                encoding=codec or "utf-8",
                errors="replace",
                timeout=timeout,
                check=check,
                **kwargs,
            )
        else:
            result = subprocess.run(
                cmd,
                cwd=cwd,
                env=env,
                capture_output=capture_output,
                text=False,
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


__all__ = [
    "BUDGETS",
    "CalledProcessError",
    "CompletedProcess",
    "PROBE_TIMEOUT",
    "STDOUT",
    "TimeoutExpired",
    "capture_output",
    "make_child_env",
    "parse_version_output",
    "probe",
    "run",
    "run_logged",
]
