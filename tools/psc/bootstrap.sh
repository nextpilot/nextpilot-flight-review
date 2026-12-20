#!/usr/bin/env sh
# bootstrap.sh — 裸机自举：下载受管 Python 后交给 psc，由 python.py 渲染，勿手改。
# 改 Python 版本后重跑：python3 -m psc repair
set -eu

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
DEPS_ROOT="${PS_DEPS_ROOT:-${HOME:-/tmp}/.ps-deps}"
PBS_DST="$DEPS_ROOT/toolchain/python/pbs"

log() { echo "[psc] $*"; }

case "$(uname -m)" in
  x86_64) FILE="cpython-3.12.12+20251014-x86_64-unknown-linux-gnu-install_only.tar.gz"; SHA="1ab2b6594d1c3d76cbebea09d6bc3e6ba68d8eb3b6322080375c4cc3dd188f34" ;;
  aarch64|arm64) FILE="cpython-3.12.12+20251014-aarch64-unknown-linux-gnu-install_only.tar.gz"; SHA="d32487b853d6f5709019a471770be5e5d3e6bd2ac507e5629e2d6825565d3e71" ;;
  *) log "不支持的架构 $(uname -m)（受管 Python 只发布 x86_64/aarch64）"; exit 1 ;;
esac
PBS_PY="$PBS_DST/python/bin/python3"
REL="20251014/$FILE"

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
  for M in "https://registry.npmmirror.com/-/binary/python-build-standalone" "https://python-standalone.org/mirror/astral-sh/python-build-standalone" "https://gh-proxy.com/https://github.com/astral-sh/python-build-standalone/releases/download" "https://ghfast.top/https://github.com/astral-sh/python-build-standalone/releases/download" "https://github.com/astral-sh/python-build-standalone/releases/download"; do
    log "尝试 Python 源：$(echo "$M" | sed -E 's#https?://([^/]+).*#\1#')"
    if curl -fsSL --connect-timeout 8 --max-time 600 --speed-limit 10240 --speed-time 30 \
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
