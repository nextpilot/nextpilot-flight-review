#pragma once

// editorNavigationQuickAccess.h —— 对位 VSCode
// `editor/contrib/quickAccess/browser/editorNavigationQuickAccess.ts`（1.148.0）。
//
// 基准出处：IQuickAccessTextEditorContext（:30）、IEditorNavigationQuickAccessOptions
// （:40）、AbstractEditorNavigationQuickAccessProvider（:50 abstract provideWithoutTextEditor/
// :82 doProvide/:138 provideWithTextEditor abstract、:160 canAcceptInBackground、:193
// addDecorations/clearDecorations、:206 'quick-access-range-highlight' 装饰）。
//
// 载体差异（登记）：
//   1. IQuickPick picker（workbench quickinput，ps_workbench_browser）不可反向依赖——
//      本文件为纯逻辑承载：provideFromEditor(query) 直接产候选 + accept 语义；
//      picker 呈现与事件接线 → workbench 同构承载（workbench.cpp
//      m_gotoProvider/m_symbolsProvider/m_commandsProvider 注册 ':' '@' '>' 三面，
//      与基准 workbench/contrib/codeEditor 的 provider 注册面语义一致）。
//   2. 'quick-access-range-highlight' 装饰（:206-220 ModelDecorationOptions）不承载
//      （本仓编辑器无 decoration 收集面）——高亮语义收敛为 reveal + 临时选区。

#include <QString>

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"

namespace nextpilot::plotscope::editor {

// 对位 editorNavigationQuickAccess.ts :40 IEditorNavigationQuickAccessOptions。
struct EditorNavigationQuickAccessOptions
{
    bool canAcceptInBackground = false;
};

// 对位 :30 IQuickAccessTextEditorContext（picker → editor 上下文；载体：编辑器直取）。
struct QuickAccessTextEditorContext
{
    scintillaeditor::ScintillaEditorWidget *editor = nullptr;
};

// 对位 :50 AbstractEditorNavigationQuickAccessProvider。
class AbstractEditorNavigationQuickAccessProvider
{
public:
    explicit AbstractEditorNavigationQuickAccessProvider(
        const EditorNavigationQuickAccessOptions &options = EditorNavigationQuickAccessOptions())
        : m_options(options)
    {
    }
    virtual ~AbstractEditorNavigationQuickAccessProvider() = default;

protected:
    // 对位 :56 provide / :138 provideWithTextEditor：query → 候选由子类实现。
    // 返回 false = 基准 provideWithoutTextEditor 路径（无编辑器）。
    virtual bool provideWithTextEditor(const QuickAccessTextEditorContext &context, const QString &query,
                                       QString &error) = 0;

    // 对位 :160 getModel(editor)：无模型返回空（基准 getModel → null 同构）。
    static bool hasModel(scintillaeditor::ScintillaEditorWidget *editor) { return editor && editor->hasModel(); }

    // 对位 :190 goToLocation(picker, {range, preserveFocus})：setSelection(…, JUMP) →
    // revealRangeInCenter(range, ScrollType.Smooth) → 非 preserveFocus 时 focus()。
    void goToLocation(scintillaeditor::ScintillaEditorWidget *editor, const core::Range &range, bool preserveFocus);

    // 对位 :193 addDecorations/clearDecorations：临时选区承载（reveal 后清）。
    void addDecorations(scintillaeditor::ScintillaEditorWidget *editor, int lineNumber, int column);

    const EditorNavigationQuickAccessOptions m_options;
};

} // namespace nextpilot::plotscope::editor
