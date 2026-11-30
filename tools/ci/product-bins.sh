#!/usr/bin/env bash
# 产品二进制探测（打包脚本单一真相源）。
#
# 旧 product 装配层已删除，完整产品入口尚未按 VSCode 贡献模型重建；
# 当前唯一产物是 plotscope-minimal，本辅助只探测它。
#
# 用法（在打包脚本里 source）：
#   source "$ROOT/tools/ci/product-bins.sh"
#   detect_product_bins "$BUILD_DIR"      # 失败即 die（未构建任何产品二进制）
# 结果（导出）：
#   PRODUCT_MODE=minimal
#   GUI_BIN / CLI_BIN   均指向 plotscope-minimal
#   GUI_NAME/CLI_NAME   阶段/stage 内使用的可执行名，恒为 plotscope-gui/plotscope——
#                       AppRun、desktop、deb wrapper 都按这两个名字引用，与探测模式无关
#   HEADLESS_ARG        无头自检参数（--contributions）

detect_product_bins() {
  local build_dir="$1"
  local min_bin="$build_dir/src/code/electron-browser/workbench/plotscope-minimal"

  # stage/AppDir 里的可执行名恒定，AppRun/desktop/deb wrapper 都按这两个名字引用。
  GUI_NAME=plotscope-gui
  CLI_NAME=plotscope
  if [ -f "$min_bin" ]; then
    PRODUCT_MODE=minimal
    GUI_BIN="$min_bin"
    CLI_BIN="$min_bin"
    HEADLESS_ARG=--contributions
  else
    return 1
  fi
  export PRODUCT_MODE GUI_BIN CLI_BIN GUI_NAME CLI_NAME HEADLESS_ARG
  return 0
}
