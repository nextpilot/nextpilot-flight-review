#!/usr/bin/env bash
# PlotScope Linux AppImage 打包（单文件、双击即用、自带 Qt 闭包）。
#
#   tools/pack/pack-appimage.sh [构建目录] [输出目录] [Qt目录]
#   默认：构建目录 = <repo>/build，输出目录 = <repo>/dist
#
# 产物：dist/PlotScope-<ver>-linux-x86_64.AppImage
#
# 与 pack-linux.sh（便携 tar.gz）的分工：
#   - AppImage 面向终端用户：一个文件，chmod +x 后双击/直接运行，Qt 依赖全在
#     只读 squashfs 里，不要求目标机装任何图形库；启动时可选自解压到 /tmp。
#   - tar.gz 面向无 FUSE 环境（容器/服务器）与只想拿 CLI 的场景。
#
# 实现：linuxdeploy + linuxdeploy-plugin-qt + appimagetool（与 PJ4 同一条工具链）。
# 工具首次运行时下载到 <repo>/.tools 并缓存；离线环境可预先放好再跑。
set -uo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
BUILD_DIR="${1:-$ROOT/build}"
OUT_DIR="${2:-$ROOT/dist}"
QT_DIR="${3:-}"

TOOLS_DIR="$ROOT/.tools"
ARCH="${ARCH:-x86_64}"

log() { printf '[appimage] %s\n' "$*"; }
die() { log "错误：$*" >&2; exit 1; }

# 当前工作台唯一产物是 plotscope-minimal：对外以单一 plotscope 名入 AppDir，
# AppRun 直接指向该入口（历史双名分流已移除）。
PRODUCT_ENV="$("${PS_PYTHON:-python3}" "$ROOT/tools/ci/check-product-bins.py" detect --build-dir "$BUILD_DIR")" \
  || die "未找到产品二进制（先构建 plotscope-minimal）"
eval "$PRODUCT_ENV"
log "产品模式=$PRODUCT_MODE  GUI=$GUI_BIN  CLI=$CLI_BIN"

# Qt 目录：参数优先，其次从 CMakeCache 的 Qt6_DIR 反推，最后用 PS_DEPS_PREFIX 安装前缀。
if [ -z "$QT_DIR" ]; then
  _qt6_dir="$(grep -E '^Qt6_DIR:PATH=' "$BUILD_DIR/CMakeCache.txt" 2>/dev/null | cut -d= -f2-)"
  if [ -n "$_qt6_dir" ] && [ -d "$_qt6_dir" ]; then
    QT_DIR="$(cd "$(dirname "$_qt6_dir")/../.." && pwd)"
  fi
fi
if [ -z "$QT_DIR" ] || [ ! -x "$QT_DIR/bin/qmake" ]; then
  # 兜底只认安装前缀：Qt 是安装的依赖，仓库内不自带第二份。
  [ -x "${PS_DEPS_PREFIX:-}/usr/bin/qmake" ] && QT_DIR="${PS_DEPS_PREFIX:-}/usr"
fi
[ -n "$QT_DIR" ] && [ -x "$QT_DIR/bin/qmake" ] || die "找不到 Qt（qmake）。用第 3 个参数指定 Qt 前缀"
log "Qt=$QT_DIR"

VERSION=""
if [ -f "$ROOT/versions.env" ]; then . "$ROOT/versions.env"; VERSION="${PS_APP_VERSION:-}"; fi
[ -z "$VERSION" ] && VERSION="$(strings "$GUI_BIN" 2>/dev/null | grep -oE '^[0-9]+\.[0-9]+\.[0-9]+(-[0-9a-f]+)?$' | head -1)"
[ -z "$VERSION" ] && VERSION="$(grep -E '^CMAKE_PROJECT_VERSION:STATIC=' "$BUILD_DIR/CMakeCache.txt" 2>/dev/null | cut -d= -f2)"
[ -z "$VERSION" ] && VERSION="$(git -C "$ROOT" describe --tags --always 2>/dev/null || echo 0.0.0)"
log "版本=$VERSION  构建目录=$BUILD_DIR"

mkdir -p "$OUT_DIR" "$TOOLS_DIR"

fetch() {
  local name="$1" url="$2" out="$TOOLS_DIR/$1"
  if [ -x "$out" ]; then return 0; fi
  log "下载 $name"
  curl -fL --retry 3 --connect-timeout 15 -o "$out.tmp" "$url" || die "下载失败：$url"
  chmod +x "$out.tmp" && mv "$out.tmp" "$out"
}

LD="$TOOLS_DIR/linuxdeploy-$ARCH.AppImage"
LDQT="$TOOLS_DIR/linuxdeploy-plugin-qt-$ARCH.AppImage"
AIT="$TOOLS_DIR/appimagetool-$ARCH.AppImage"
fetch "linuxdeploy-$ARCH.AppImage" "https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-$ARCH.AppImage" "$LD"
fetch "linuxdeploy-plugin-qt-$ARCH.AppImage" "https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases/download/continuous/linuxdeploy-plugin-qt-$ARCH.AppImage" "$LDQT"
fetch "appimagetool-$ARCH.AppImage" "https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-$ARCH.AppImage" "$AIT"

# linuxdeploy 按不带架构后缀的名字去找插件与 appimagetool，这里建软链。
ln -sfn "$LD" "$TOOLS_DIR/linuxdeploy"
ln -sfn "$LDQT" "$TOOLS_DIR/linuxdeploy-plugin-qt"
ln -sfn "$AIT" "$TOOLS_DIR/appimagetool"

# 容器/无 FUSE 环境：让 AppImage 自解压运行。
export APPIMAGE_EXTRACT_AND_RUN=1
export ARCH
export QMAKE="$QT_DIR/bin/qmake"
export LD_LIBRARY_PATH="$QT_DIR/lib:${LD_LIBRARY_PATH:-}"
# linuxdeploy-plugin-qt 通过 PATH 找同目录下的 linuxdeploy 与插件。
export PATH="$TOOLS_DIR:$PATH"

APPDIR="$OUT_DIR/AppDir"
rm -rf "$APPDIR"
mkdir -p "$APPDIR"

# 图标：desktop 里 Icon=plotscope，AppDir 根需存在 plotscope.png（.DirIcon 由工具生成）。
cp "$ROOT/packaging/linux/plotscope.png" "$APPDIR/plotscope.png"
cp "$ROOT/packaging/linux/plotscope-512.png" "$APPDIR/plotscope-512.png" 2>/dev/null || true

# linuxdeploy 按可执行文件 basename 落到 usr/bin。对外唯一入口名是 plotscope，
# 先按该名字复制到临时目录，保证 AppDir 内只出现 usr/bin/plotscope。
BIN_STAGE="$(mktemp -d)"
APP_BIN="$BIN_STAGE/plotscope"
cp "$GUI_BIN" "$APP_BIN"

# 应用只使用 QSQLITE（state.vscdb）。linuxdeploy-plugin-qt 会把 Qt 的整个
# sqldrivers 目录搬进 AppDir，其中 mimer/mysql/odbc/psql 等第三方驱动依赖闭源或
# 系统库（如 libqsqlmimer.so → libmimerapi.so），CI 上解析不到会让 qt 插件直接
# exit 1。收集依赖前临时隔离除 libqsqlite.so 之外的 sqldrivers，结束后原样恢复，
# 不改动 Qt 安装本身。
SQLDRIVERS_DIR="$QT_DIR/plugins/sqldrivers"
SQLDRIVERS_HOLD=""
cleanup() {
  if [ -n "$SQLDRIVERS_HOLD" ] && [ -d "$SQLDRIVERS_HOLD" ]; then
    for drv in "$SQLDRIVERS_HOLD"/*.so; do
      [ -e "$drv" ] && mv -f "$drv" "$SQLDRIVERS_DIR/"
    done
    rm -rf "$SQLDRIVERS_HOLD"
  fi
  rm -rf "$BIN_STAGE"
}
trap cleanup EXIT
if [ -d "$SQLDRIVERS_DIR" ]; then
  SQLDRIVERS_HOLD="$(mktemp -d)"
  for drv in "$SQLDRIVERS_DIR"/*.so; do
    [ -e "$drv" ] || continue
    case "$(basename "$drv")" in
      libqsqlite.so) ;; # 保留：应用唯一使用的 SQL 驱动
      *) mv -f "$drv" "$SQLDRIVERS_HOLD/" ;;
    esac
  done
fi

log "linuxdeploy 收集依赖（Qt 插件 + 单一产品可执行文件）"
"$LD" --appdir "$APPDIR" \
  --executable "$APP_BIN" \
  --desktop-file "$ROOT/packaging/linux/plotscope.desktop" \
  --icon-file "$ROOT/packaging/linux/plotscope.png" \
  --plugin qt 2>&1 | sed 's/^/[linuxdeploy] /' || die "linuxdeploy 失败"

# 这里不能用 `--output appimage`：linuxdeploy 会在补 offscreen 插件、覆写 AppRun
# 之前就把 AppImage 打出来，产物只带 xcb 且 AppRun 还是它自己的软链版本，
# 无头冒烟必挂。先只做 AppDir，最后一步用 appimagetool 统一打包。

# 许可文本进 AppDir（usr/share/doc/plotscope），与 deb/tar.gz 保持同一口径。
mkdir -p "$APPDIR/usr/share/doc/plotscope"
cp "$ROOT/LICENSE" "$APPDIR/usr/share/doc/plotscope/LICENSE"
cp "$ROOT/THIRD_PARTY_NOTICES.md" "$APPDIR/usr/share/doc/plotscope/"
cp -a "$ROOT/licenses" "$APPDIR/usr/share/doc/plotscope/licenses"
log "许可文本已放入 AppDir/usr/share/doc/plotscope"

# 无头环境（CI/服务器）用 offscreen 插件跑冒烟；linuxdeploy 只按依赖挑到了 xcb。
if [ -f "$QT_DIR/plugins/platforms/libqoffscreen.so" ]; then
  cp -f "$QT_DIR/plugins/platforms/libqoffscreen.so" "$APPDIR/usr/plugins/platforms/"
fi

# 覆写 AppRun：对外唯一入口 plotscope，直接 exec（无 CLI 分流）。
# 注意 linuxdeploy 建的 AppRun 是软链（指向 usr/bin/plotscope），必须先删，
# 否则 cat 会穿透软链覆盖真正的二进制。
rm -f "$APPDIR/AppRun"
cat > "$APPDIR/AppRun" <<'APPRUN'
#!/bin/sh
set -e
HERE="$(dirname "$(readlink -f "$0")")"
export QT_QPA_PLATFORM_PLUGIN_PATH="$HERE/usr/plugins/platforms"
export LD_LIBRARY_PATH="$HERE/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
exec "$HERE/usr/bin/plotscope" "$@"
APPRUN
chmod +x "$APPDIR/AppRun"

# 打包必须发生在「补 offscreen 插件 + 覆写 AppRun」之后，顺序错了就是坏包。
DEST="$OUT_DIR/PlotScope-${VERSION}-linux-${ARCH}.AppImage"
log "appimagetool 打包：$DEST"
"$AIT" --no-appstream "$APPDIR" "$DEST" 2>&1 | sed 's/^/[appimagetool] /' || die "appimagetool 失败"
[ -f "$DEST" ] || die "未生成 $DEST"
chmod +x "$DEST"
log "完成：${DEST}（$(du -h "$DEST" | cut -f1)）"
