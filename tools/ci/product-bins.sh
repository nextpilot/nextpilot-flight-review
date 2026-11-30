#!/usr/bin/env bash
# 产品二进制探测（打包脚本单一真相源）。
#
# 完整产品（plotscope-gui + plotscope）由 src/product 的完整装配 target 产出；
# 当前工作台模式默认只产出空工作台 plotscope-minimal。本辅助按「完整优先、
# minimal 回退」探测，完整 target 重建后无需改任何调用方即自动切回完整打包。
#
# 用法（在打包脚本里 source）：
#   source "$ROOT/tools/ci/product-bins.sh"
#   detect_product_bins "$BUILD_DIR"      # 失败即 die（未构建任何产品二进制）
# 结果（导出）：
#   PRODUCT_MODE=full|minimal
#   GUI_BIN / CLI_BIN   完整模式：两个真实二进制；minimal 模式：均指向 plotscope-minimal
#   GUI_NAME/CLI_NAME   阶段/stage 内使用的可执行名，恒为 plotscope-gui/plotscope——
#                       AppRun、desktop、deb wrapper 都按这两个名字引用，与探测模式无关
#   HEADLESS_ARG        无头自检参数（full: --help；minimal: --contributions）

detect_product_bins() {
  local build_dir="$1"
  local full_gui="$build_dir/src/product/assembly/plotscope-gui"
  local full_cli="$build_dir/src/product/plotscope"
  local min_bin="$build_dir/src/code/electron-browser/workbench/plotscope-minimal"

  # stage/AppDir 里的可执行名恒定，AppRun/desktop/deb wrapper 都按这两个名字引用。
  GUI_NAME=plotscope-gui
  CLI_NAME=plotscope
  if [ -f "$full_gui" ] && [ -f "$full_cli" ]; then
    PRODUCT_MODE=full
    GUI_BIN="$full_gui"
    CLI_BIN="$full_cli"
    HEADLESS_ARG=--help
  elif [ -f "$min_bin" ]; then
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
