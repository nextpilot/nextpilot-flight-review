#!/usr/bin/env sh
# githook 门面：按平台找到 Python，然后执行 tools/ci/preflightcheck.py。
# 平台判定与 Python 查找沿用 tools/ci/ps-env.sh；找不到 Python 时告警并退出 0。

set -u

ROOT=$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd) || exit 0
[ -f "$ROOT/tools/ci/preflightcheck.py" ] || {
    echo "[preflightcheck] 缺少 tools/ci/preflightcheck.py，跳过检查" >&2
    exit 0
}
[ -f "$ROOT/tools/ci/ps-env.sh" ] || {
    echo "[preflightcheck] 缺少 tools/ci/ps-env.sh，无法判定平台和 Python，跳过检查" >&2
    exit 0
}

. "$ROOT/tools/ci/ps-env.sh"
PLATFORM=$(ps_platform)

PY=""
if [ -n "${PS_PYTHON:-}" ] && [ -f "$PS_PYTHON" ]; then
    PY="$PS_PYTHON"
else
    PY=$(ps_python) || true
fi
if [ -z "$PY" ]; then
    echo "[preflightcheck] $PLATFORM：找不到 Python，跳过检查（安装见 docs/develop/building.md）" >&2
    exit 0
fi

export PS_PLATFORM="$PLATFORM"
export PS_PYTHON="$PY"
exec "$PY" "$ROOT/tools/ci/preflightcheck.py" "$@"
