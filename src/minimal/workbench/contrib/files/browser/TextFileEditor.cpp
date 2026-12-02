#include "TextFileEditor.h"

#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QShortcut>
#include <QTextDocument>

namespace nextpilot::plotscope::workbench::files {

namespace {
// 文本页只接有界文件；超出上限不读入内存，避免打开大文件时卡住 UI 线程。
constexpr qint64 kMaxTextFileBytes = 5LL * 1024 * 1024;
} // namespace

TextFileEditor::TextFileEditor(const ResourceRef &ref, QWidget *parent, IThemeService *theme)
    : AbstractTextEditor(parent, theme), m_ref(ref), m_path(ref.uri)
{
    connect(this, &QPlainTextEdit::textChanged, this, [this]() { markDirtyFromEdit(); });

    auto *saveShortcut = new QShortcut(QKeySequence::Save, this);
    // 只在编辑器获得焦点时响应 Ctrl+S；默认 WindowShortcut 在无激活窗口的场景不触发。
    saveShortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(saveShortcut, &QShortcut::activated, this, [this]() { save(); });

    setLanguageFromPath(ref.uri);
}

bool TextFileEditor::load()
{
    const QFileInfo info(m_path);
    if (!info.isFile())
    {
        showUnavailable(QStringLiteral("文件不存在：%1").arg(m_path));
        return false;
    }
    if (info.size() > kMaxTextFileBytes)
    {
        showUnavailable(QStringLiteral("文件过大，未打开（上限 5 MiB）：%1").arg(m_path));
        return false;
    }

    QFile file(m_path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        showUnavailable(QStringLiteral("无法读取文件：%1").arg(m_path));
        return false;
    }
    m_loading = true;
    setPlainText(QString::fromUtf8(file.readAll()));
    m_loading = false;
    document()->setModified(false);
    m_dirty = false;
    return true;
}

void TextFileEditor::showUnavailable(const QString &message)
{
    m_loading = true;
    setPlainText(message);
    m_loading = false;
    setReadOnly(true);
    document()->setModified(false);
    m_dirty = false;
}

bool TextFileEditor::save()
{
    if (m_path.isEmpty() || isReadOnly())
        return false;
    QSaveFile file(m_path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;
    file.write(toPlainText().toUtf8());
    if (!file.commit())
        return false;
    markSaved();
    // 保存只走一条通知链：脏态广播与其它视图清脏统一由 provider 在 savedCallback 里做。
    if (m_savedCallback)
        m_savedCallback();
    return true;
}

void TextFileEditor::setDirtyCallback(std::function<void(bool)> callback) { m_dirtyCallback = std::move(callback); }

void TextFileEditor::setSavedCallback(std::function<void()> callback) { m_savedCallback = std::move(callback); }

void TextFileEditor::applyModelText(const QString &text)
{
    const QString current = toPlainText();
    if (current != text)
    {
        // 只替换不同的中段：整篇 setPlainText 会清空撤销栈，局部替换给 Qt 留一条 undo 记录。
        int prefix = 0;
        const int maxPrefix = qMin(current.size(), text.size());
        while (prefix < maxPrefix && current.at(prefix) == text.at(prefix))
            ++prefix;
        int suffix = 0;
        const int maxSuffix = maxPrefix - prefix;
        while (suffix < maxSuffix && current.at(current.size() - 1 - suffix) == text.at(text.size() - 1 - suffix))
            ++suffix;

        m_loading = true; // 同步期间不把这次替换当成用户编辑
        QTextCursor cursor(document());
        cursor.setPosition(prefix);
        cursor.setPosition(current.size() - suffix, QTextCursor::KeepAnchor);
        cursor.insertText(text.mid(prefix, text.size() - prefix - suffix));
        m_loading = false;
    }
    document()->setModified(m_dirty);
}

void TextFileEditor::markSaved()
{
    m_dirty = false;
    document()->setModified(false);
}

void TextFileEditor::applyUnavailable(const QString &message) { showUnavailable(message); }

void TextFileEditor::setModelDirty(bool dirty)
{
    m_dirty = dirty;
    document()->setModified(dirty);
}

void TextFileEditor::markDirtyFromEdit()
{
    if (m_loading)
        return;
    m_dirty = true;
    document()->setModified(true);
    // 每次内容变化都上报：模型要跟着改，脏态只是附带；只在首次变脏时上报会漏掉后续编辑与撤销。
    if (m_dirtyCallback)
        m_dirtyCallback(true);
}
} // namespace nextpilot::plotscope::workbench::files
