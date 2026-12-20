"""受管注册表：组件装完留下的落点与注入项，落在环境根的 ``registry.json``。

**为什么有它**：env.sh / env.ps1 / 终端与编辑器入口以前由接线层逐个 import 具体组件去问
（qt 在哪、rust 的变量是什么），接线层因此认识业务，每加一个组件都要改接线层。改成
组件装完把自己那一条写进注册表，接线层只读表、按标记块落盘，不认识任何组件。

**它只存声明，不存事实**：条目里是"我落在哪、我该注入什么"，不是"我版本多少、能不能用"。
能不能用永远现探测（``psc doctor`` 只认实测），否则用户 apt remove 掉 cmake 后表还在，
拿旧数据骗人。表本身可删：删掉重跑 ``repair`` 按现场重建。

**条目形状**（所有字段可选，谁有谁写）::

    {
      "source": "managed",            # managed / system / scan / cache，决定同名键优先级
      "stage": "build",               # 与 ToolBase.stage 同值，决定 PATH 拼接顺序
      "artifact": "…/cmake",          # 落点：可执行文件或前缀目录（仅供展示与排查）
      "path": ["…/bin"],              # 要前置到 PATH 的目录
      "env": {"KEY": "VALUE"},        # 要导出的环境变量
      "env_pre_script": "…/vcvars64.bat",  # 注入前先 source 的环境脚本（Windows 编译器）
      "config": ["…/ccache.conf"],    # 本组件维护的配置文件（卸载按模板判断）
      "written_at": "2026-12-20T10:00:00"
    }
"""

from __future__ import annotations

import contextlib
import json
import os
import time
from datetime import datetime, timezone
from pathlib import Path

from runtime import env, log
from runtime.env import PLATFORM

from .core import STAGES

#: 表结构版本：改形状就加一，读到别的版本直接报错，不做猜测性兼容。
SCHEMA = 1

#: 同名环境键的优先级（数小者胜）：本工具装出来的 managed 最高，系统自带的最低。
#: 取值与 ``env.detect_source`` / ``ToolBase.find_executable`` 的产出同一套，不多造来源名。
SOURCE_ORDER = {"managed": 0, "scan": 1, "system": 2, "none": 3}

#: 表文件名：与环境根的 env.sh / .ps-setup.lock 同级（索引跟着环境根走，删根即干净）。
FILE = "registry.json"

#: 锁文件超过这个时长（秒）按上次中断的残留处理。
LOCK_STALE_AFTER = 7200


def _now() -> str:
    return datetime.now(timezone.utc).astimezone().isoformat(timespec="seconds")


def keep_known(kept: dict, entry: dict) -> dict:
    """逐段合并：这段这次没探到（空）而上次有，就沿用上次，不让一次采集失败清空环境。"""
    out = dict(entry)
    for key in ("artifact", "path", "env", "env_prepend", "env_pre_script", "config"):
        if not out.get(key) and kept.get(key):
            out[key] = kept[key]
    out["source"] = entry.get("source") or kept.get("source") or "managed"
    return out


def has_landing(entry: dict) -> bool:
    """这条有没有实际可注入的东西：没有就不必在表里留痕。"""
    return any(entry.get(k) for k in ("artifact", "path", "env", "env_prepend", "env_pre_script", "config"))


@contextlib.contextmanager
def lock_root(root: Path, timeout: float = 30.0, stale_after: int = LOCK_STALE_AFTER):
    """占住环境根：两个终端同时 install 会各自 rmtree 同一个 toolchain/<x>，最终装出半套。"""
    lock = Path(root) / ".ps-setup.lock"
    lock.parent.mkdir(parents=True, exist_ok=True)
    deadline = time.monotonic() + timeout
    fd = -1
    while fd < 0:
        try:
            fd = os.open(lock, os.O_CREAT | os.O_EXCL | os.O_WRONLY)
            os.write(fd, str(os.getpid()).encode())
        except FileExistsError:
            try:
                stale = time.time() - lock.stat().st_mtime > stale_after
                pid = lock.read_text(encoding="utf-8", errors="ignore").strip() or "?"
            except OSError:
                stale, pid = True, "?"
            if stale:
                log.info(f"清掉残留锁 {lock}（pid={pid}，超过 2 小时）")
                lock.unlink(missing_ok=True)
                continue
            if time.monotonic() > deadline:
                raise RuntimeError(
                    f"另一个 psc 正在操作 {root}（pid={pid}）；等它结束，或确认无进程后删 {lock}"
                ) from None
            time.sleep(0.5)
    try:
        yield
    finally:
        os.close(fd)
        lock.unlink(missing_ok=True)


class Registry:
    """注册表的读写与投影：只认条目字段，不认识任何具体组件。"""

    def __init__(self, root: Path):
        self.root = Path(root)
        self.path = self.root / FILE

    # ---------- 读写 ----------

    def read(self) -> dict:
        """整表读出；缺失当空表，坏表报错并给出恢复动作。"""
        if not self.path.is_file():
            return {"schema": SCHEMA, "tools": {}}
        try:
            data = json.loads(self.path.read_text(encoding="utf-8"))
        except (OSError, ValueError) as e:
            raise RuntimeError(f"注册表 {self.path} 读不出来（{e}）；它是可重建的索引，删掉后重跑 repair 即可") from e
        if not isinstance(data, dict):
            raise RuntimeError(f"注册表 {self.path} 顶层不是对象；删掉后重跑 repair 重建")
        schema = data.get("schema")
        if schema != SCHEMA:
            raise RuntimeError(f"注册表 {self.path} 的 schema={schema}，本工具只认 {SCHEMA}；删掉后重跑 repair 重建")
        tools = data.get("tools")
        if not isinstance(tools, dict):
            data["tools"] = {}
        return data

    def tools(self) -> dict[str, dict]:
        return dict(self.read()["tools"])

    def write(self, name: str, entry: dict) -> None:
        """写一条（装完 / 修完调用）：同键覆盖，原子落盘。"""
        data = self.read()
        data["tools"][name] = {**entry, "written_at": _now()}
        self._flush(data)

    def drop(self, name: str) -> None:
        """删一条（卸完调用）：实体删成功后调用，表与现场方向一致。"""
        data = self.read()
        if data["tools"].pop(name, None) is not None:
            self._flush(data)

    def replace_all(self, entries: dict[str, dict]) -> None:
        """整表替换：repair 对账用（补写扫到的、清掉落点已消失的）。"""
        self._flush({"schema": SCHEMA, "tools": entries})

    def _flush(self, data: dict) -> None:
        """临时文件 + 原子替换：写一半被杀也不会留下半张表。"""
        self.root.mkdir(parents=True, exist_ok=True)
        tmp = self.path.with_name(self.path.name + ".tmp")
        text = json.dumps(data, ensure_ascii=False, indent=2, sort_keys=True) + "\n"
        tmp.write_text(text, encoding="utf-8")
        os.replace(tmp, self.path)

    # ---------- 投影：给接线层用 ----------

    def get_ordered(self) -> list[tuple[str, dict]]:
        """按 stage 词表、再按组件名排：PATH 与变量的合并顺序因此可复现。"""
        items = list(self.tools().items())

        def key(item: tuple[str, dict]) -> tuple[int, str]:
            stage = item[1].get("stage") or ""
            return (STAGES.index(stage) if stage in STAGES else len(STAGES), item[0])

        return sorted(items, key=key)

    def get_path_list(self) -> list[str]:
        """所有组件贡献的 PATH 目录，按 stage 序去重保序（前面的优先命中）。"""
        out: list[str] = []
        for _, entry in self.get_ordered():
            for d in entry.get("path") or []:
                if d and d not in out:
                    out.append(str(d))
        return out

    def get_env_map(self) -> dict[str, str]:
        """合并后的环境变量：同名键按 source 优先级，同优先级后写的胜。"""
        out: dict[str, str] = {}
        rank: dict[str, int] = {}
        for _name, entry in self.get_ordered():
            level = SOURCE_ORDER.get(str(entry.get("source") or "managed"), 9)
            for key, value in (entry.get("env") or {}).items():
                if key in rank and rank[key] < level:
                    continue  # 已由更高优先级的条目给出（如命令行的 -D 值）
                out[str(key)] = str(value)
                rank[key] = level
        return out

    def env_prepend(self) -> dict[str, list[str]]:
        """要前置到已有变量（CMAKE_PREFIX_PATH / LD_LIBRARY_PATH）的片段。

        生成物里写成 ``<片段>${VAR:+:${VAR}}``：不把用户当时的整条变量固化进去。
        """
        out: dict[str, list[str]] = {}
        for _, entry in self.get_ordered():
            for key, values in (entry.get("env_prepend") or {}).items():
                bucket = out.setdefault(str(key), [])
                for value in values or []:
                    if str(value) and str(value) not in bucket:
                        bucket.append(str(value))
        return out

    def get_pre_scripts(self) -> list[str]:
        """注入前要先 source 的环境脚本（Windows 编译器就要 vcvars）。"""
        out: list[str] = []
        for _, entry in self.get_ordered():
            script = entry.get("env_pre_script")
            if script and str(script) not in out:
                out.append(str(script))
        return out

    # ---------- 渲染：env.sh / env.ps1 / env.bat ----------

    def _sh_value(self, value: str) -> str:
        """环境根内的路径写成 ``$PS_DEPS_ROOT/...``：整根拷到别处也不用改生成物。"""
        return '"' + self._relative(value, "/") + '"'

    def _ps_value(self, value: str) -> str:
        return '"' + self._relative(value, "\\", ref="$env:PS_DEPS_ROOT") + '"'

    def _sh_unquoted(self, value: str | Path) -> str:
        """前置片段在双引号串里已经包住，这里只做根路径替换。"""
        return self._relative(value, "/")

    def _ps_unquoted(self, value: str | Path) -> str:
        return self._relative(value, "\\", ref="$env:PS_DEPS_ROOT")

    def _relative(self, value: str | Path, sep: str, ref: str = "$PS_DEPS_ROOT") -> str:
        """环境根内的路径换成 ``ref`` 引用（三种方言各传各的标记），根外的原样返回。"""
        value = str(value)
        prefix = str(self.root)
        if value == prefix:
            return ref
        if value.startswith(prefix + os.sep) or value.startswith(prefix + "/"):
            rest = value[len(prefix) :].replace("\\", "/").replace("/", sep)
            return ref + rest
        return value.replace("\\", "/") if sep == "/" else value

    def get_path_head(self) -> list[str]:
        """PATH 前置片段：受管 bin + 组件声明的目录，三种方言共用同一份顺序。"""
        return [str(d) for d in (env.get_managed_bin(self.root), *self.get_path_list())]

    def render_env_sh(self) -> str:
        """POSIX shell 版：PATH 只前置受管片段，不固化用户当时的整条 PATH。"""
        head = ":".join(self._sh_unquoted(d) for d in self.get_path_head())
        lines = [
            "# 由 tools/setup 生成（注册表 registry.json 的投影）；改这里会被下次 install / repair 覆盖。",
            "# 同一个 shell 里重复 source 只在首次生效，不层层追加 PATH。",
            'if [ -z "${PS_DEPS_ENV_LOADED:-}" ]; then',
            f'  export PS_DEPS_ROOT="{self.root}"',
            f'  export PATH="{head}:$PATH"',
        ]
        for key, value in self.get_env_map().items():
            lines.append(f"  export {key}={self._sh_value(value)}")
        for key, values in self.env_prepend().items():
            head = ":".join(self._sh_unquoted(v) for v in values)
            lines.append(f'  export {key}="{head}${{{key}:+:${key}}}"')
        lines += ["  export PS_DEPS_ENV_LOADED=1", "fi", ""]
        return "\n".join(lines)

    def render_env_ps1(self) -> str:
        """PowerShell 版：注入受管 PATH 与变量（编译器变量已是最终值，不再 call vcvars）。"""
        head = ";".join(self._ps_unquoted(d) for d in self.get_path_head())
        lines = [
            "# 由 tools/setup 生成（注册表 registry.json 的投影）；改这里会被下次 install / repair 覆盖。",
            "# 同一个会话里重复加载只生效一次，不层层追加 PATH。",
            "if (-not $env:PS_DEPS_ENV_LOADED) {",
            f'  $env:PS_DEPS_ROOT = "{self.root}"',
            f'  $env:PATH = "{head};" + $env:PATH',
        ]
        for key, value in self.get_env_map().items():
            lines.append(f"  $env:{key} = {self._ps_value(value)}")
        for key, values in self.env_prepend().items():
            prep = ";".join(self._ps_unquoted(v) for v in values)
            lines.append(f'  $env:{key} = "{prep}" + $(if ($env:{key}) {{ ";" + $env:{key} }} else {{ "" }})')
        lines += ['  $env:PS_DEPS_ENV_LOADED = "1"', "}", ""]
        return "\n".join(lines)

    def _cmd_unquoted(self, value: str | Path) -> str:
        """cmd 的 set "K=V" 已经把值包在引号里，值本身不能再带引号。"""
        return self._relative(value, "\\", ref="%PS_DEPS_ROOT%")

    def render_env_bat(self) -> str:
        """cmd 版：先 call 环境脚本（vcvars 只能这样拿到），再叠加受管 PATH 与变量。"""
        lines = [
            "@echo off",
            "rem 由 tools/setup 生成（注册表 registry.json 的投影）；cmd 用 call 引入。",
            "if defined PS_DEPS_ENV_LOADED goto :eof",
        ]
        for script in self.get_pre_scripts():
            lines.append(f'call "{script}" >nul 2>&1')
        lines.append(f'set "PS_DEPS_ROOT={self.root}"')
        head = ";".join(self._cmd_unquoted(d) for d in self.get_path_head())
        lines.append(f'set "PATH={head};%PATH%"')
        for key, value in self.get_env_map().items():
            lines.append(f'set "{key}={self._cmd_unquoted(value)}"')
        for key, values in self.env_prepend().items():
            prep = ";".join(self._cmd_unquoted(v) for v in values)
            lines.append(f'set "{key}={prep};%{key}%"')
        lines.append("set PS_DEPS_ENV_LOADED=1")
        return "\r\n".join(lines) + "\r\n"

    def write_env_files(self) -> list[Path]:
        """把 env 文件写全：sh 全平台，ps1/bat 只在 Windows 有意义。"""
        self.root.mkdir(parents=True, exist_ok=True)
        out: list[Path] = []
        targets = [(self.root / "env.sh", self.render_env_sh(), "utf-8")]
        if PLATFORM.is_windows:
            targets += [
                (self.root / "env.ps1", self.render_env_ps1(), "utf-8-sig"),
                (self.root / "env.bat", self.render_env_bat(), "utf-8"),
            ]
        for path, text, encoding in targets:
            tmp = path.with_name(path.name + ".tmp")
            tmp.write_text(text, encoding=encoding)
            os.replace(tmp, path)
            out.append(path)
        return out

    def summary(self) -> str:
        """一行摘要：给 repair / install 的收尾日志用。"""
        tools = self.tools()
        return f"注册表 {self.path}（{len(tools)} 条：{'、'.join(sorted(tools)) or '空'}）"

    def log_state(self) -> None:
        log.info(self.summary())

    # ---------- 对账：repair 按现场重写一遍 ----------

    def reconcile(self, tools) -> None:
        """按现场重写每条：装过的补写、落点没了的清掉、旧的覆盖成最新。

        注册表是"落点索引"不是状态库，所以只用当前探测结果重建——它随时可删可重跑。
        例外：这一段探测不到（典型是 vcvars 采集失败）就沿用上次的值，不把可用配置写坏。
        """
        old = self.tools()
        fresh: dict[str, dict] = {}
        for tool in tools:
            if not tool.visible:
                continue
            row = tool.resolve()
            if row["source"] == "none" and not row["ok"]:
                continue  # 这台机器上没有它，别在表里留一条指向空气的落点
            entry = tool.describe()
            kept = old.get(tool.name)
            if not kept:
                if has_landing(entry):
                    fresh[tool.name] = entry
                continue
            if not has_landing(entry):
                log.info(f"{tool.name}：本次探测不到注入项，保留注册表里上次的条目")
                fresh[tool.name] = kept
                continue
            fresh[tool.name] = keep_known(kept, entry)
        self.replace_all(fresh)
        self.log_state()
