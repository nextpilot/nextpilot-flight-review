#!/usr/bin/env bash
# deb 干净容器冒烟：在官方 ubuntu:22.04 里 apt 安装，再跑 CLI 与离屏 GUI。
#
# 用法：tools/ci/smoke-deb.sh <deb 文件>
#
# 为什么必须换环境：depends 写漏、包内 .so 没带够，在构建机上永远看不见——
# 构建机装着整套 Qt 与 xcb，dlopen 一个不缺。只有干净基础镜像能暴露「装完起不来」。
#
# 没有 docker 时跳过（本地开发常见），CI 的 ubuntu runner 一定有。
set -uo pipefail

DEB="${1:?用法：smoke-deb.sh <deb>}"
[ -f "$DEB" ] || { echo "[smoke-deb] 找不到 $DEB" >&2; exit 2; }
if ! command -v docker >/dev/null 2>&1; then
    echo "[smoke-deb] 跳过：本机没有 docker（CI 会真跑）"
    exit 0
fi

DEB_ABS="$(cd "$(dirname "$DEB")" && pwd)/$(basename "$DEB")"
echo "[smoke-deb] 容器内安装 $(basename "$DEB") ..."
docker run --rm -v "$DEB_ABS":/tmp/plotscope.deb:ro ubuntu:22.04 bash -c '
set -euo pipefail
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq
apt-get install -y -qq /tmp/plotscope.deb >/dev/null
# 1) 依赖闭包：任何 "not found" 都是 Depends 或包内容漏了
if ldd /usr/lib/plotscope/plotscope-gui | grep "not found"; then
    echo "smoke: GUI 有未解析的动态库" >&2; exit 1
fi
# 2) CLI 无参打印用法并退 0
plotscope > /tmp/cli.txt
grep -q "用法\|Usage" /tmp/cli.txt || { echo "smoke: CLI 没有打印用法" >&2; exit 1; }
# 3) GUI 离屏启动到 --help：QApplication 构造成功才会解析参数
QT_QPA_PLATFORM=offscreen plotscope-gui --help > /tmp/gui.txt
grep -q "Usage\|用法" /tmp/gui.txt || { echo "smoke: GUI --help 没有输出" >&2; exit 1; }
# 4) 安装落点：许可文本与桌面文件必须就位
test -f /usr/share/doc/plotscope/copyright
test -f /usr/share/applications/plotscope.desktop
echo "smoke: deb 在干净 ubuntu:22.04 可装、可跑（CLI + 离屏 GUI）"
'
