#pragma once

// referencesController.h —— 对位 VSCode
// `editor/contrib/gotoSymbol/browser/peek/referencesController.ts`（1.148.0）。
//
// 基准出处：ReferencesController（:60 ID 'editor.contrib.referencesController'，:80
// closeWidget、:95 toggleWidget(range, model, 'peek')、:150 _openReference、
// :180 openReference/acceptSelectedReferences 面）、ReferencesWidget（:220 派生
// PeekViewWidget）、LayoutData、ctxReferencesSearchVisible。
//
// 载体差异（登记）：
//   1. ReferencesWidget 的树视图（referencesTree.ts RefTree + referencesWidget.css 渲染）
//      收敛为标签列表承载（fillBody QFrame + QLabel 行集——PeekViewWidget 契约不变，
//      呈现面精简，登记差异）。
//   2. ctxReferencesSearchVisible context key → 控制器 isWidgetOpen() 记账（载体差异：
//      context key → bool，同 linkedEditing 差异 4）。
//   3. splitEditor/双击打开等 onDidAccept 细分支（:150-180）收敛为 reveal 语义。

#include <QLabel>

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/common/editorCommon.h"
#include "editor/contrib/gotoSymbol/browser/referencesModel.h"
#include "editor/contrib/peekView/browser/peekView.h"

namespace nextpilot::plotscope::editor {

class ReferencesController;

// 对位 :220 ReferencesWidget（派生 PeekViewWidget；载体差异 1：正文标签列表承载）。
class ReferencesWidget final : public PeekViewWidget
{
public:
    ReferencesWidget(scintillaeditor::ScintillaEditorWidget *editor,
                     const IPeekViewOptions &options = IPeekViewOptions())
        : PeekViewWidget(editor, options)
    {
    }

    // 对位 :240 show(range, model)。载体差异：ZoneWidget::show(Position) 基类同名
    //（重载不可并存承载）——改名 showReferences。
    void showReferences(const class ReferencesModel &model);

protected:
    void fillBody(QFrame *container) override; // 对位 :253 _fillBody

private:
    QLabel *m_listLabel = nullptr; // 载体差异 1：引用列表承载
    QString m_summary;
};

// 对位 :60 ReferencesController。
class ReferencesController final : public IEditorContribution
{
public:
    static constexpr const char *ID = "editor.contrib.referencesController"; // 对位 :61

    explicit ReferencesController(scintillaeditor::ScintillaEditorWidget *editor);

    void dispose() override;
    static ReferencesController *get(scintillaeditor::ScintillaEditorWidget *editor);

    // 对位 :95 toggleWidget(range, model, 'peek')：互斥 peek 窗展示引用。
    void toggleWidget(const ReferencesModel &model);
    // 对位 :80 closeWidget。
    void closeWidget();
    // 对位 :150 _openReference(ref)：reveal 到引用位置。
    void openReference(const OneReference &ref);
    // 载体差异 2：ctxReferencesSearchVisible 记账读取面。
    bool isWidgetOpen() const { return m_widgetOpen; }

    // IPeekViewService 注入点（载体差异：基准 DI 注入 → workbench 装配时注入；
    // 未注入时控制器自身记账互斥）。
    static void setPeekViewService(IPeekViewService *service) { s_peekViewService = service; }

private:
    scintillaeditor::ScintillaEditorWidget *m_editor = nullptr;
    bool m_widgetOpen = false;
    ReferencesWidget *m_widget = nullptr; // 生命周期挂编辑器父子树（zoneWidget 先例）
    static IPeekViewService *s_peekViewService;
};

} // namespace nextpilot::plotscope::editor
