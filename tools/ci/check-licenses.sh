#!/usr/bin/env bash
# 第三方许可台账校验：许可文本必须「登记 → 存在 → 随包分发」三处一致。
#
# 用法：tools/ci/check-licenses.sh
#
# 校验四件事：
#   1. THIRD_PARTY_NOTICES.md 里提到的 licenses/*.txt 全部存在；
#   2. licenses/ 下的文本全部在表里登记（不允许有未登记的散装文件）；
#   3. 从 vendor 源码抄来的许可文本没漂（ADS / SARibbon / MAVLink 与上游文件逐字节一致）；
#   4. 五个打包入口都真的把 LICENSE / 说明 / licenses 放进产物（抓「改了表没改脚本」）。
#
# 为什么放在 preflight 而不是 CI：成本是一次 grep，但漏了就是合规问题，
# 且 CI 侧的 pack-dryrun/pack-release 只在特定触发下跑，覆盖不到本地打包。

set -uo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT" || exit 1

NOTICES="THIRD_PARTY_NOTICES.md"
LIC_DIR="licenses"
FAIL=0

bad() {
  printf '[licenses] 失败：%s\n' "$*" >&2
  FAIL=1
}

[ -f "$NOTICES" ] || bad "缺 $NOTICES"
[ -f LICENSE ] || bad "缺 LICENSE"
[ -d "$LIC_DIR" ] || bad "缺 $LIC_DIR/"

# ---- 1. 表里登记的文本必须存在 ----
REFERENCED="$(grep -oE "${LIC_DIR}/[A-Za-z0-9._+-]+\.txt" "$NOTICES" 2>/dev/null | sort -u)"
if [ -z "$REFERENCED" ]; then
  bad "$NOTICES 里没有任何 $LIC_DIR/*.txt 引用"
else
  while IFS= read -r rel; do
    [ -f "$rel" ] || bad "表里登记但文件不存在：$rel"
  done <<<"$REFERENCED"
fi

# ---- 2. 反向：目录里的每个文本都要登记 ----
while IFS= read -r f; do
  rel="${LIC_DIR}/$(basename "$f")"
  printf '%s\n' "$REFERENCED" | grep -qxF "$rel" || bad "未登记进 $NOTICES：$rel"
done < <(find "$LIC_DIR" -maxdepth 1 -type f -name '*.txt' | sort)

# ---- 3. 从 vendor 源码抄来的三份必须逐字节一致 ----
cmp_vendor() {
  local src="$1" dst="$2"
  [ -f "$src" ] || { bad "缺上游许可文件：$src"; return; }
  cmp -s "$src" "$dst" || bad "$dst 与 $src 不一致（上游许可变了要重新拷一份）"
}
cmp_vendor "src/3rdparty/ads/LICENSE" "$LIC_DIR/LGPL-2.1-ADS.txt"
cmp_vendor "src/3rdparty/saribbon/LICENSE" "$LIC_DIR/MIT-SARibbon.txt"
cmp_vendor "src/3rdparty/mavlink/COPYING" "$LIC_DIR/MAVLink-COPYING.txt"

# ---- 4. 打包入口必须拷贝这三样 ----
# 只查「同时出现 LICENSE 与 licenses 的拷贝语句」，不匹配具体写法（cp / Copy-Item 都行）。
need_copy() {
  local file="$1"
  [ -f "$file" ] || { bad "缺打包脚本：$file"; return; }
  grep -qE 'LICENSE' "$file" || bad "$file 没把 LICENSE 放进产物"
  grep -qE 'licenses' "$file" || bad "$file 没把 licenses/ 放进产物"
  grep -qE 'THIRD_PARTY_NOTICES' "$file" || bad "$file 没把 $NOTICES 放进产物"
}
need_copy "tools/pack-linux.sh"
need_copy "tools/pack-deb.sh"
need_copy "tools/pack-appimage.sh"
need_copy "tools/pack-windows.ps1"
need_copy "tools/pack-macos.sh"

# NSIS 还要有许可页；安装文件用 `File /r ${STAGE}\*.*` 已经把 licenses/ 带进去。
NSI="packaging/windows/installer.nsi"
[ -f "$NSI" ] || bad "缺 $NSI"
grep -qE 'MUI_PAGE_LICENSE' "$NSI" || bad "$NSI 缺许可页（MUI_PAGE_LICENSE）"
grep -qE 'File /r "\$\{STAGE\}' "$NSI" || bad "$NSI 的 Section 没有整目录安装 Stage（licenses/ 会漏）"

if [ "$FAIL" -eq 0 ]; then
  printf '[licenses] %s 份许可文本，表/目录/打包入口三处一致\n' \
    "$(find "$LIC_DIR" -maxdepth 1 -type f -name '*.txt' | wc -l | tr -d ' ')"
  exit 0
fi
exit 1
