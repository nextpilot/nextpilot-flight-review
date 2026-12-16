#pragma once

// fontZoom.h —— 对位 VSCode `editor/contrib/fontZoom/browser/fontZoom.ts`
// （1.148.0，58 行）：编辑器字体缩放三动作。
//
// 基准出处：EditorFontZoomIn（:14）/EditorFontZoomOut（:26）/EditorFontZoomReset（:38）
// 三个 EditorAction，注册面 :53-55。
//
// 载体差异（登记）：
//   1. 基准 EditorZoom.setZoomLevel 驱动 fontInfo 1.1^level 倍率重排；本仓经
//      common/config/editorZoom.h（EditorZoom）状态模块 → widget 注册回调应用 SCI_SETZOOM
//      （1 级 ≈ ±1pt，见 editorZoom.h 差异 2）。
//   2. 基准 run(accessor, editor) 不用 editor 形参（全局缩放）——保持签名一致，形参弃用。

namespace nextpilot::plotscope::editor {
// （无新增公共契约：三动作为本单元私有，注册面经 EditorExtensionsRegistry）
} // namespace nextpilot::plotscope::editor
