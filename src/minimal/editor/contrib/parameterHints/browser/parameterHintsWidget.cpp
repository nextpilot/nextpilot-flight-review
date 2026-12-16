#include "editor/contrib/parameterHints/browser/parameterHintsWidget.h"

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/common/languages/languageProviders.h"

#include "Scintilla.h"

#include <QLabel>

namespace nextpilot::plotscope::editor {

using scintillaeditor::ScintillaEditorWidget;

ParameterHintsWidget::ParameterHintsWidget(ScintillaEditorWidget *editor, QObject *parent)
    : QObject(parent)
    , m_editor(editor)
{
    // 对位 :36 IContentWidget → editor 子控件覆层（载体差异 1）。
    m_label = new QLabel(editor);
    m_label->setWindowFlags(Qt::Widget);
    m_label->setTextFormat(Qt::RichText);
    m_label->hide();
}

ParameterHintsWidget::~ParameterHintsWidget() = default;

void ParameterHintsWidget::render(const SignatureHelp &hints, int line1, int column1)
{
    // 对位 :184-230 render：无签名 → 隐藏（基准 :150 无 hints 收起面）。
    if (m_editor.isNull() || hints.signatures.isEmpty())
    {
        hide();
        return;
    }
    const int index = qBound(0, hints.activeSignature, hints.signatures.size() - 1);
    const SignatureInformation &sig = hints.signatures[index];
    // 对位 :192-215 signature 渲染：label 内 activeParameter 参数加深（载体差异 2：
    // 单行承载 + 计数前缀）。
    QString text = QStringLiteral("<b>%1</b>").arg(sig.label.toHtmlEscaped());
    if (hints.signatures.size() > 1)
        text = QStringLiteral("<i>(%1/%2)</i> ").arg(index + 1).arg(hints.signatures.size()) + text;
    if (!sig.documentation.isEmpty())
        text += QStringLiteral("<br/>%1").arg(sig.documentation.toHtmlEscaped());
    m_label->setText(text);
    // 定位在光标（对位 IContentWidget position 面：光标正下方）。
    const int pos = static_cast<int>(m_editor->positionFromLineColumn(line1, column1));
    const long x = m_editor->send(SCI_POINTXFROMPOSITION, 0, pos);
    const long y = m_editor->send(SCI_POINTYFROMPOSITION, 0, pos);
    m_label->adjustSize();
    m_label->setGeometry(static_cast<int>(x), static_cast<int>(y) + 16, m_label->width(),
                         m_label->height());
    m_label->show();
    m_label->raise();
}

void ParameterHintsWidget::hide()
{
    if (m_label)
        m_label->hide();
}

bool ParameterHintsWidget::isVisible() const
{
    return m_label && m_label->isVisible();
}

} // namespace nextpilot::plotscope::editor
