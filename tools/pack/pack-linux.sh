#!/usr/bin/env bash
# PlotScope Linux 发布包打包（便携 tar.gz，解压即用）。
#
#   tools/pack/pack-linux.sh [构建目录] [输出目录]
#   默认：构建目录 = <repo>/build，输出目录 = <repo>/dist
#
# 产物：dist/plotscope-<ver>-linux-x86_64.tar.gz，解压后目录结构：
#   plotscope              # strip 后的产品可执行文件（对外唯一入口名）
#   lib/                   # Qt / ADS / 自定义 .so（系统库不打包）
#   plugins/platforms/     # Qt 平台插件（xcb / offscreen 等）
#   plugins/sqldrivers/    # Qt SQL 驱动（QSQLITE，state.vscdb 落盘用）
#   qt.conf                # 让 Qt 从包内相对路径找插件
#   run.sh                 # 兜底启动脚本（patchelf 不可用或 RPATH 失效时用）
#
# 对外只暴露单一入口名 plotscope。历史包曾以 plotscope-gui / plotscope 双名入包，
# 但工作台只产出一个二进制（plotscope-minimal），两名实为同一文件，已收敛为一名；
# 将来若有独立 CLI，按 VSCode code / code-tunnel 模式单独开卡（见 IKZV58）。
#
# 策略：
#   - 有 patchelf → 给二进制和库写 $ORIGIN 相对 RPATH，不设任何环境变量即可启动；
#   - 无 patchelf → 退化到 run.sh 里 export LD_LIBRARY_PATH；
#   - 系统库（/lib、/usr/lib、/lib64）不打包，依赖目标机器自带 glibc/stdc++ 等基础库。
set -uo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
BUILD_DIR="${1:-$ROOT/build}"
OUT_DIR="${2:-$ROOT/dist}"
log() { printf '[pack-linux] %s\n' "$*"; }
die() { log "错误：$*" >&2; exit 1; }

# 当前工作台唯一产物是 plotscope-minimal：对外以单一 plotscope 名入 stage，
# 下游 AppRun/desktop/RPATH 逻辑按单一入口收敛。
PRODUCT_ENV="$("${PS_PYTHON:-python3}" "$ROOT/tools/ci/check-product-bins.py" detect --build-dir "$BUILD_DIR")" \
  || die "未找到产品二进制（先构建 plotscope-minimal）"
eval "$PRODUCT_ENV"
log "产品模式=$PRODUCT_MODE  GUI=$GUI_BIN  CLI=$CLI_BIN"
command -v ldd >/dev/null || die "缺 ldd"
HAS_PATCHELF=0
command -v patchelf >/dev/null 2>&1 && HAS_PATCHELF=1

# 版本：优先用二进制里的版本串，退化为 CMakeCache 的 PROJECT_VERSION，再退化为 git describe
VERSION=""
if [ -f "$ROOT/versions.env" ]; then . "$ROOT/versions.env"; VERSION="${PS_APP_VERSION:-}"; fi
[ -z "$VERSION" ] && VERSION="$(strings "$GUI_BIN" 2>/dev/null | grep -oE '^[0-9]+\.[0-9]+\.[0-9]+(-[0-9a-f]+)?$' | head -1)"
[ -z "$VERSION" ] && VERSION="$(grep -E '^CMAKE_PROJECT_VERSION:STATIC=' "$BUILD_DIR/CMakeCache.txt" 2>/dev/null | cut -d= -f2)"
[ -z "$VERSION" ] && VERSION="$(git -C "$ROOT" describe --tags --always --dirty 2>/dev/null || echo unknown)"
PKG="plotscope-${VERSION}-linux-x86_64"
STAGE="$OUT_DIR/$PKG"
ARCHIVE="$OUT_DIR/$PKG.tar.gz"

log "版本=$VERSION  构建目录=$BUILD_DIR"
if [ "$HAS_PATCHELF" = 1 ]; then
  log "patchelf: 有"
else
  log "patchelf: 无（将用 run*.sh 兜底）"
fi
rm -rf "$STAGE" && mkdir -p "$STAGE/lib" "$STAGE/plugins/platforms"

# ---- 0. 许可文本（BSD-3 与 LGPL 都要求随分发附带；deb/AppImage/macOS 复用这一份）----
cp "$ROOT/LICENSE" "$STAGE/LICENSE"
cp "$ROOT/THIRD_PARTY_NOTICES.md" "$STAGE/THIRD_PARTY_NOTICES.md"
mkdir -p "$STAGE/licenses"
cp "$ROOT"/licenses/*.txt "$STAGE/licenses/"
log "许可文本：LICENSE + THIRD_PARTY_NOTICES.md + licenses/（$(ls "$STAGE/licenses" | wc -l) 份）"

# ---- 1. strip 后的唯一产品二进制 ----
BIN_STAGE="$STAGE/plotscope"
cp "$GUI_BIN" "$BIN_STAGE"
strip "$BIN_STAGE" 2>/dev/null || log "警告：plotscope strip 失败，包体偏大"
log "二进制：plotscope $(du -h "$BIN_STAGE" | cut -f1)"

# ---- 2. 收集动态依赖 ----
# 单一产品二进制，只对它跑 ldd 收集依赖。
QT_LIB=""
while IFS= read -r line; do
  case "$line" in
    *libQt6Core.so*) p="${line#*=> }"; p="${p%% (*}"; p="$(echo "$p" | xargs)";
      [ -f "$p" ] && QT_LIB="$(dirname "$p")" && break ;;
  esac
done < <(LD_LIBRARY_PATH="${LD_LIBRARY_PATH:-}" ldd "$GUI_BIN" 2>/dev/null)
# ldd 经 LD_LIBRARY_PATH 命中时可能打印相对路径，后面按 / 前缀判定
# 「是否系统库」就全部落空。先钉成绝对路径，收集才可靠。
[ -n "$QT_LIB" ] && QT_LIB="$(cd "$QT_LIB" && pwd)"
[ -n "$QT_LIB" ] && log "Qt 库目录：$QT_LIB"

declare -A COPIED=()
copy_lib() {
  local src="$1" dstbase soname
  src="$(readlink -f "$src" 2>/dev/null)" || return 0
  [ -f "$src" ] || return 0
  # 关键：按 SONAME 命名（二进制按 SONAME 找库，如 libQt6Network.so.6），
  # 不能只用 realpath 的文件名（libQt6Network.so.6.4.2），否则加载器找不到。
  soname="$(patchelf --print-soname "$src" 2>/dev/null || true)"
  dstbase="${soname:-$(basename "$src")}"
  # 系统库不打包（glibc / libstdc++ / libm 等基础库由目标系统提供）
  case "$src" in
    /lib/*|/lib64/*|/usr/lib/*|/usr/lib64/*|/usr/local/lib/*) return 0 ;;
  esac
  [ -n "${COPIED[$dstbase]:-}" ] && return 0
  cp -L "$src" "$STAGE/lib/$dstbase" 2>/dev/null || return 0
  COPIED[$dstbase]=1
  # 递归收集该库自身的依赖（Qt 库之间互相依赖）
  while IFS= read -r line; do
    local p="${line#*=> }"; p="${p%% (*}"; p="$(echo "$p" | xargs)"
    p="$(readlink -f "$p" 2>/dev/null || true)"   # 相对命中也要落成绝对路径
    case "$p" in /*) [ -f "$p" ] && copy_lib "$p" ;; esac
  done < <(LD_LIBRARY_PATH="${QT_LIB:-}" ldd "$src" 2>/dev/null | grep '=> ')
}

collect_deps_of() {
  while IFS= read -r line; do
    local_p="${line#*=> }"; local_p="${local_p%% (*}"; local_p="$(echo "$local_p" | xargs)"
    local_p="$(readlink -f "$local_p" 2>/dev/null || true)"
    case "$local_p" in /*) [ -f "$local_p" ] && copy_lib "$local_p" ;; esac
  done < <(LD_LIBRARY_PATH="${QT_LIB:-}" ldd "$1" 2>/dev/null | grep '=> ')
}
collect_deps_of "$GUI_BIN"

# ---- 3. Qt 平台插件 ----
QT_ROOT=""
[ -n "$QT_LIB" ] && QT_ROOT="$(dirname "$QT_LIB")"   # .../usr/lib/x86_64-linux-gnu -> .../usr/lib
PLUGIN_SRC=""
for d in "${QT_LIB}/qt6/plugins/platforms" "$QT_ROOT/qt6/plugins/platforms" \
         "$QT_ROOT/plugins/platforms" /opt/ng-deps/usr/lib/x86_64-linux-gnu/qt6/plugins/platforms; do
  [ -d "$d" ] && { PLUGIN_SRC="$d"; break; }
done
if [ -n "$PLUGIN_SRC" ]; then
  cp "$PLUGIN_SRC"/libqoffscreen.so "$STAGE/plugins/platforms/" 2>/dev/null || true
  cp "$PLUGIN_SRC"/libqxcb.so "$STAGE/plugins/platforms/" 2>/dev/null || true
  log "平台插件：$(ls "$STAGE/plugins/platforms" | tr '\n' ' ')"
else
  log "警告：未找到 Qt 平台插件目录，GUI 离屏启动可能失败（CLI 不受影响）"
fi

# ---- 3b. Qt SQL 驱动（QSQLITE）----
# 应用把 state.vscdb 落在本地，Qt6Sql 只是接口，真正打开 SQLite 靠 sqldrivers/libqsqlite.so。
# AppImage 由 linuxdeploy 自动收 sqldrivers；deb / tar.gz 复用本 stage，必须显式带上唯一
# 使用的 libqsqlite.so。否则装到干净机器上 QSqlDatabase::addDatabase("QSQLITE") 失败，
# 存储服务退化为内存态并打 qWarning，冒烟测试按 warnings>0 判红（pack-dryrun 曾因此挂）。
# 只带 QSQLITE：其余 mimer/mysql/odbc/psql 驱动依赖闭源或系统库，产品用不到（见 pack-appimage.sh）。
SQLDRV_SRC=""
for d in "${QT_LIB}/qt6/plugins/sqldrivers" "$QT_ROOT/qt6/plugins/sqldrivers" \
         "$QT_ROOT/plugins/sqldrivers" /opt/ng-deps/usr/lib/x86_64-linux-gnu/qt6/plugins/sqldrivers; do
  [ -f "$d/libqsqlite.so" ] && { SQLDRV_SRC="$d"; break; }
done
[ -n "$SQLDRV_SRC" ] || die "未找到 Qt 的 sqldrivers/libqsqlite.so（应用需要 QSQLITE 打开 state.vscdb）"
mkdir -p "$STAGE/plugins/sqldrivers"
cp "$SQLDRV_SRC/libqsqlite.so" "$STAGE/plugins/sqldrivers/" || die "拷 libqsqlite.so 失败"
log "SQL 驱动：plugins/sqldrivers/libqsqlite.so（来自 $SQLDRV_SRC）"

# 插件自身也有依赖：libqxcb 需要 Qt6XcbQpa / Qt6OpenGL 与一批 xcb 库。
# 只拷插件不收集它的 Qt 依赖，就会出现「构建机能跑、装到别人机器上 GUI 起不来」：
# 构建机靠系统里的 Qt 兜住了，发行包里没有。系统库仍由 deb 的 Depends 解析。
# 平台插件与 SQL 驱动都要收依赖：只拷插件不收集它的 Qt 依赖，就会出现
# 「构建机能跑、装到别人机器上起不来」；系统库仍由 deb 的 Depends 解析。
for p in "$STAGE"/plugins/*/*.so; do
  [ -f "$p" ] && collect_deps_of "$p"
done

LIB_COUNT="$(find "$STAGE/lib" -maxdepth 1 -type f | wc -l)"
log "已打包依赖库：$LIB_COUNT 个（产品二进制+插件并集）"

# ---- 4. RPATH（有 patchelf 时做到解压即用）----
if [ "$HAS_PATCHELF" = 1 ]; then
  # 产品二进制与库都指向包内 lib/；插件指向上一级 lib/
  patchelf --set-rpath '$ORIGIN/lib' "$BIN_STAGE" 2>/dev/null || log "警告：plotscope RPATH 设置失败"
  for f in "$STAGE"/lib/*.so*; do
    [ -f "$f" ] && patchelf --set-rpath '$ORIGIN' "$f" 2>/dev/null || true
  done
  for f in "$STAGE"/plugins/*/*.so; do
    [ -f "$f" ] && patchelf --set-rpath '$ORIGIN/../../lib' "$f" 2>/dev/null || true
  done
  log "已写入相对 RPATH（\$ORIGIN）"
fi

# ---- 4b. qt.conf：让 GUI 从包内相对路径找插件（RPATH 只管 .so，管不了插件目录）----
cat > "$STAGE/qt.conf" <<'EOF'
[Paths]
Plugins = plugins
EOF
log "已写入 qt.conf（Plugins=plugins）"

# ---- 5. run.sh 兜底 ----
cat > "$STAGE/run.sh" <<'EOF'
#!/usr/bin/env bash
# 兜底启动：RPATH 已生效时非必需；失效时用它补齐路径。
cd "$(dirname "$0")" || exit 1
export LD_LIBRARY_PATH="$PWD/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export QT_PLUGIN_PATH="$PWD/plugins${QT_PLUGIN_PATH:+:$QT_PLUGIN_PATH}"
export QT_QPA_PLATFORM_PLUGIN_PATH="$PWD/plugins/platforms${QT_QPA_PLATFORM_PLUGIN_PATH:+:$QT_QPA_PLATFORM_PLUGIN_PATH}"
exec ./plotscope "$@"
EOF
chmod +x "$STAGE/run.sh"

# ---- 6. 打 tar.gz ----
mkdir -p "$OUT_DIR"
tar -czf "$ARCHIVE" -C "$OUT_DIR" "$PKG"
log "打包完成：${ARCHIVE}（$(du -h "$ARCHIVE" | cut -f1)）"
log "解压即用：tar -xzf $(basename "$ARCHIVE") && cd $PKG && ./plotscope"
