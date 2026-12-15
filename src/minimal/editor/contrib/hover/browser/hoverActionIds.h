#pragma once

// hoverActionIds.h —— 对位 VSCode `editor/contrib/hover/browser/hoverActionIds.ts`
// （1.148.0，id/label 常量逐字）。

namespace nextpilot::plotscope::editor::hoverActionIds {

inline const char *const SHOW_OR_FOCUS_HOVER_ACTION_ID = "editor.action.showHover";
inline const char *const SHOW_DEFINITION_PREVIEW_HOVER_ACTION_ID = "editor.action.showDefinitionPreviewHover";
inline const char *const HIDE_HOVER_ACTION_ID = "editor.action.hideHover";
inline const char *const SCROLL_UP_HOVER_ACTION_ID = "editor.action.scrollUpHover";
inline const char *const SCROLL_DOWN_HOVER_ACTION_ID = "editor.action.scrollDownHover";
inline const char *const SCROLL_LEFT_HOVER_ACTION_ID = "editor.action.scrollLeftHover";
inline const char *const SCROLL_RIGHT_HOVER_ACTION_ID = "editor.action.scrollRightHover";
inline const char *const PAGE_UP_HOVER_ACTION_ID = "editor.action.pageUpHover";
inline const char *const PAGE_DOWN_HOVER_ACTION_ID = "editor.action.pageDownHover";
inline const char *const GO_TO_TOP_HOVER_ACTION_ID = "editor.action.goToTopHover";
inline const char *const GO_TO_BOTTOM_HOVER_ACTION_ID = "editor.action.goToBottomHover";
inline const char *const INCREASE_HOVER_VERBOSITY_ACTION_ID = "editor.action.increaseHoverVerbosityLevel";
inline const char *const DECREASE_HOVER_VERBOSITY_ACTION_ID = "editor.action.decreaseHoverVerbosityLevel";
// 对位 label 常量（INCREASE_HOVER_VERBOSITY_ACTION_LABEL 等，1.148.0 文案逐字）。
inline const char *const INCREASE_HOVER_VERBOSITY_ACTION_LABEL = "Increase Hover Verbosity Level";
inline const char *const DECREASE_HOVER_VERBOSITY_ACTION_LABEL = "Decrease Hover Verbosity Level";

} // namespace nextpilot::plotscope::editor::hoverActionIds
