#include "folding.h"

#include "editor/browser/editorBrowser.h"
#include "editor/browser/editorExtensions.h"

namespace nextpilot::plotscope::editor {

FoldingController *FoldingController::get(editor::ICodeEditor *editor)
{
    // 对位 static get(editor)（folding.ts:72）：editor.getContribution<ID> 的类型化包装。
    return static_cast<FoldingController *>(editor->getContribution(ID));
}

FoldingController::FoldingController(editor::ICodeEditor *editor, QObject *parent) : QObject(parent), m_editor(editor)
{
}

void FoldingController::dispose()
{
    // 对位 IEditorContribution.dispose（editorCommon.ts:587）。折叠状态归 Scintilla 内核，
    // 无订阅/装饰需撤销；置空宿主引用即真实清理。
    m_editor = nullptr;
}

void FoldingController::onModelChanged()
{
    // 对位 _onModelChanged（folding.ts:160）：重建折叠区间模型。
    // 承载层把 Scintilla fold-level 序列翻译成 FoldingRegion 区间树；contrib 只认契约。
    if (editor::FoldingModel *model = m_editor->getFoldingModel())
        model->rebuild();
}

void FoldingController::onEditorMouseUp(int line0)
{
    // 对位 onEditorMouseUp（folding.ts:382）：点击折叠栏切换该行所在区间折叠态。
    if (!m_editor)
        return;
    editor::FoldingModel *model = m_editor->getFoldingModel();
    if (!model)
        return;
    const auto region = model->getRegionAtLine(line0 + 1); // line0→1 基
    if (region)
        model->toggleCollapseState({*region});
}

QList<int> FoldingController::saveViewState() const
{
    // 对位 saveViewState（folding.ts:124，CollapseMemento）：所有已收起区间的起始行（1 基升序）。
    QList<int> collapsed;
    if (!m_editor)
        return collapsed;
    editor::FoldingModel *model = m_editor->getFoldingModel();
    if (!model)
        return collapsed;
    for (const editor::FoldingRegion &region : model->getAllRegions())
        if (region.isCollapsed)
            collapsed.append(region.startLineNumber);
    return collapsed;
}

void FoldingController::restoreViewState(const QList<int> &contractedLines)
{
    // 对位 restoreViewState（folding.ts:140）：把给定行所在区间恢复为收起（幂等）。
    if (!m_editor)
        return;
    editor::FoldingModel *model = m_editor->getFoldingModel();
    if (!model)
        return;
    QList<editor::FoldingRegion> toCollapse;
    for (int line1 : contractedLines)
    {
        if (line1 < 1)
            continue;
        const auto region = model->getRegionAtLine(line1);
        if (region && !region->isCollapsed)
            toCollapse.append(*region);
    }
    model->toggleCollapseState(toCollapse);
}

void FoldingController::triggerFoldingModelChanged()
{
    // 对位 triggerFoldingModelChanged（folding.ts:238）：外部触发重算。
    onModelChanged();
}

void FoldingController::reveal(int line1)
{
    // 对位 reveal（folding.ts:445）：展开该行所有祖先区间（getAllRegionsAtLine 自内向外），
    // 再滚动到该行。
    if (line1 < 1 || !m_editor)
        return;
    editor::FoldingModel *model = m_editor->getFoldingModel();
    if (model)
    {
        QList<editor::FoldingRegion> toExpand;
        for (const editor::FoldingRegion &region : model->getAllRegionsAtLine(line1))
            if (region.isCollapsed)
                toExpand.append(region);
        model->toggleCollapseState(toExpand);
    }
    m_editor->revealLine(line1);
}

// 对位注册（folding.ts:1241）：registerEditorContribution(FoldingController.ID,
// FoldingController, EditorContributionInstantiation.Eager) —— eager because it uses
// saveViewState/restoreViewState。C++ 静态初始化器承载（语言差异见 editorExtensions.h）。
namespace {
// 载体差异（见 editorExtensions.h）：TS 侧为模块顶层注册（import 副作用），C++ 侧以
// 静态初始化器承载；工厂 lambda 中的 new 不在静态初始化期执行，分配失败由实例化时正常传播。
const bool kFoldingRegistered = [] { // NOLINT(bugprone-throwing-static-initialization)
    registerEditorContribution(
        FoldingController::ID,
        [](editor::ICodeEditor *editor) { return new FoldingController(editor, editor->getDomNode()); },
        EditorContributionInstantiation::Eager);
    return true;
}();
} // namespace

} // namespace nextpilot::plotscope::editor
