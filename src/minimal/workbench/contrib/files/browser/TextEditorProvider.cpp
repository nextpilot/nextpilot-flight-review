#include "TextEditorProvider.h"
#include "TextFileEditor.h"

#include <QMimeDatabase>
#include <QMimeType>

#include <QFileInfo>

namespace nextpilot::plotscope::workbench::files {

bool TextEditorProvider::canOpen(const ResourceRef &ref) const
{
    if (ref.uri.isEmpty())
        return false;
    const QFileInfo info(ref.uri);
    if (!info.exists() || !info.isFile())
        return false;
    if (isTextMime(ref.mime))
        return true;
    // 选型热路径只按扩展名判定，不做内容嗅探；无扩展名的文本由打开方给出的 mime 命中。
    const QMimeType byFile = QMimeDatabase().mimeTypeForFile(info, QMimeDatabase::MatchExtension);
    return byFile.isValid() && byFile.inherits(QStringLiteral("text/plain"));
}

TextEditorProvider::TextEditorProvider(IThemeService *theme) : m_theme(theme) {}

TextEditorProvider::~TextEditorProvider()
{
    for (const auto &widget : m_widgets)
        if (!widget.isNull())
            widget->setDirtyCallback({});
}

QWidget *TextEditorProvider::createEditor(const ResourceRef &ref, QWidget *parent)
{
    const auto existing = m_widgets.constFind(ref.uri);
    if (existing != m_widgets.constEnd() && !existing.value().isNull())
        return existing.value();

    auto *editor = new TextFileEditor(ref, parent, m_theme);
    wireDirtyCallback(editor);
    m_widgets.insert(ref.uri, editor);
    editor->load();
    return editor;
}

bool TextEditorProvider::save(const ResourceRef &ref)
{
    const auto it = m_widgets.constFind(ref.uri);
    if (it == m_widgets.constEnd() || it.value().isNull())
        return false;
    return it.value()->save();
}

bool TextEditorProvider::isDirty() const
{
    for (const auto &widget : m_widgets)
        if (!widget.isNull() && widget->isDirty())
            return true;
    return false;
}

void TextEditorProvider::setDirtyCallback(std::function<void(bool)> callback)
{
    m_dirtyCallback = std::move(callback);
    for (const auto &widget : m_widgets)
        if (!widget.isNull())
            wireDirtyCallback(widget);
}

void TextEditorProvider::wireDirtyCallback(TextFileEditor *editor)
{
    // 页签回调必须是全部文本页的聚合脏态；单个页面保存后还有别的页面脏时不能报 clean。
    editor->setDirtyCallback([this](bool) {
        if (m_dirtyCallback)
            m_dirtyCallback(isDirty());
    });
}

bool TextEditorProvider::isTextMime(const QString &mime)
{
    if (mime.isEmpty())
        return false;
    const QMimeType type = QMimeDatabase().mimeTypeForName(mime);
    return type.isValid() && (type.inherits(QStringLiteral("text/plain")) || mime.startsWith(QStringLiteral("text/")) ||
                              mime == QStringLiteral("application/json") || mime == QStringLiteral("application/xml") ||
                              mime == QStringLiteral("application/x-yaml"));
}

} // namespace nextpilot::plotscope::workbench::files
