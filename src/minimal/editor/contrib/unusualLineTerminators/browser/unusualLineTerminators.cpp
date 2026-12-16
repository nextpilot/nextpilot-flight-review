#include <QTimer>

#include "editor/contrib/unusualLineTerminators/browser/unusualLineTerminators.h"

#include "editor/browser/editorExtensions.h"
#include "editor/browser/widget/scintilla/ScintillaEditUtil.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

namespace {
using scintillaeditor::ScintillaEditorWidget;

// 基准异常行终止符：Line Separator (U+2028) / Paragraph Separator (U+2029)。
constexpr char32_t kLineSeparator = 0x2028;
constexpr char32_t kParagraphSeparator = 0x2029;

// 载体差异 3：全文扫描承载 mightContainUnusualLineTerminators 标记（UTF-8 解码判定）。
bool containsUnusualLineTerminators(const QByteArray &text)
{
    const QString s = QString::fromUtf8(text);
    for (const QChar ch : s)
    {
        const char32_t c = ch.unicode();
        if (c == kLineSeparator || c == kParagraphSeparator)
            return true;
    }
    return false;
}

// 对位 ITextModel.removeUnusualLineTerminators（载体差异 4）：undo 组内从后向前逐个
// 删除（从后向前避免字节位漂移），选区保持由 SETSEL 回放承载。
void removeUnusualLineTerminators(ScintillaEditorWidget *editor)
{
    const int length = static_cast<int>(editor->send(SCI_GETLENGTH));
    const QByteArray raw = scintillaEdit::rangeText(editor, 0, length);
    const QString text = QString::fromUtf8(raw);
    // UTF-8 字节位 = 对应字符前的字节偏移：用 QString→QByteArray 逐段前缀长度换算。
    QByteArray prefix;
    QList<int> offsets;
    prefix.reserve(raw.size());
    for (int i = 0; i < text.size(); ++i)
    {
        const char32_t c = text.at(i).unicode();
        if (c == kLineSeparator || c == kParagraphSeparator)
            offsets.append(static_cast<int>(prefix.size()));
        prefix.append(text.at(i).unicode() > 0x7F ? QString(text.at(i)).toUtf8()
                                                  : QByteArray(1, static_cast<char>(text.at(i).unicode())));
    }
    if (offsets.isEmpty())
        return;
    const int anchor = static_cast<int>(editor->send(SCI_GETANCHOR));
    const int caret = static_cast<int>(editor->send(SCI_GETCURRENTPOS));
    editor->send(SCI_BEGINUNDOACTION);
    for (int i = offsets.size() - 1; i >= 0; --i)
    {
        const int pos = offsets.at(i);
        editor->send(SCI_SETTARGETRANGE, pos, pos + 3); // U+2028/29 UTF-8 编码恒 3 字节
        editor->send(SCI_REPLACETARGET, 0, reinterpret_cast<sptr_t>(""));
    }
    editor->send(SCI_ENDUNDOACTION);
    editor->send(SCI_SETSEL, anchor, caret); // 基准 selections 保持语义
}

} // namespace

UnusualLineTerminatorsDetector::UnusualLineTerminatorsDetector(ScintillaEditorWidget *editor, QObject *parent)
    : QObject(parent), m_editor(editor)
{
    // 对位 :50-52 onDidChangeModelContent → 检查（载体差异 6：isUndoing 判据不承载）。
    // 承载注记：modified 通知回调内不可直接改写文档（Scintilla 通知内再入修改会错乱
    // 内部位置状态——实测踩坑），经 0ms 单发 QTimer 延迟到事件循环，与 bracketMatching
    // 的防抖承载同构。
    m_checkTimer.setSingleShot(true);
    m_checkTimer.setInterval(0);
    connect(&m_checkTimer, &QTimer::timeout, this, &UnusualLineTerminatorsDetector::checkForUnusualLineTerminators);
    connect(editor, &ScintillaEditBase::modified, this, [this]() { m_checkTimer.start(); });
}

UnusualLineTerminatorsDetector *UnusualLineTerminatorsDetector::get(ScintillaEditorWidget *editor)
{
    return static_cast<UnusualLineTerminatorsDetector *>(editor->getContribution(ID));
}

void UnusualLineTerminatorsDetector::dispose() { m_editor = nullptr; }

void UnusualLineTerminatorsDetector::checkForUnusualLineTerminators()
{
    // 对位 :73-75 off 档早退。
    if (s_config == Mode::Off)
        return;
    if (!m_editor)
        return; // 对位 :78 hasModel 早退
    const int length = static_cast<int>(m_editor->send(SCI_GETLENGTH));
    const QByteArray raw = scintillaEdit::rangeText(m_editor, 0, length);
    // 对位 :64 mightContainUnusualLineTerminators 判据（载体差异 3）。
    if (!containsUnusualLineTerminators(raw))
        return;
    // 对位 :70 auto 档直接移除；载体差异 2：prompt 档对话框退化与 auto 同承载。
    removeUnusualLineTerminators(m_editor);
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
            [](ScintillaEditorWidget *editor) -> IEditorContribution * {
                return new UnusualLineTerminatorsDetector(editor, editor);
            },
            EditorContributionInstantiation::Eager);
    }
};

const UnusualLineTerminatorsRegistrar
    s_unusualLineTerminatorsRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor
