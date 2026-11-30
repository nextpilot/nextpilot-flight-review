#!/usr/bin/env bash
# 工作台守卫：扫描 src/minimal/workbench/browser，检查业务依赖回流。
#
# 判据（纯 grep，quick 档）：
#   1. 不 include 业务 target 的头；
#   2. 无业务模块 id 字面量；
#   3. ps_gui 不链接业务 target；
#   4. 无业务 op 分派表。
#
# 用法：tools/ci/workbench-guard.sh   退出码 0 = 通过。

set -uo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SHELL_DIR="${ROOT}/src/minimal/workbench/browser"
FAIL=0

fail() {
    echo "FAIL: $*"
    FAIL=1
}

echo "=== 工作台守卫 ==="

# 判据全靠 grep 工作台目录；目录被挪走时 grep 只会返回空，四条判据会全部假绿。
if [[ ! -d "${SHELL_DIR}/parts" ]]; then
    fail "工作台 parts 目录不存在（${SHELL_DIR}/parts）——判据无从执行"
    echo "=== 工作台守卫失败 ==="
    exit 1
fi

# 1) 业务头 include
BIZ_INCLUDES="$(grep -rhE '#include "' "${SHELL_DIR}" \
    | sed -E 's/.*#include "([^"]+)".*/\1/' \
    | grep -E '^(Plot|Data|Script|Protocol|Report|Analysis|Automotive|Workspace)' || true)"
if [[ -n "${BIZ_INCLUDES}" ]]; then
    fail "工作台 include 了业务头：${BIZ_INCLUDES//$'\n'/ }"
else
    echo "  [ok] 工作台不 include 业务头"
fi

# 2) 业务模块 id 字面量（跳过注释行）
BIZ_IDS="$(grep -rnE --include='*.cpp' --include='*.h' '"(data|plot|script|protocol|report|analysis|automotive|workspace|settings|mod)\.[a-zA-Z]' \
    "${SHELL_DIR}" \
    | grep -vE ':[[:space:]]*(//|\*|#)' || true)"
if [[ -n "${BIZ_IDS}" ]]; then
    fail "工作台出现业务模块 id："
    echo "${BIZ_IDS}" | head -10
else
    echo "  [ok] 工作台零业务模块 id"
fi

# 3) ps_gui 链接清单
BIZ_LINKS="$(grep -nE 'ps_module_|ps_toolbox_|ps_parser_|ps_assembly|ps_app' \
    "${SHELL_DIR}/CMakeLists.txt" | grep -vE ':[[:space:]]*#' || true)"
if [[ -n "${BIZ_LINKS}" ]]; then
    fail "ps_gui 链接了业务 target：${BIZ_LINKS//$'\n'/ }"
else
    echo "  [ok] ps_gui 链接清单零业务 target"
fi

# 4) 工作台重新长出业务 op 分派表
BIZ_OPS="$(grep -rnE --include='*.cpp' --include='*.h' 'QStringLiteral\("(data|plot|script|protocol|report|analysis|automotive|workspace|settings)\.[a-zA-Z.]*"\)' \
    "${SHELL_DIR}" \
    | grep -vE ':[[:space:]]*(//|\*)' || true)"
if [[ -n "${BIZ_OPS}" ]]; then
    fail "工作台重新出现业务 op 分派："
    echo "${BIZ_OPS}" | head -10
else
    echo "  [ok] 工作台无业务 op 分派表"
fi

if [[ "${FAIL}" -ne 0 ]]; then
    echo "=== 工作台守卫未通过 ==="
    exit 1
fi
echo "=== 工作台守卫通过 ==="
