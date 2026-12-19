#pragma once

// 对位 VSCode `vs/workbench/browser/parts/editor/multiEditorTabsControl.ts`（1.148.0 / 661626d0）
// 里的双击语义：基准在 `create()` 里给 tab 容器挂 onDidDoubleClick，分支写在
//   multiEditorTabsControl.ts:1261-1287  "Double click: either pin or toggle maximized"
//     editor = tabsModel.getEditorByIndex(tabIndex)
//     if (editor && tabsModel.isPinned(editor)):
//         switch partOptions.doubleClickTabToToggleEditorGroupSizes:
//           'maximize' -> toggleMaximizeGroup
//           'expand'   -> toggleExpandGroup
//           'off'      -> (noop)
//     else:
//         groupView.pinEditor(editor)
// 取值域与默认值见 `workbench/common/editor.ts:1355`（'maximize' | 'expand' | 'off'）与
// `workbench/browser/parts/editor/editor.ts:67`（默认 'expand'）。
//
// 本仓承载说明：
//   * 基准把这段写成匿名的内联回调，没有独立函数名；本仓按 C++ 承载提成
//     `MultiEditorTabsControl::onTabDoubleClick`，保留"纯决策 + 调用方执行"分层，便于单测
//     逐字对位基准三分支。header-only（无 Qt Widgets 依赖），与 `editorInput.h` 同风格。
//   * 视图侧（本仓的 `EditorPart`）用 ADS tabBar 的 MouseButtonDblClick 事件过滤器取 tabIndex，
//     再把决策结果翻译成 `EditorGroupModel::pin()`；ADS 没有 VSCode editor group 的
//     maximize/expand 尺寸概念，`ToggleGroup` 在本仓无对位动作（如实裁剪，不造假命令）。

#include <QString>

namespace nextpilot::plotscope::workbench {

// 对位基准 `MultiEditorTabsControl`（本仓只承载其中的页签双击分支，其余多页签布局由 ADS 承载）。
class MultiEditorTabsControl
{
public:
    // 对位基准 doubleClickTabToToggleEditorGroupSizes 的取值域（顺序即语义，禁止重排）。
    // 语言差异可豁免：基准是该配置项的字面量取值域（无具名类型），C++ 以 enum class 承载；
    // 各项语义与顺序逐一对位，只换实现形式，功能与结果一致。
    enum class DoubleClickTabAction
    {
        Pin,         // 双击非固定页 → pinEditor（预览态转永久）
        ToggleGroup, // 双击已固定页且 mode ∈ {maximize, expand} → 切换组尺寸
        None,        // 双击已固定页且 mode=off / 无 editor → 无动作
    };

    // 对位基准 editor.ts:67 默认值 'expand'。
    static inline QString defaultDoubleClickTabMode() { return QStringLiteral("expand"); }

    // 逐字对位基准的取值合法性（editor.ts:174 EnumVerifier: ['maximize','expand','off']）。
    static inline bool isDoubleClickTabModeValid(const QString &mode)
    {
        return mode == QLatin1String("maximize") || mode == QLatin1String("expand") || mode == QLatin1String("off");
    }

    // 归一化配置值：非法值回落默认 'expand'（对位 EnumVerifier 的 defaultValue 回退）。
    static inline QString normalizeDoubleClickTabMode(const QString &mode)
    {
        return isDoubleClickTabModeValid(mode) ? mode : defaultDoubleClickTabMode();
    }

    // 双击决策核心：对位 multiEditorTabsControl.ts:1270-1285。
    //   hasEditor=false 表示 tabAt 没取到 editor（例如点在空白页签栏），基准此处不动作。
    //   isPinned=false → Pin；isPinned=true 且 mode='off' → None；否则 → ToggleGroup。
    static inline DoubleClickTabAction onTabDoubleClick(bool hasEditor, bool isPinned, const QString &mode)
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
};

} // namespace nextpilot::plotscope::workbench
