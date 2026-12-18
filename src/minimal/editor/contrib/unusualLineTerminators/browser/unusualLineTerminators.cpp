#include <QTimer>

#include <any>

#include "editor/contrib/unusualLineTerminators/browser/unusualLineTerminators.h"

#include "editor/browser/editorExtensions.h"
#include "editor/common/config/editorOptions.h"

namespace nextpilot::plotscope::editor {

namespace {
using editor::ICodeEditor;
} // namespace

UnusualLineTerminatorsDetector::UnusualLineTerminatorsDetector(editor::ICodeEditor *editor, QObject *parent)
    : QObject(parent), m_editor(editor)
{
    // 对位 :50-52 onDidChangeModelContent → 检查（载体差异 6：isUndoing 判据不承载）。
    // 承载注记：modified 通知回调内不可直接改写文档（Scintilla 通知内再入修改会错乱
    // 内部位置状态——实测踩坑），经 0ms 单发 QTimer 延迟到事件循环，与 bracketMatching
    // 的防抖承载同构。
    m_checkTimer.setSingleShot(true);
    m_checkTimer.setInterval(0);
    connect(&m_checkTimer, &QTimer::timeout, this, &UnusualLineTerminatorsDetector::checkForUnusualLineTerminators);
    m_disposables.add(editor->onDidChangeModelContent([this](const auto &) { m_checkTimer.start(); }));
}

UnusualLineTerminatorsDetector *UnusualLineTerminatorsDetector::get(editor::ICodeEditor *editor)
{
    return static_cast<UnusualLineTerminatorsDetector *>(editor->getContribution(ID));
}

void UnusualLineTerminatorsDetector::dispose()
{
    m_disposables.dispose();
    m_editor = nullptr;
}

void UnusualLineTerminatorsDetector::checkForUnusualLineTerminators()
{
    // 对位 :73-75 off 档早退。
    if (s_config == Mode::Off)
        return;
    if (!m_editor || !m_editor->hasModel())
        return; // 对位 :78 hasModel 早退

    // 对位 :64/:71/:87：判据与删除全部走 ITextModel 契约（SCI 收敛进模型层）。
    auto *model = m_editor->getModel();
    if (!model->mightContainUnusualLineTerminators())
        return;
    // 对位 :82-86 只读编辑器早退：基准 getOption(EditorOption.readOnly)。
    const std::any readOnlyOption = m_editor->getOption(config::EditorOption::readOnly);
    if (readOnlyOption.has_value() && std::any_cast<bool>(readOnlyOption))
        return;
    // 对位 :70 auto 档直接移除；载体差异 2：prompt 档对话框退化与 auto 同承载。
    // 对位 :87 model.removeUnusualLineTerminators(this._editor.getSelections())
    model->removeUnusualLineTerminators(m_editor->getSelections());
}

namespace {

class UnusualLineTerminatorsRegistrar
{
public:
    UnusualLineTerminatorsRegistrar()
    {
        // 对位 :141 registerEditorContribution（默认实例化 → Eager 对位）。
        registerEditorContribution(
            QString::fromUtf8(UnusualLineTerminatorsDetector::ID),
            [](editor::ICodeEditor *editor) -> IEditorContribution * {
                return new UnusualLineTerminatorsDetector(editor, editor->getDomNode());
            },
            EditorContributionInstantiation::Eager);
    }
};

const UnusualLineTerminatorsRegistrar
    s_unusualLineTerminatorsRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor
