"""取产物：探源、按源取字节、sha256 校验、低速中止。

时间预算只有一份：``proc.BUDGETS``（``probe`` / ``download`` / ``rustup`` / ``install``），
调用方说预算名，不传秒数。解包不在这里（见 ``archive.py``），产物与文件的对应也不在
这里（见 ``toolchain/artifacts.py``）——本模块只把字节从网络搬到本地并确认搬对了。

全是无状态辅助，模块级函数即可。按清单取受管产物在 ``toolchain/artifacts.py``。
"""

from __future__ import annotations

import hashlib
import os
import tempfile
import time
import urllib.request
from pathlib import Path

from runtime import log
from runtime.proc import BUDGETS

CONNECT_TIMEOUT = 10.0  # 建连上限：连不上就该立刻换源


def _probe_url(url: str, timeout: float = 6.0) -> bool:
    """只探可达性，不下载正文。"""
    try:
        req = urllib.request.Request(url, method="HEAD")
        with urllib.request.urlopen(req, timeout=timeout) as r:
            return 200 <= r.status < 300
    except Exception:
        try:  # 个别源对 HEAD 返回异常，退化为小范围 GET
            req = urllib.request.Request(url, headers={"Range": "bytes=0-0"})
            with urllib.request.urlopen(req, timeout=timeout) as r:
                return 200 <= r.status < 400
        except Exception:
            return False


def fetch_file(
    url: str,
    dest: Path,
    *,
    sha256: str = "",
    budget: str = "download",
    label: str = "",
    speed_limit: float = 10240.0,
    speed_time: float = 30.0,
) -> Path:
    """按完整 URL 取一个文件：sha256 校验 + 低速中止。

    speed_limit/speed_time：speed_time 秒内平均吞吐 < speed_limit B/s 视为镜像假死
    （连上但不出数据），立即中止换下一源——语义对齐 bash 的
    ``curl --speed-limit 10240 --speed-time 30``；另有 ``BUDGETS[budget]`` 的硬上限。
    """
    dest.parent.mkdir(parents=True, exist_ok=True)
    # 临时名必须唯一：两个进程同时下同一个文件（多终端 / CI 矩阵）时，
    # 固定的 .part 会互相覆盖，落到 dest 的可能是另一个人写了一半的内容。
    fd, tmp_name = tempfile.mkstemp(prefix=f".{dest.name}.", suffix=".part", dir=str(dest.parent))
    os.close(fd)
    tmp = Path(tmp_name)
    start = time.monotonic()
    last = start
    got = 0
    max_time = BUDGETS[budget]
    try:
        with urllib.request.urlopen(url, timeout=CONNECT_TIMEOUT) as r, open(tmp, "wb") as f:
            while True:
                chunk = r.read(65536)
                if not chunk:
                    break
                f.write(chunk)
                got += len(chunk)
                now = time.monotonic()
                if now - start > max_time:
                    raise TimeoutError(f"下载超时（>{max_time:.0f}s）：{url}")
                if now - last >= speed_time:
                    n_windows = int((now - start) / speed_time)
                    if got < speed_limit * speed_time * max(n_windows, 1):
                        raise TimeoutError(f"镜像假死（{speed_time:.0f}s 平均 <{speed_limit:.0f}B/s）：{url}")
                    last = now
    except BaseException:
        tmp.unlink(missing_ok=True)
        raise
    if sha256:
        got_sha = get_sha256(tmp)
        if got_sha != sha256:
            tmp.unlink(missing_ok=True)
            raise ValueError(f"sha256 不符：want={sha256} got={got_sha}")
    tmp.replace(dest)
    if label:
        log.info(f"{label} 下载成功：{url}")
    return dest


def fetch_from_sources(
    sources: list[str],
    rel: str,
    dest: Path,
    sha256: str = "",
    label: str = "",
    attempts: int = 2,
    budget: str = "download",
) -> str:
    """逐个源取产物，返回成功的那个源；全失败才抛错。空串表示直连无前缀。

    同一源先试两次（瞬时 5xx / 连接被重置很常见）：哈希不符不重试——那是包本身
    不对，重下同一地址只会浪费时间。attempts=1 给"只要算哈希"的巡检用：不重试、
    不打成功日志，失败信息也压成一行。
    """
    for base in sources:
        url = (base.rstrip("/") + "/" + rel) if base else rel
        for attempt in range(1, attempts + 1):
            try:
                fetch_file(url, dest, sha256=sha256, budget=budget)
                if label:
                    log.info(f"{label} 下载成功：{base or '直连'}")
                return base
            except ValueError as e:  # 含 sha256 不符：换源，不在同一地址重试
                log.info(f"{label} 源失败：{e}" if label else f"  源失败（{base or '直连'}）：{e}")
                break
            except (OSError, TimeoutError) as e:
                if label:
                    log.info(f"{label} 第 {attempt} 次失败：{e}")
                else:
                    log.info(f"  源失败（{base or '直连'}）：{e}")
                if attempt < attempts:
                    time.sleep(1)
    raise RuntimeError(f"{(label + ' ') if label else ''}下载失败（所有源均不可用）：{rel}")


def get_sha256(path: Path) -> str:
    """整文件 sha256（分块读，大包不撑内存）。"""
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def test_reachable(base: str, rel: str = "") -> bool:
    """这条基址（可选带一段相对路径）通不通；空串表示直连无前缀，直接判假。"""
    url = (base.rstrip("/") + "/" + rel.lstrip("/")) if rel else base
    return bool(url) and _probe_url(url)
