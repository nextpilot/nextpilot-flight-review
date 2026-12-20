"""ccache：编译缓存，受管安装并把 CCACHE_* 策略落进 conf 目录。"""

from __future__ import annotations

import argparse
import os
import re
import shutil
import sys
import tempfile
from pathlib import Path

# tools/ 进 sys.path：脚本方式直跑与 psc 按包名加载都能 import 底座。
if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from runtime import env, log, proc  # noqa: E402
from runtime.env import PLATFORM, find_command  # noqa: E402
from runtime.toolchain import (  # noqa: E402
    DepsManifest,
    DownloadSources,
    ToolBase,  # noqa: E402
    fetch_artifact,  # noqa: E402
)


def conf_dir(root: Path | None = None) -> Path:
    """ccache 缓存目录：``CCACHE_DIR`` 覆盖，缺省 ``<root>/caches/ccache``。

    缓存不是安装物，卸载不碰它；``write_conf`` 是静态方法，所以这层拼装放在模块级。
    """
    base = env.get_deps_root() if root is None else Path(root)
    return Path(os.environ.get("CCACHE_DIR") or base / "caches" / "ccache")


class CcacheTool(ToolBase):
    name = "ccache"
    download_sources = DownloadSources(
        urls={"github": {"prefixes": ["https://gh-proxy.com/", "https://ghfast.top/", "https://ghproxy.net/"]}},
    )
    stage = "build"
    category = "cache"
    #: 缓存目录可由命令行给出（等价 -DCCACHE_DIR）。
    cli_flags = (("--ccache-dir", "ccache 缓存目录（等价 -DCCACHE_DIR；缺省 <root>/caches/ccache）", "CCACHE_DIR"),)
    prepare_key = "ccache"
    prepare_default = {
        "ok": False,
        "path": "",
        "dir": "",
        "probe": "skip",
        "hits_before": 0,
        "hits_after": 0,
        "reason": "",
    }

    #: ccache 自己的落点：toolchain/ccache 下分 bin（接线）/ libexec / lib（Linux 固化用）。
    @property
    def bin_dir(self) -> Path:
        return self.home / "bin"

    @property
    def libexec(self) -> Path:
        return self.home / "libexec"

    @property
    def lib(self) -> Path:
        return self.home / "lib"

    @property
    def conf_dir(self) -> Path:
        return conf_dir(self.root)

    def get_env_entries(self, row: dict | None = None) -> dict[str, str]:
        """只暴露缓存位置，策略一律写进 conf（conf 优先级低于环境变量）。"""
        return {"CCACHE_DIR": str(self.conf_dir)}

    def path_entries(self) -> list[Path]:
        """受管 bin（Windows 上是 ccache.exe 的接线目录）；系统 ccache 已在 PATH 上。"""
        return [self.bin_dir] if env.detect_source("ccache", self.root) == "managed" else []

    def config_files(self) -> list[Path]:
        return [self.conf_dir / "ccache.conf"]

    def prepare(self, row: dict, args: argparse.Namespace, messages: list[str], warnings: list[str]) -> dict:
        """ccache 这一段结论（可用性 + 实编命中）：门面只把它放进 JSON 的 ccache 键。"""
        state = self.get_configure_state(getattr(args, "cc", "") or None)
        if state["reason"]:
            messages.append(f"ccache：{state['reason']}")
        elif state["probe"] == "ok":
            messages.append(
                f"ccache 实测命中：hits {state['hits_before']} -> {state['hits_after']}（CCACHE_DIR={state['dir']}）"
            )
        return state

    def repair(self) -> None:
        """装完写纯策略 conf（手工定制过的不覆盖，迁移规则在 write_conf 里）。"""
        CcacheTool.write_conf(self.root)

    # ccache 的纯策略正文。用户可能手工改过（比如调 max_size），所以只有"内容与模板一致"
    # 时才重写；改过就保留，绝不静默覆盖。
    # depend_mode 按平台区分（IL2L1I）：MSVC 的依赖信息走 /showIncludes（stdout 文本），
    # 不是 GCC 的 -MD/.d；实测 direct hit 可能不回放包含链，Ninja depfile 缺头文件依赖，
    # 改接口头文件不触发重编 → 陈旧 TU 虚表槽位错位崩溃（IL2K1T）。正确性优先于命中速度。
    _CONF_COMMON_HEAD = (
        "# 由 psc repair 生成；纯策略，与路径无关。\n"
        "# 改这里对命令行 / IDE / CI 同时生效（不要用 shell export 覆盖）。\n"
        "max_size = 5G\n"
    )
    _CONF_DEPEND_GCC = (
        "# depend mode：用编译器 -MD 依赖信息判命中，跳过完整预处理（实测命中路径 90ms→65ms）。\n"
        "# GCC 支持；CMake 默认给 CXX 加 -MD -MT，无需额外参数。\n"
        "depend_mode = true\n"
    )
    _CONF_DEPEND_MSVC = (
        "# depend mode：MSVC 依赖信息走 /showIncludes（stdout 文本），不是 GCC 的 -MD/.d；\n"
        "# 实测该组合下 direct hit 可能不回放包含链：Ninja depfile 缺头文件依赖，\n"
        "# 改接口头文件不触发重编 → 陈旧 TU 虚表槽位错位崩溃（IL2K1T）。\n"
        "# 正确性优先于命中速度，Windows/MSVC 下显式关闭。\n"
        "depend_mode = false\n"
    )
    _CONF_COMMON_TAIL = (
        "# hash_dir=false：工作目录不进哈希。仅当源码用相对路径的 __FILE__ 时才有意义，\n"
        "# 本项目不用 __FILE__（已核查），设为 false 可让不同 CWD 的构建共享缓存。\n"
        "hash_dir = false\n"
        "# PCH 共存所需；源码不用 __TIME__/__DATE__，这两项无正确性风险。\n"
        "# 切勿加 include_file_mtime/ctime：会让改过头文件的 TU 命中旧缓存、编出过期代码。\n"
        "sloppiness = pch_defines,time_macros\n"
        "# 缓存压缩，省磁盘；ccache 4.x 默认已开，显式声明以求各版本一致。\n"
        "compression = true\n"
        "compression_level = 5\n"
    )
    # 平台化前的旧模板。已按它落盘的 conf 属于模板产物而非手工定制，
    # write_conf 据此自动迁移到新模板（否则老机器永远停在 depend_mode=true）。
    CONF_BODY_LEGACY = _CONF_COMMON_HEAD + _CONF_DEPEND_GCC + _CONF_COMMON_TAIL

    @staticmethod
    def conf_body(is_windows: bool) -> str:
        """按平台返回 ccache.conf 模板正文。is_windows 显式传参以便单测覆盖两分支。"""
        depend = CcacheTool._CONF_DEPEND_MSVC if is_windows else CcacheTool._CONF_DEPEND_GCC
        return CcacheTool._CONF_COMMON_HEAD + depend + CcacheTool._CONF_COMMON_TAIL

    @staticmethod
    def write_conf(root: Path, is_windows: bool | None = None) -> Path:
        """把纯策略写进 $CCACHE_DIR/ccache.conf（与路径无关、持久、所有入口共享）。
        与 shell 环境变量的分工：conf 承载 max_size/depend_mode/hash_dir/sloppiness 纯策略，
        shell 只暴露 CCACHE_DIR 物理位置；conf 优先级低于环境变量，shell 里绝不能 export 策略。
        is_windows 缺省取运行平台；测试显式传入以覆盖两分支。
        迁移规则：与目标模板一致 → 不动；与旧模板（CONF_BODY_LEGACY）一致 → 视为模板
        产物，重写为当前平台模板；与两代模板都不同 → 手工定制，保留不动。"""
        if is_windows is None:
            is_windows = PLATFORM.is_windows
        target = CcacheTool.conf_body(is_windows)
        d = conf_dir(root)
        conf = d / "ccache.conf"
        d.mkdir(parents=True, exist_ok=True)
        if conf.is_file():
            old = conf.read_text(encoding="utf-8", errors="ignore")
            if old.strip() == target.strip():
                return conf
            if old.strip() == CcacheTool.CONF_BODY_LEGACY.strip():
                conf.write_text(target, encoding="utf-8")
                log.info(f"ccache 策略随模板升级迁移（depend_mode 已平台化，IL2L1I）：{conf}")
                return conf
            log.info(f"保留已有 ccache 策略（与模板不同，视为手工定制）：{conf}")
            return conf
        conf.write_text(target, encoding="utf-8")
        log.info(f"已写入 ccache 策略 {conf}")
        return conf

    def detect_version(self, root: Path | None = None) -> str | None:
        """受管 ccache/bin 已在 PATH 最前，find_command 命中即受管版本，否则回落系统。"""
        which, _ = self.find_executable()
        return proc.parse_version_output([which, "--version"], r"ccache version (\S+)") if which else None

    def find_candidates(self) -> list[Path]:
        """scoop / chocolatey / 独立解压的 ccache 常不在 PATH（scoop 的 shims 才在）。"""
        if not PLATFORM.is_windows:
            return []
        out = [r / "ccache" / "ccache.exe" for r in PLATFORM.get_program_roots()]
        home = os.environ.get("USERPROFILE")
        if home:
            out.append(Path(home) / "scoop" / "shims" / "ccache.exe")
        pd = os.environ.get("ProgramData")
        if pd:
            out.append(Path(pd) / "chocolatey" / "bin" / "ccache.exe")
        return out

    def install(self) -> None:
        """Windows 用 GitHub 二进制；Linux 优先系统版本，再固化到持久目录。"""
        m = self.m
        exe, src = self.find_executable()
        if exe and src == "managed":
            log.info(f"ccache 已就位：{exe}")
            return
        if exe and PLATFORM.is_windows:
            # Windows 上机器里已经有一份达标的 ccache（scoop/choco/独立安装）就沿用，
            # 不再下载一份到 .ps-deps；Linux 仍按原设计把系统 ccache 固化进受管目录。
            v = proc.parse_version_output([exe, "--version"], r"ccache version (\S+)")
            if v and DepsManifest.is_version_match(v, m.get_tool_version("ccache")):
                log.info(f"ccache {v} 已就位（沿用本机安装）：{exe}")
                return
        if PLATFORM.is_windows:
            a = fetch_artifact(
                m,
                "ccache",
                into=self.home,
                sources=self.download_sources,
                os_name="windows",
                arch="x86_64",
                archive="zip",
                label="ccache",
            )
            ver = str(a["version"])
            inner = self.home / f"ccache-{ver}-windows-x86_64"
            if inner.is_dir():  # zip 带顶层目录：摊平到 toolchain/ccache
                for f_ in inner.iterdir():
                    shutil.move(str(f_), self.home / f_.name)
                inner.rmdir()
            # 接线目录：ccache/bin 在 PATH 最前，exe 必须落到这里探测才命中
            self.bin_dir.mkdir(parents=True, exist_ok=True)
            shutil.copy2(self.home / "ccache.exe", self.bin_dir / "ccache.exe")
            log.info(f"ccache {ver} 已就位：{self.bin_dir / 'ccache.exe'}")
            return
        # Linux：系统有 ccache 就固化（连依赖库一起拷，环境重置不丢）；没有则提示
        sys_cc = find_command("ccache")
        if not sys_cc:
            raise RuntimeError("缺 ccache：sudo apt-get install -y ccache 后重跑 install ccache")
        shutil.rmtree(self.home, ignore_errors=True)
        self.bin_dir.mkdir(parents=True)
        self.libexec.mkdir(parents=True)
        self.lib.mkdir(parents=True)
        shutil.copy2(sys_cc, self.libexec / "ccache-real")
        ldd = proc.capture_output(["ldd", sys_cc]) or ""
        for line in ldd.splitlines():
            mm = re.search(r"=> (/\S+)", line)
            if not mm:
                continue
            base = Path(mm.group(1)).name
            if re.match(r"libc\.so\.|libm\.so\.|ld-linux", base):
                continue
            src_l = Path(mm.group(1))
            if src_l.is_file():
                target = self.lib / base
                if not target.exists():
                    shutil.copy2(src_l, target)
        wrapper = self.bin_dir / "ccache"
        wrapper.write_text(
            "#!/bin/bash\n"
            'SELF_DIR=$(cd "$(dirname "$0")" && pwd)\n'
            'export LD_LIBRARY_PATH="$SELF_DIR/../lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"\n'
            'exec -a ccache "$SELF_DIR/../libexec/ccache-real" "$@"\n',
            encoding="utf-8",
        )
        wrapper.chmod(0o755)
        (self.libexec / "ccache-real").chmod(0o755)
        log.info(f"ccache 固化到 {self.home}")

    # ---------- 实编验收：拿 --print-stats 的命中数前后对比，确认真的命中而不是配了没用 ----------

    @staticmethod
    def _count_hits(ccache: str) -> int:
        """ccache 的累计命中次数（直连命中 + 预处理后命中）；拿不到统计就当 0。"""
        out = proc.capture_output([ccache, "--print-stats"])
        if not out:
            return 0
        hits = 0
        for key in ("direct_cache_hit", "preprocessed_cache_hit"):
            mm = re.search(key + r"\s+(\d+)", out)
            if mm:
                hits += int(mm.group(1))
        return hits

    @classmethod
    def _probe(cls, ccache: str, cc: str) -> dict:
        """用当前编译器实编两次验缓存：首次 CCACHE_RECACHE 强制写，第二次必须命中。

        只有 CMake 知道生成器最终选了哪个编译器，所以 cc 由门禁传进来。
        cl.exe 必须在 vcvars 环境里才能跑，configure 期没有那个环境，就如实标 skip
        （缓存目录与禁用开关仍照常校验），不假装通过。
        """
        if Path(cc).name.lower() in ("cl", "cl.exe", "clang-cl", "clang-cl.exe"):
            return {
                "probe": "skip",
                "hits_before": 0,
                "hits_after": 0,
                "reason": "cl.exe 需要 vcvars 环境，configure 期无法直接调用；命中情况留到首次编译验证",
            }
        before = cls._count_hits(ccache)
        with tempfile.TemporaryDirectory(prefix="ps-ccache-probe-") as tmp:
            src = Path(tmp) / "probe.c"
            src.write_text("int ps_ccache_probe(void) { return 0; }\n", encoding="utf-8")
            obj = Path(tmp) / ("probe.obj" if PLATFORM.is_windows else "probe.o")
            args = ["/c", f"/Fo{obj}"] if PLATFORM.is_windows else ["-c", "-o", str(obj)]
            env = dict(os.environ)
            env["CCACHE_RECACHE"] = "1"
            first = proc.run([ccache, cc, *args, str(src)], capture_output=True, text=True, env=env)
            if first.returncode != 0:
                tail = (first.stderr or first.stdout).strip()[:300]
                return {
                    "probe": "fail",
                    "hits_before": before,
                    "hits_after": before,
                    "reason": f"用 {cc} 编译探针失败：{tail}",
                }
            second = proc.run([ccache, cc, *args, str(src)], capture_output=True, text=True)
            if second.returncode != 0:
                tail = (second.stderr or second.stdout).strip()[:300]
                return {
                    "probe": "fail",
                    "hits_before": before,
                    "hits_after": before,
                    "reason": f"第二次编译探针失败：{tail}",
                }
        after = cls._count_hits(ccache)
        if after <= before:
            return {
                "probe": "fail",
                "hits_before": before,
                "hits_after": after,
                "reason": f"实测没有命中（hits {before} -> {after}）；查 CCACHE_DIR 权限与 CCACHE_DISABLE",
            }
        return {"probe": "ok", "hits_before": before, "hits_after": after, "reason": ""}

    def get_configure_state(self, cc: str | None) -> dict:
        """ccache 可用性结论：找得到 + 缓存目录可写 + 没被 CCACHE_DISABLE 关掉 + 有编译器时实编命中。

        找没找到由本类自己回答（get_resolved_path 就是同一份发现），导演只管把 cc 递进来。
        """
        path = self.get_resolved_path() or ""
        state = {
            "ok": False,
            "path": path,
            "dir": str(self.conf_dir),
            "probe": "skip",
            "hits_before": 0,
            "hits_after": 0,
            "reason": "",
        }
        if not path:
            state["reason"] = "未找到 ccache（psc install ccache）"
            return state
        disable = os.environ.get("CCACHE_DISABLE", "")
        if disable and disable != "0":
            state["reason"] = f"CCACHE_DISABLE={disable}，缓存被显式关闭"
            return state
        try:
            self.conf_dir.mkdir(parents=True, exist_ok=True)
            probe_file = self.conf_dir / ".ps-write-probe"
            probe_file.write_text("ok", encoding="utf-8")
            probe_file.unlink()
        except OSError as e:
            state["reason"] = f"CCACHE_DIR 不可写（{self.conf_dir}）：{e}"
            return state
        state["ok"] = True
        if cc:
            state.update(self._probe(path, cc))
            if state["probe"] == "fail":
                state["ok"] = False
        return state


if __name__ == "__main__":
    raise SystemExit(CcacheTool.main())
