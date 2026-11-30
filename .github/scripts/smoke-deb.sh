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
if ldd /usr/lib/plotscope/plotscope-gui | grep "not found"; then
    echo "smoke: GUI 有未解析的动态库" >&2; exit 1
fi
if [ "${PS_SMOKE_MODE:-full}" = minimal ]; then
    # 工作台模式：CLI/GUI 都是 plotscope-minimal，用真实无头判据。
    # --contributions 打印 "contributions: 0" 且 rc=0（零业务声明反证）。
    # minimal 也构造 QApplication，必须 offscreen——否则容器里无 DISPLAY 会 abort。
    QT_QPA_PLATFORM=offscreen /usr/lib/plotscope/plotscope --contributions > /tmp/cli.txt
    grep -q "contributions:" /tmp/cli.txt || { echo "smoke: minimal --contributions 无输出" >&2; exit 1; }
    # --smoke 建窗、跑一轮事件循环后干净退出（warnings/criticals=0）。
    QT_QPA_PLATFORM=offscreen /usr/lib/plotscope/plotscope --smoke > /tmp/gui.txt 2>&1
    grep -q "warnings=0 criticals=0" /tmp/gui.txt || { echo "smoke: minimal --smoke 不干净" >&2; exit 1; }
else
    # 2) CLI 无参打印用法并退 0
    plotscope > /tmp/cli.txt
    grep -q "用法\|Usage" /tmp/cli.txt || { echo "smoke: CLI 没有打印用法" >&2; exit 1; }
    # 3) GUI 离屏启动到 --help：QApplication 构造成功才会解析参数
    QT_QPA_PLATFORM=offscreen plotscope-gui --help > /tmp/gui.txt
    grep -q "Usage\|用法" /tmp/gui.txt || { echo "smoke: GUI --help 没有输出" >&2; exit 1; }
fi
# 4) 安装落点：许可文本与桌面文件必须就位
test -f /usr/share/doc/plotscope/copyright
test -f /usr/share/applications/plotscope.desktop
echo "smoke: deb 在干净 ubuntu:22.04 可装、可跑（模式=${PS_SMOKE_MODE:-full}）"
'
