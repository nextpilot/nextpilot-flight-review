#!/usr/bin/env sh
# Git hook 启动门面：找到 Python 后执行 preflightcheck.py。
# 平台与工具链取值由 tools/runtime 在 preflightcheck 内解析，这里只负责拿到解释器
# （hook 必须零依赖可跑，故 shell 侧自带一份最小解释器探测，不调 Python 先探路）。

set -u

# MSYS/Git Bash 的 USERPROFILE / PS_DEPS_ROOT 可能是 Windows 原生路径，
# 先转成 POSIX 形态再做文件测试；没有 cygpath 时原样返回。
normalize_path() {
    case "${1:-}" in
        [A-Za-z]:*)
            if command -v cygpath >/dev/null 2>&1; then
                cygpath -u "$1"
                return
            fi
            ;;
    esac
    printf '%s\n' "${1:-}"
}

ROOT=$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd) || exit 0
[ -f "$ROOT/tools/ci/preflightcheck.py" ] || {
    echo "[preflightcheck] 缺少 tools/ci/preflightcheck.py，跳过检查" >&2
    exit 0
}

PYTHON="${PS_PYTHON:-}"
if [ -n "$PYTHON" ]; then
    PYTHON=$(normalize_path "$PYTHON")
fi
if [ -n "$PYTHON" ] && [ ! -f "$PYTHON" ]; then
    PYTHON=
fi

if [ -z "$PYTHON" ]; then
    if [ -n "${PS_DEPS_ROOT:-}" ]; then
        DEPS_ROOT=$(normalize_path "$PS_DEPS_ROOT")
    elif [ -n "${HOME:-}" ]; then
        DEPS_ROOT="$HOME/.ps-deps"
    elif [ -n "${USERPROFILE:-}" ]; then
        DEPS_ROOT=$(normalize_path "$USERPROFILE")/.ps-deps
    else
        DEPS_ROOT=/tmp/.ps-deps
    fi
    for candidate in \
        "$DEPS_ROOT/toolchain/python/venv/bin/python" \
        "$DEPS_ROOT/toolchain/python/venv/Scripts/python.exe"; do
        if [ -f "$candidate" ]; then
            PYTHON="$candidate"
            break
        fi
    done
fi

if [ -z "$PYTHON" ]; then
    for candidate in python3 python; do
        if command -v "$candidate" >/dev/null 2>&1; then
            PYTHON="$candidate"
            break
        fi
    done
fi

if [ -z "$PYTHON" ] && command -v py >/dev/null 2>&1; then
    exec py -3 "$ROOT/tools/ci/preflightcheck.py" "$@"
fi

if [ -z "$PYTHON" ]; then
    echo "[preflightcheck] 找不到 Python，跳过检查（安装见 docs/develop/building.md）" >&2
    exit 0
fi

exec "$PYTHON" "$ROOT/tools/ci/preflightcheck.py" "$@"
