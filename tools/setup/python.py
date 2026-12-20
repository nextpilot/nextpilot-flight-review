"""python：受管 CPython（pbs）与 venv，requirements.txt 是版本唯一源。"""

from __future__ import annotations

import json
import os
import re
import shutil
import sys
from pathlib import Path

# tools/ 进 sys.path：脚本方式直跑与 psc 按包名加载都能 import 底座。
if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from runtime import log, proc  # noqa: E402
from runtime.env import PLATFORM, REPO  # noqa: E402
from runtime.toolchain import (  # noqa: E402  # noqa: E402
    DepsManifest,
    DownloadSources,
    ToolBase,  # noqa: E402
    fetch_artifact,  # noqa: E402
)
from runtime.utilities.fetch import test_reachable  # noqa: E402


class PythonTool(ToolBase):
    name = "python"
    detect_name = "python" if PLATFORM.is_windows else "python3"
    # python-build-standalone（pbs）：CPython 官方独立构建，钉死构建标识跨机器一致。
    # 入口壳直接下载解压（系统自带 tar），不碰系统 Python、可整体卸载。
    download_sources = DownloadSources(
        urls={
            # pbs 受管解释器下载：完整 base（拼 /<tag>/<file> 即最终 URL）
            "python": {
                "official": "https://github.com/astral-sh/python-build-standalone/releases/download",
                "mirrors": [
                    "https://registry.npmmirror.com/-/binary/python-build-standalone",
                    "https://python-standalone.org/mirror/astral-sh/python-build-standalone",
                    "https://gh-proxy.com/https://github.com/astral-sh/python-build-standalone/releases/download",
                    "https://ghfast.top/https://github.com/astral-sh/python-build-standalone/releases/download",
                ],
            },
            # requirements.txt 里的 pip 包从 pypi 装。
            "pypi": {
                "official": "https://pypi.org/simple",
                "mirrors": [
                    "https://mirrors.aliyun.com/pypi/simple/",
                    "https://pypi.tuna.tsinghua.edu.cn/simple",
                ],
            },
        },
    )
    stage = "base"
    category = "language"
    #: 只有 python 支持 `--only`：只补 requirements 里的指定包。
    partial = True

    #: python 自己的落点：venv 是日常入口，pbs 是独立构建的受管解释器（包内自带顶层 python/）。
    @property
    def venv(self) -> Path:
        return self.home / "venv"

    @property
    def venv_bin(self) -> Path:
        return self.venv / ("Scripts" if PLATFORM.is_windows else "bin")

    @property
    def pbs(self) -> Path:
        return self.home / "pbs"

    @property
    def pbs_bin(self) -> Path:
        return self.pbs / "python" / ("" if PLATFORM.is_windows else "bin")

    def detect_version(self, root: Path | None = None) -> str | None:
        """PATH 顺序即优先级：venv（日常入口）→ pbs 受管解释器 → 系统 python。"""
        which, _ = self.find_executable()
        return (
            proc.capture_output([which, "-c", "import sys;print('%d.%d.%d'%sys.version_info[:3])"]) if which else None
        )

    def find_candidates(self) -> list[Path]:
        """装了 Python 但没勾"加入 PATH" 的机器（Windows 官方安装器的默认行为）：
        扫 Program Files / LOCALAPPDATA/Programs 下的 Python3*，新版本在前。"""
        if not PLATFORM.is_windows:
            return []
        out = []
        for r in PLATFORM.get_program_roots():
            out += [d / "python.exe" for d in sorted(r.glob("Python3*"), reverse=True)]
        return out

    def install_pbs(self) -> Path:
        """下载 python-build-standalone 受管解释器到 <root>/toolchain/python/pbs/python/。
        幂等：解释器已存在直接返回。四源轮询（清单 mirrors）+ 官方兜底 + sha256 校验。
        不经 uv、不碰系统 Python；卸载即删 toolchain/python，干净。"""
        m = DepsManifest()
        # 版本/文件名/哈希全部取自 artifacts 里当前平台那一条，不再拼 pbs 的 tag 表
        pbs_exe = self.pbs_bin / ("python.exe" if PLATFORM.is_windows else "python3")
        if pbs_exe.is_file() and proc.capture_output([str(pbs_exe), "-c", "import sys;print(sys.version_info[:2])"]):
            return pbs_exe

        try:
            # 保留顶层 python/ 目录，所以不 strip
            fetch_artifact(
                m,
                "python",
                into=self.pbs,
                sources=PythonTool.download_sources,
                archive="tar",
                strip=False,
                label="Python",
            )
        except (RuntimeError, ValueError) as e:
            shutil.rmtree(self.pbs, ignore_errors=True)
            raise RuntimeError(f"Python 解压失败（安装包可能损坏）：{e}；清理后重跑重试") from e
        if not pbs_exe.is_file() or not proc.capture_output(
            [str(pbs_exe), "-c", "import sys;print(sys.version_info[:2])"]
        ):
            shutil.rmtree(self.pbs, ignore_errors=True)
            raise RuntimeError("Python 解压后不可执行，重跑重试")
        log.info(f"受管 Python 已就位：{self.pbs}（sha256 校验通过）")
        return pbs_exe

    # ---- pip 渠道：pip 包只由本组件装、查、修；别的组件调这里，不自带 pip 逻辑 ----

    def get_requirements_path(self) -> Path:
        """requirements 文件：清单 python.requirements 指向，缺省仓库根 requirements.txt。"""
        rel = self.m.get_tool_field("python", "requirements", default="requirements.txt") or ""
        return REPO.root / rel

    @staticmethod
    def parse_requirements(text: str) -> dict[str, str]:
        """只认「包==版本」的钉死行，注释与空行跳过。

        requirements 是 pip 包版本的唯一声明处；这里生成表，不复制版本。
        """
        pins: dict[str, str] = {}
        for line in text.splitlines():
            body = line.split("#", 1)[0].strip()
            m = re.match(r"^([A-Za-z0-9][A-Za-z0-9_.\-]*)\s*==\s*(\S+)$", body)
            if m:
                pins[m.group(1)] = m.group(2)
        return pins

    @staticmethod
    def _package_key(name: str) -> str:
        """PEP 503 归一：shellcheck-py / shellcheck_py / Shellcheck.Py 是同一个包。

        requirements 写连字符、装完 pip list 回落成下划线，不归一就永远报「缺」。
        """
        return re.sub(r"[-_.]+", "-", name.strip().lower())

    def get_requirements_pins(self) -> dict[str, str]:
        """requirements 里的钉死包与版本；文件不存在就是空表。"""
        req = self.get_requirements_path()
        if not req.is_file():
            return {}
        return PythonTool.parse_requirements(req.read_text(encoding="utf-8", errors="ignore"))

    def pick_pip_index(self) -> str:
        """轮询 sources.pypi 取第一个可达 index；都不可达回显第一个，让安装阶段报真实错误。"""
        src = self.m.get_sources("pypi")
        mirrors = [*src.get("mirrors", []), src.get("official", "")]
        for u in mirrors:
            if u and test_reachable(u):
                return u
        return mirrors[0] if mirrors else ""

    @staticmethod
    def find_ca_bundle() -> Path | None:
        """系统 CA bundle 的常见落点（Debian / RHEL / SUSE / BSD / Homebrew）；都没有返回 None。"""
        for p in (
            "/etc/ssl/certs/ca-certificates.crt",
            "/etc/pki/tls/certs/ca-bundle.crt",
            "/etc/pki/ca-trust/extracted/pem/tls-ca-bundle.pem",
            "/etc/ssl/ca-bundle.pem",
            "/etc/ssl/cert.pem",
            "/usr/local/etc/openssl@3/cert.pem",
        ):
            if Path(p).is_file():
                return Path(p)
        return None

    def run_pip(self, *args: str, env_extra: dict | None = None) -> None:
        """跑一条 pip：先原样；证书问题改用系统 CA bundle；仍失败才降级只信任当前 host。

        pip 由入口注入的 PATH 解析（venv 在前），不拼绝对路径。
        """
        index = self.pick_pip_index()
        base: list[str] = ["pip", "install", "--quiet", "--disable-pip-version-check"]
        if index:
            base += ["--index-url", index]
        r = proc.run(
            base + list(args),
            capture_output=True,
            text=True,
            env={**os.environ, **(env_extra or {})},
            budget="install",
        )
        if r.returncode == 0:
            return
        err = (r.stderr or "") + (r.stdout or "")
        if re.search(
            r"CERTIFICATE_VERIFY_FAILED|certificate verify failed|unable to get local issuer certificate", err, re.I
        ):
            ca = PythonTool.find_ca_bundle()
            if ca:
                log.info(f"pip 证书校验失败，尝试系统 CA bundle：{ca}（保留校验）")
                r2 = proc.run(
                    base + ["--cert", str(ca), *args],
                    capture_output=True,
                    text=True,
                    env={**os.environ, **(env_extra or {})},
                    budget="install",
                )
                if r2.returncode == 0:
                    return
                err = (r2.stderr or "") + (r2.stdout or "")
            host = ""
            if index:
                mm = re.match(r"^[a-z]+://([^/]*)", index)
                host = mm.group(1) if mm else ""
            if host:
                log.info(f"系统 CA 仍失败，降级为仅信任当前源 host：{host}（关闭该 host 校验，仅此环境）")
                r3 = proc.run(
                    base + ["--trusted-host", host, *args],
                    capture_output=True,
                    text=True,
                    env={**os.environ, **(env_extra or {})},
                    budget="install",
                )
                if r3.returncode == 0:
                    return
                err = (r3.stderr or "") + (r3.stdout or "")
        # 走 log 而不是直接 print：prepare 模式下日志流已被换成 stderr，
        # 直接 print 会绕过这个约定，和 stdout 上的 JSON 抢同一条流。
        if err.strip():
            log.info(f"pip 安装错误详情：\n{err.strip()}")
        raise RuntimeError(f"pip 安装失败：{' '.join(args)}")

    def ensure_venv(self) -> Path:
        """保证 venv 可用（缺就下载 pbs 解释器建），返回 venv 里的 python 入口。幂等。"""
        py = self.venv_bin / f"python{self.exe}"
        pip_exe = self.venv_bin / f"pip{self.exe}"
        if pip_exe.is_file():
            return py
        # 缺解释器就下载解压，sha256 校验
        pbs = self.install_pbs()
        # pbs 的 install_only 包自带 ensurepip，可直接建 venv
        self.venv.parent.mkdir(parents=True, exist_ok=True)
        log.info(f"创建 venv：{self.venv}")
        r = proc.run([str(pbs), "-m", "venv", str(self.venv)], budget="install")
        if r.returncode != 0 or not pip_exe.is_file():
            shutil.rmtree(self.venv, ignore_errors=True)
            raise RuntimeError(f"venv 创建失败：{self.venv}（pbs 解释器 {pbs}）")
        return py

    def install_packages(self, only: list[str] | None = None) -> None:
        """按 requirements 装 pip 包：only 为空装全部，给了就只装这几项（版本仍取 requirements）。"""
        self.ensure_venv()
        if only:
            pins = self.get_requirements_pins()
            by_key = {self._package_key(n): n for n in pins}
            unknown = [n for n in only if self._package_key(n) not in by_key]
            if unknown:
                raise RuntimeError(f"requirements 里没有 {'/'.join(unknown)}（可选：{'/'.join(pins)}）")
            for given in only:
                name = by_key[self._package_key(given)]
                self.run_pip(f"{name}=={pins[name]}")
            log.info(f"pip 包已安装：{'、'.join(only)}")
            return
        req = self.get_requirements_path()
        if not req.is_file():
            return
        self.run_pip("-r", str(req))
        log.info(f"pip 依赖已安装：{req}")

    def install_partial(self, items: list[str]) -> None:
        """``--only`` 只补 requirements 里的这几项（版本仍取 requirements）。"""
        self.install_packages(items)

    def path_entries(self) -> list[Path]:
        """受管解释器的目录：venv 是日常入口，pbs 是独立构建的兜底解释器。

        目录尚不存在时也先算进来：PATH 里的空目录无害，装出来后 which 立刻命中。
        """
        return [self.venv_bin, self.pbs_bin]

    def render_rows(self, row: dict) -> list[str]:
        """check 文本版里的 requirements 明细与补装提示（形状归本类，门面只摆位置）。"""
        pkgs = row.get("packages") or []
        if not pkgs:
            return []
        lines = ["  python 包（requirements）："]
        for q in pkgs:
            lines.append(
                "    {:<16} {:<10} {:<6} {}".format(q["name"], q["actual"], q["kind"], "✓" if q["ok"] else "✗")
            )
        missing = [q["name"] for q in pkgs if not q["ok"]]
        if missing:
            lines.append("    缺/不符：{} → psc install python --only {}".format("、".join(missing), " ".join(missing)))
        return lines

    def install_package(self, spec: str) -> None:
        """装一个显式规格的包（版本由调用方给，如 cmake==…）：只建 venv，不连带整批 requirements。"""
        self.ensure_venv()
        self.run_pip(spec)

    def uninstall_package(self, name: str) -> None:
        """从 venv 卸一个包；venv 不在就跳过。"""
        py = self.venv_bin / f"python{self.exe}"
        if not py.is_file():
            return
        proc.run(
            [str(py), "-m", "pip", "uninstall", "-y", name],
            capture_output=True,
            text=True,
            budget="install",
        )
        log.info(f"venv 内 pip 包已卸载：{name}")

    def get_installed_packages(self) -> dict[str, str]:
        """venv 里已装的包 {归一名字: 版本}；一次 pip list 全表，不按包起进程。"""
        py = self.venv_bin / f"python{self.exe}"
        if not py.is_file():
            return {}
        out = proc.capture_output([str(py), "-m", "pip", "list", "--format=json", "--disable-pip-version-check"])
        if not out:
            return {}
        try:
            items = json.loads(out)
        except json.JSONDecodeError:
            return {}
        return {
            PythonTool._package_key(str(e.get("name", ""))): str(e.get("version", ""))
            for e in items
            if isinstance(e, dict)
        }

    def get_console_scripts(self) -> dict[str, list[str]]:
        """{包名小写: 可执行名}——有可执行的算工具，没有的算库。

        两种装法都算：声明 console_scripts 的（clang-format、mypy、aqtinstall），
        和直接把二进制塞进 venv 脚本目录的（ruff 的 wheel 就是这种，没有入口点）。
        """
        py = self.venv_bin / f"python{self.exe}"
        if not py.is_file():
            return {}
        code = (
            "import importlib.metadata as m, json\n"
            "out = {}\n"
            "for d in m.distributions():\n"
            "    name = d.metadata['Name']\n"
            "    if not name:\n"
            "        continue\n"
            "    names = {e.name for e in d.entry_points if e.group == 'console_scripts'}\n"
            "    for f in d.files or ():\n"
            "        s = str(f)\n"
            "        if s.startswith('../../../bin/') or s.startswith('../../../Scripts/'):\n"
            "            names.add(s.rsplit('/', 1)[-1])\n"
            "    out[name.lower()] = sorted(names)\n"
            "print(json.dumps(out))\n"
        )
        out = proc.capture_output([str(py), "-c", code])
        if not out:
            return {}
        try:
            return {PythonTool._package_key(k): list(v) for k, v in json.loads(out).items()}
        except json.JSONDecodeError:
            return {}

    def get_packages(self) -> list[dict]:
        """requirements 逐条体检：装了哪版、有入口还是库、合不合钉死值。"""
        pins = self.get_requirements_pins()
        actual = self.get_installed_packages()
        scripts = self.get_console_scripts()
        rows = []
        for name, want in pins.items():
            key = self._package_key(name)
            got = actual.get(key, "")
            rows.append(
                {
                    "name": name,
                    "require": want,
                    "actual": got or "缺",
                    "kind": "tool" if scripts.get(key) else "lib",
                    "ok": got == want,
                }
            )
        return rows

    def check(self) -> dict:
        """python 记录带上 pip 包逐条状态；整体 ok 仍只看解释器，包缺失在 packages 里各自标。"""
        rec = super().check()
        rec["packages"] = self.get_packages()
        return rec

    def install(self) -> None:
        """建 venv，再按 requirements 装齐 pip 包（venv 已就绪就只补包）。"""
        self.ensure_venv()
        self.install_packages()

    # ---- 自举壳：唯一入口 psc 在没有解释器时拉这一份（模板与版本常量都归本组件） ----

    #: 自举只做一件事：搞到受管解释器，再把参数原样交给 `-m psc`。
    BOOT_SH = """#!/usr/bin/env sh
# bootstrap.sh — 裸机自举：下载受管 Python 后交给 psc，由 python.py 渲染，勿手改。
# 改 Python 版本后重跑：python3 -m psc repair
set -eu

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
DEPS_ROOT="${PS_DEPS_ROOT:-${HOME:-/tmp}/.ps-deps}"
PBS_DST="$DEPS_ROOT/toolchain/python/pbs"

log() { echo "[psc] $*"; }

case "$(uname -m)" in
  x86_64) FILE="{file_linux_x86}"; SHA="{sha_linux_x86}" ;;
  aarch64|arm64) FILE="{file_linux_a64}"; SHA="{sha_linux_a64}" ;;
  *) log "不支持的架构 $(uname -m)（受管 Python 只发布 x86_64/aarch64）"; exit 1 ;;
esac
PBS_PY="$PBS_DST/python/bin/python3"
REL="{tag}/$FILE"

if [ ! -x "$PBS_PY" ]; then
  # 只有 git 走 apt；没免密 sudo 就打印命令让用户自己装
  if ! command -v git >/dev/null 2>&1; then
    if command -v sudo >/dev/null 2>&1 && sudo -n true 2>/dev/null; then
      sudo DEBIAN_FRONTEND=noninteractive apt-get install -y -qq git
    else
      log "缺 git 且无免密 sudo，先执行后重跑：sudo apt-get install -y git"
      exit 1
    fi
  fi
  TMP="$(mktemp)"; OK=0
  for M in {mirrors_bash}; do
    log "尝试 Python 源：$(echo "$M" | sed -E 's#https?://([^/]+).*#\\1#')"
    if curl -fsSL --connect-timeout 8 --max-time 600 --speed-limit 10240 --speed-time 30 \\
      --retry 1 -o "$TMP" "${M%/}/$REL"; then
      [ "$(sha256sum "$TMP" | cut -d' ' -f1)" = "$SHA" ] || { log "  sha256 不符，换下一源"; continue; }
      OK=1; break
    fi
  done
  if [ "$OK" = 0 ]; then
    log "受管 Python 下载失败（$FILE，期望 sha256=$SHA）"
    log "可手动下载 $REL 解压到 $PBS_DST"; exit 1
  fi
  mkdir -p "$PBS_DST"
  tar -xzf "$TMP" -C "$PBS_DST"        # pbs 顶层自带 python/ 目录
  rm -f "$TMP"
  [ -x "$PBS_PY" ] || { log "Python 解压后不可执行，检查 $PBS_DST"; exit 1; }
  log "受管 Python 已就位：$PBS_PY（sha256 校验通过）"
fi

# 子系统里的 Windows 路径要给原生 Python 一个可读形态
case "$(uname -s 2>/dev/null)" in
  MINGW* | MSYS* | CYGWIN*) TOOLS=$(cygpath -w "$ROOT/tools" 2>/dev/null || printf '%s' "$ROOT/tools"); SEP=';' ;;
  *) TOOLS="$ROOT/tools"; SEP=: ;;
esac
PYTHONPATH="$TOOLS${PYTHONPATH:+$SEP$PYTHONPATH}"
export PYTHONPATH
exec "$PBS_PY" -m psc "$@"
"""

    BOOT_PS1 = """# bootstrap.ps1 — 裸机自举：下载受管 Python 后交给 psc，由 python.py 渲染，勿手改。
# 改 Python 版本后重跑：python3 -m psc repair
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$DepsRoot = if ($env:PS_DEPS_ROOT) { $env:PS_DEPS_ROOT } else { "$env:USERPROFILE\\.ps-deps" }
$PbsDst = Join-Path $DepsRoot "toolchain\\python\\pbs"
$PbsPy = Join-Path $PbsDst "python\\python.exe"
$File = "{file_win_x86}"
$Sha = "{sha_win_x86}"
$Tag = "{tag}"

function Write-Log($msg) { Write-Host "[psc] $msg" }

if (-not (Test-Path $PbsPy)) {
    # 下载 pbs 解释器并解压；Win10 1803+ 自带 tar.exe，不用装第三方工具
    $Rel = "$Tag/$File"
    $Tmp = Join-Path $env:TEMP $File
    $Got = $false
    foreach ($M in ({mirrors_ps})) {
        $Url = $M.TrimEnd("/") + "/" + $Rel
        Write-Log "尝试 Python 源：$([uri]$Url | Select-Object -ExpandProperty Host)"
        try {
            Invoke-WebRequest -Uri $Url -OutFile $Tmp -UseBasicParsing -TimeoutSec 600
            $hash = (Get-FileHash $Tmp -Algorithm SHA256).Hash.ToLower()
            if ($hash -ne $Sha) { Write-Log "  sha256 不符，换下一源"; continue }
            $Got = $true
            break
        } catch { Write-Log "  失败：$($_.Exception.Message)" }
    }
    if (-not $Got) {
        Write-Log "受管 Python 下载失败（$File，期望 sha256=$Sha）"
        Write-Log "可手动下载 $Rel 解压到 $PbsDst"
        exit 1
    }
    New-Item -ItemType Directory -Force -Path $PbsDst | Out-Null
    tar -xf $Tmp -C $PbsDst        # pbs 顶层自带 python/ 目录
    Remove-Item $Tmp -Force
    if (-not (Test-Path $PbsPy)) { Write-Log "Python 解压后不可执行，检查 $PbsDst"; exit 1 }
    Write-Log "受管 Python 已就位：$PbsPy（sha256 校验通过）"
}

$toolsDir = Join-Path $Root "tools"
if ($env:PYTHONPATH) { $env:PYTHONPATH = "$toolsDir;$env:PYTHONPATH" } else { $env:PYTHONPATH = $toolsDir }
& $PbsPy -m psc @args
exit $LASTEXITCODE
"""

    #: 自举壳落点：与 psc 入口同一个目录（唯一入口的裸机兜底）。
    def bootstrap_targets(self) -> list[tuple[str, str]]:
        """待渲染的 (文件名, 正文)：常量只取清单 python artifacts，代码里不落版本号。"""
        arts = {
            "linux_x86": DepsManifest.get_tool_artifact("python", "linux", "x86_64"),
            "linux_a64": DepsManifest.get_tool_artifact("python", "linux", "aarch64"),
            "win_x86": DepsManifest.get_tool_artifact("python", "windows", "x86_64"),
        }
        tags = {str(a["version"]).split("+", 1)[-1] for a in arts.values()}
        if len(tags) != 1:
            raise RuntimeError(f"toolchain.json 的 python 产物构建标识不一致：{sorted(tags)}")
        py_src = self.m.get_sources("python")
        mirrors = [*py_src.get("mirrors", []), py_src.get("official", "")]  # 官方直连兜底
        c: dict[str, str] = {"tag": tags.pop(), "mirrors_bash": " ".join(f'"{u}"' for u in mirrors)}
        c["mirrors_ps"] = ", ".join(f'"{u}"' for u in mirrors)  # PowerShell 数组须逗号分隔
        for key, a in arts.items():
            c[f"file_{key}"] = a["file"]
            c[f"sha_{key}"] = a["sha256"]
        if not all(c.get(k) for k in ("tag", "file_linux_x86", "file_win_x86", "sha_linux_x86", "sha_win_x86")):
            raise RuntimeError("清单缺 python 的 artifacts（构建标识/文件名/sha256），无法生成自举壳")
        return [("bootstrap.sh", self._render(self.BOOT_SH, c)), ("bootstrap.ps1", self._render(self.BOOT_PS1, c))]

    @staticmethod
    def _render(tpl: str, consts: dict[str, str]) -> str:
        """占位符替换（不用 str.format：ps1 模板含字面 { }，会误伤）。"""
        for k, v in consts.items():
            tpl = tpl.replace("{" + k + "}", str(v))
        return tpl

    @staticmethod
    def _encode(name: str, body: str, prev: bytes | None) -> bytes:
        """按文件既有习惯编码：.ps1 带 BOM；既有文件用 CRLF 就继续用 CRLF。

        仓库里的 .ps1 是 CRLF（Windows 侧检出习惯），无条件写 LF 会让 repair
        每次都产生整文件 diff，漂移校验也就没意义了。
        """
        enc = "utf-8-sig" if name.endswith(".ps1") else "utf-8"
        if prev is not None and b"\r\n" in prev:
            body = body.replace("\n", "\r\n")
        return body.encode(enc)

    def verify(self) -> list[str]:
        """只比对不落盘：返回与仓库文件不一致的自举壳名（空列表表示一致）。"""
        d = REPO.root / "tools" / "psc"
        bad: list[str] = []
        for name, body in self.bootstrap_targets():
            f = d / name
            if not f.is_file():
                bad.append(f"{name}（缺文件）")
            elif f.read_bytes() != self._encode(name, body, f.read_bytes()):
                bad.append(name)
        return bad

    def repair(self) -> None:
        """安装收尾：把自举壳重写到 tools/psc/（版本常量跟着清单走）。"""
        d = REPO.root / "tools" / "psc"
        for name, body in self.bootstrap_targets():
            f = d / name
            # Windows PowerShell 5.1 只有带 BOM 才按 UTF-8 读 .ps1；编码/换行见 _encode。
            f.write_bytes(self._encode(name, body, f.read_bytes() if f.is_file() else None))
            if name.endswith(".sh"):
                f.chmod(0o755)
            log.info(f"已生成 {f}")


if __name__ == "__main__":
    raise SystemExit(PythonTool.main())
