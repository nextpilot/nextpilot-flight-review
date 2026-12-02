#!/usr/bin/env bash
# deb 干净容器冒烟：在官方 ubuntu:22.04 里 apt 安装，再跑 CLI 与离屏 GUI。
#
# 用法：.github/scripts/smoke-deb.sh <deb 文件> [full|minimal]
#   第 2 参数省略时按完整产品（CLI 无参打印用法）冒烟；工作台模式传 minimal，
#   改用 plotscope-minimal 的实际无头判据（--contributions / --smoke）。
#
# 需要干净基础镜像：构建机装有 Qt 与 xcb，无法暴露 depends 缺失。
#
# 无 docker 时跳过；CI 的 ubuntu runner 会真跑。
set -uo pipefail

DEB="${1:?用法：smoke-deb.sh <deb> [full|minimal]}"
MODE="${2:-full}"
[ -f "$DEB" ] || { echo "[smoke-deb] 找不到 $DEB" >&2; exit 2; }
if ! command -v docker >/dev/null 2>&1; then
    echo "[smoke-deb] 跳过：本机没有 docker（CI 会真跑）"
    exit 0
fi

DEB_ABS="$(cd "$(dirname "$DEB")" && pwd)/$(basename "$DEB")"
echo "[smoke-deb] 容器内安装 $(basename "$DEB")（模式=$MODE）..."
docker run --rm -v "$DEB_ABS":/tmp/plotscope.deb:ro -e "PS_SMOKE_MODE=$MODE" ubuntu:22.04 bash -c '
set -euo pipefail
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq
apt-get install -y -qq /tmp/plotscope.deb >/dev/null
# 1) 依赖闭包：任何 "not found" 都是 Depends 或包内容漏了
if ldd /usr/lib/plotscope/plotscope | grep "not found"; then
    echo "smoke: GUI 有未解析的动态库" >&2; exit 1
fi
# 2) 单入口判据：`plotscope` 无参会直接起 GUI，容器没有 DISPLAY 时 xcb 初始化失败即 abort
#    （旧脚本按"CLI 无参打印用法"判，!301 收敛成单入口后这条判据失效）。因此 CLI 与 GUI
#    都走 offscreen：--contributions 证明二进制能跑并打印声明；--smoke 建窗、跑一轮事件循环
#    后干净退出（warnings/criticals=0）。
QT_QPA_PLATFORM=offscreen /usr/lib/plotscope/plotscope --contributions > /tmp/cli.txt
grep -q "contributions:" /tmp/cli.txt || { echo "smoke: --contributions 无输出" >&2; exit 1; }
QT_QPA_PLATFORM=offscreen /usr/lib/plotscope/plotscope --smoke > /tmp/gui.txt 2>&1
grep -q "warnings=0 criticals=0" /tmp/gui.txt || { echo "smoke: --smoke 不干净" >&2; exit 1; }
# 4) 安装落点：许可文本与桌面文件必须就位
test -f /usr/share/doc/plotscope/copyright
test -f /usr/share/applications/plotscope.desktop
echo "smoke: deb 在干净 ubuntu:22.04 可装、可跑（模式=${PS_SMOKE_MODE:-full}）"
'
