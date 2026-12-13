#pragma once

// tabDoubleClickModel.h —— 编辑器页签双击语义的纯逻辑层。
//
// 基准出处（1.148.0 实测）：
//   src/vs/workbench/browser/parts/editor/multiEditorTabsControl.ts:1261-1287
//     "Double click: either pin or toggle maximized"：
//       editor = tabsModel.getEditorByIndex(tabIndex)
//       if (editor && tabsModel.isPinned(editor)):
//           switch partOptions.doubleClickTabToToggleEditorGroupSizes:
//             'maximize' -> toggleMaximizeGroup
//             'expand'   -> toggleExpandGroup
//             'off'      -> (noop)
//       else:
//           groupView.pinEditor(editor)
//   src/vs/workbench/common/editor.ts:1355  doubleClickTabToToggleEditorGroupSizes?: 'maximize' | 'expand' | 'off'
//   src/vs/workbench/browser/parts/editor/editor.ts:67 默认 'expand'
//
// 本仓承载说明（同 documentSymbols.h 的"实现范围声明"范式）：
//   * 纯决策：输入 (isPinned, mode) → 动作枚举，不含任何 Qt/ADS 依赖，便于单测逐字对位基准分支。
//   * 视图层（EditorPart）用 ADS tabBar 的 MouseButtonDblClick 事件过滤器取 tabIndex，
//     把本决策结果翻译成 groupModel->pin() 或（本仓无对位的组尺寸切换，如实裁剪）。

#include <QString>

namespace nextpilot::plotscope::workbench {

// 对位基准 doubleClickTabToToggleEditorGroupSizes 的取值域（顺序即语义，禁止重排）。
enum class DoubleClickTabAction
{
    Pin,         // 双击非固定页 → pinEditor（预览态转永久）
    ToggleGroup, // 双击已固定页且 mode ∈ {maximize, expand} → 切换组尺寸
    None,        // 双击已固定页且 mode=off / 无 editor → 无动作
};

// 对位基准 editor.ts:67 默认值 'expand'。
inline QString defaultDoubleClickTabMode() { return QStringLiteral("expand"); }

// 逐字对位基准的取值合法性（editor.ts:174 EnumVerifier: ['maximize','expand','off']）。
inline bool isDoubleClickTabModeValid(const QString &mode)
{
    return mode == QLatin1String("maximize") || mode == QLatin1String("expand") || mode == QLatin1String("off");
}

// 归一化配置值：非法值回落默认 'expand'（对位 EnumVerifier 的 defaultValue 回退）。
inline QString normalizeDoubleClickTabMode(const QString &mode)
{
    return isDoubleClickTabModeValid(mode) ? mode : defaultDoubleClickTabMode();
}

// 双击决策核心：对位 multiEditorTabsControl.ts:1270-1285。
//   hasEditor=false 表示 tabAt 没取到 editor（例如点在空白页签栏），基准此处不动作。
//   isPinned=false → Pin；isPinned=true 且 mode='off' → None；否则 → ToggleGroup。
inline DoubleClickTabAction decideDoubleClickTab(bool hasEditor, bool isPinned, const QString &mode)
{
    if (!hasEditor)
        return DoubleClickTabAction::None;
    if (!isPinned)
        return DoubleClickTabAction::Pin;
    const QString normalized = normalizeDoubleClickTabMode(mode);
    if (normalized == QLatin1String("off"))
        return DoubleClickTabAction::None;
    return DoubleClickTabAction::ToggleGroup;
}

} // namespace nextpilot::plotscope::workbench
