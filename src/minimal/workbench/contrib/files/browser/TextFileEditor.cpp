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
    if (m_dirtyCallback)
        m_dirtyCallback(false);
    if (m_savedCallback)
        m_savedCallback();
    return true;
}

void TextFileEditor::setDirtyCallback(std::function<void(bool)> callback) { m_dirtyCallback = std::move(callback); }

void TextFileEditor::setSavedCallback(std::function<void()> callback) { m_savedCallback = std::move(callback); }

void TextFileEditor::applyModelText(const QString &text)
{
    m_loading = true;
    setPlainText(text);
    m_loading = false;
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
    if (m_loading || m_dirty)
        return;
    m_dirty = true;
    document()->setModified(true);
    if (m_dirtyCallback)
        m_dirtyCallback(true);
}
} // namespace nextpilot::plotscope::workbench::files
