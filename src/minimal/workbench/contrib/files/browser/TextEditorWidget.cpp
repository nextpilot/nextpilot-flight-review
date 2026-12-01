#include "TextEditorWidget.h"

#include <QFile>
#include <QFileInfo>
#include <QFontDatabase>
#include <QSaveFile>
#include <QShortcut>
#include <QSignalBlocker>

namespace nextpilot::plotscope::workbench::files {

namespace {
// 文本页只接有界文件；超出上限不读入内存，避免打开大文件时卡住 UI 线程。
constexpr qint64 kMaxTextFileBytes = 5LL * 1024 * 1024;
} // namespace

TextEditorWidget::TextEditorWidget(const ResourceRef &ref, QWidget *parent) : QPlainTextEdit(parent), m_path(ref.uri)
{
    setObjectName(QStringLiteral("workbench.editor.text"));
    setFrameShape(QFrame::NoFrame);
    setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    connect(this, &QPlainTextEdit::textChanged, this, [this]() { markDirtyFromEdit(); });

    auto *saveShortcut = new QShortcut(QKeySequence::Save, this);
    // 只在编辑器获得焦点时响应 Ctrl+S；默认 WindowShortcut 在无激活窗口的场景不触发。
    saveShortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(saveShortcut, &QShortcut::activated, this, [this]() { save(); });
}

bool TextEditorWidget::load()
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

void TextEditorWidget::showUnavailable(const QString &message)
{
    m_loading = true;
    setPlainText(message);
    m_loading = false;
    setReadOnly(true);
    document()->setModified(false);
    m_dirty = false;
}

bool TextEditorWidget::save()
{
    if (m_path.isEmpty() || isReadOnly())
        return false;
    QSaveFile file(m_path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;
    file.write(toPlainText().toUtf8());
    if (!file.commit())
        return false;
    document()->setModified(false);
    m_dirty = false;
    if (m_dirtyCallback)
        m_dirtyCallback(false);
    return true;
}

void TextEditorWidget::setDirtyCallback(std::function<void(bool)> callback) { m_dirtyCallback = std::move(callback); }

void TextEditorWidget::markDirtyFromEdit()
{
    if (m_loading || m_dirty)
        return;
    m_dirty = true;
    document()->setModified(true);
    if (m_dirtyCallback)
        m_dirtyCallback(true);
}

} // namespace nextpilot::plotscope::workbench::files
