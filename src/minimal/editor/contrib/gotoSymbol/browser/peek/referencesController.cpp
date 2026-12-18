#include "editor/contrib/gotoSymbol/browser/peek/referencesController.h"

#include "editor/browser/editorBrowser.h"

#include <QFrame>
#include <QVBoxLayout>

namespace nextpilot::plotscope::editor {

IPeekViewService *ReferencesController::s_peekViewService = nullptr;

namespace {
using editor::ICodeEditor;

// 载体差异 1：引用列表文本（"uri:line:col" 逐行；基准 RefTree 树视图的精简承载）。
QString buildListText(const ReferencesModel &model)
{
    QStringList lines;
    for (const OneReference &ref : model.references())
        lines.append(
            QStringLiteral("%1:%2:%3")
                .arg(ref.uri, QString::number(ref.range.startLineNumber), QString::number(ref.range.startColumn)));
    return lines.join(QLatin1Char('\n'));
}

} // namespace

void ReferencesWidget::showReferences(const ReferencesModel &model)
{
    // 对位 referencesController.ts :95-130 toggleWidget 的 widget.show 语义：
    // 标题 = 摘要 + 列表填充 + 揭示。
    setTitle(model.summary(), QString());
    m_summary = model.summary();
    if (m_listLabel)
        m_listLabel->setText(buildListText(model));
    // 对位基准 show(position)：锚点 = 编辑器当前光标（editor.getPosition()，取代
    // GETCURRENTPOS + LINEFROMPOSITION + GETCOLUMN 三处裸 SCI）。
    const core::Position anchor = editor_->getPosition();
    ZoneWidget::show(std::variant<core::Range, core::Position>(anchor), 5);
}

void ReferencesWidget::fillBody(QFrame *container)
{
    // 载体差异 1：基准 RefTree 树视图 → 引用行标签列表（"file:line" 逐行）。
    auto *layout = new QVBoxLayout(container);
    layout->setContentsMargins(4, 4, 4, 4);
    m_listLabel = new QLabel(container);
    m_listLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    if (!m_summary.isEmpty())
        m_listLabel->setText(m_summary);
    layout->addWidget(m_listLabel);
}

ReferencesController::ReferencesController(editor::ICodeEditor *editor) : m_editor(editor) {}

void ReferencesController::dispose()
{
    // 对位 :84 dispose。
    closeWidget();
    m_editor = nullptr;
}

ReferencesController *ReferencesController::get(editor::ICodeEditor *editor)
{
    return static_cast<ReferencesController *>(editor->getContribution(QString::fromUtf8(ID)));
}

void ReferencesController::toggleWidget(const ReferencesModel &model)
{
    // 对位 :95-130 toggleWidget：已开先关（互斥）→ 建窗 → IPeekViewService 互斥登记 → show。
    closeWidget();
    if (!m_editor || !m_editor->hasModel())
        return;
    m_widget = new ReferencesWidget(m_editor, defaultPeekViewOptions());
    // IPeekViewService 互斥承载：服务经注入点获取（workbench 装配 setPeekViewService；
    // 未注入时控制器自身记账互斥——单编辑器面等价）。
    if (IPeekViewService *service = s_peekViewService)
        service->addExclusiveWidget(m_editor, m_widget);
    m_widget->showReferences(model);
    m_widgetOpen = true;
}

void ReferencesController::closeWidget()
{
    // 对位 :80-93 closeWidget：dispose + 记账复位。
    if (m_widget)
    {
        m_widget->dispose();
        m_widget->deleteLater();
        m_widget = nullptr;
    }
    m_widgetOpen = false;
}

void ReferencesController::openReference(const OneReference &ref)
{
    // 对位 :150-160 _openReference：reveal 到引用位置（revealRangeInCenter 语义）。
    if (!m_editor)
        return;
    // 对位基准 _openReference 定位：setPosition(position)（契约，取代 SETCURRENTPOS +
    // positionFromLineColumn 裸 SCI）。载体差异：基准 setPosition 只置位、揭示另由
    // revealRangeInCenter 承担；本仓 widget 的 setPosition 内部已含 revealPosition 语义，
    // 故此处不重复揭示。
    m_editor->setPosition(core::Position(ref.range.startLineNumber, ref.range.startColumn));
}

} // namespace nextpilot::plotscope::editor
