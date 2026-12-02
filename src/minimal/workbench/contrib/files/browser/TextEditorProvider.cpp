#include "TextEditorProvider.h"
#include "TextFileEditor.h"

#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QMimeType>
#include <QSaveFile>
#include <QSignalBlocker>
#include <QTextCursor>

namespace nextpilot::plotscope::workbench::files {

namespace {
// 文本页只接有界文件；超出上限不读入内存，避免打开大文件时卡住 UI 线程。
constexpr qint64 kMaxTextFileBytes = 5LL * 1024 * 1024;

QString refKeyOf(const ResourceRef &ref) { return ref.uri + QLatin1Char('\n') + ref.mime; }
} // namespace

// 对位 vscode 的 text file input：一个文件一份模型（文本 + 脏态 + 保存），
// 多组视图共享它；每个视图仍持有自己的页面文档，内容由 provider 对齐。
class TextEditorProvider::TextFileInput final : public nextpilot::plotscope::workbench::IEditorInput
{
public:
    explicit TextFileInput(const ResourceRef &ref) : m_ref(ref) {}

    ResourceRef resource() const override { return m_ref; }
    bool isDirty() const override { return m_dirty; }
    void setDirtyCallback(std::function<void(bool)> callback) override { m_dirtyCallback = std::move(callback); }

    const QString &text() const { return m_text; }
    const QString &unavailable() const { return m_unavailable; }
    bool isAvailable() const { return m_unavailable.isEmpty(); }

    void setText(const QString &text) { m_text = text; }
    void setDirty(bool dirty)
    {
        if (m_dirty == dirty)
            return;
        m_dirty = dirty;
        if (m_dirtyCallback)
            m_dirtyCallback(dirty);
    }

    bool load()
    {
        const QFileInfo info(m_ref.uri);
        if (!info.isFile())
            return fail(QStringLiteral("文件不存在：%1").arg(m_ref.uri));
        if (info.size() > kMaxTextFileBytes)
            return fail(QStringLiteral("文件过大，未打开（上限 5 MiB）：%1").arg(m_ref.uri));
        QFile file(m_ref.uri);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
            return fail(QStringLiteral("无法读取文件：%1").arg(m_ref.uri));
        m_text = QString::fromUtf8(file.readAll());
        m_dirty = false;
        return true;
    }

    bool save()
    {
        if (m_ref.uri.isEmpty() || !isAvailable())
            return false;
        QSaveFile file(m_ref.uri);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
            return false;
        file.write(m_text.toUtf8());
        if (!file.commit())
            return false;
        setDirty(false);
        return true;
    }

private:
    bool fail(const QString &message)
    {
        m_unavailable = message;
        m_dirty = false;
        return false;
    }

    ResourceRef m_ref;
    QString m_text;
    QString m_unavailable;
    bool m_dirty = false;
    std::function<void(bool)> m_dirtyCallback;
};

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

TextEditorProvider::TextEditorProvider(IThemeService *theme) : m_theme(theme)
{
    m_syncTimer.setSingleShot(true);
    m_syncTimer.setInterval(150);
    QObject::connect(&m_syncTimer, &QTimer::timeout, [this]() { flushSync(); });
}

TextEditorProvider::~TextEditorProvider()
{
    m_syncTimer.stop();
    for (const auto &widgets : m_widgets)
        for (const auto &widget : widgets)
            if (!widget.isNull())
            {
                widget->setDirtyCallback({});
                widget->setSavedCallback({});
            }
    // 输入可能与 EditorService 共同持有；provider 先销毁时解绑回调，避免回调打到已释放的 this。
    for (const auto &input : m_inputs)
        if (input)
            input->setDirtyCallback({});
}

TextEditorProvider::TextFileInput *TextEditorProvider::inputFor(const ResourceRef &ref)
{
    return static_cast<TextFileInput *>(m_inputs.value(refKeyOf(ref)).get());
}

std::shared_ptr<nextpilot::plotscope::workbench::IEditorInput> TextEditorProvider::createInput(const ResourceRef &ref)
{
    const QString key = refKeyOf(ref);
    pruneWidgets(key, true);
    const auto existing = m_inputs.constFind(key);
    if (existing != m_inputs.constEnd() && existing.value())
        return existing.value();

    auto input = std::make_shared<TextFileInput>(ref);
    // load 失败时输入进入 unavailable 状态，createView 据此展示只读提示页，故此处只记日志。
    if (!input->load())
        qWarning() << "TextFileInput load failed:" << input->unavailable();
    input->setDirtyCallback([this](bool) { emitDirty(); });
    m_inputs.insert(key, input);
    return input;
}

QWidget *TextEditorProvider::createView(const std::shared_ptr<nextpilot::plotscope::workbench::IEditorInput> &in,
                                        const ResourceRef &ref, QWidget *parent)
{
    const QString key = refKeyOf(ref);
    pruneWidgets(key, false);
    // 输入必须属于本 provider；不是本 provider 的输入说明调用方串了线，拒绝建视图。
    if (!in || in->resource().uri != ref.uri || in->resource().mime != ref.mime)
        return nullptr;
    // 输入类型必须是本 provider 的输入类：服务层键已按 viewType 隔离，这里再兜一层类型校验。
    TextFileInput *input = dynamic_cast<TextFileInput *>(in.get());
    if (input == nullptr)
        return nullptr;

    auto *editor = new TextFileEditor(ref, parent, m_theme);
    if (input->isAvailable())
        editor->applyModelText(input->text());
    else
        editor->applyUnavailable(input->unavailable());
    wireDirtyCallback(editor);
    // 视图 Ctrl+S 落盘后：共享模型与同资源的其它视图一起清脏（保存的唯一通知口）。
    editor->setSavedCallback([this, editor]() {
        TextFileInput *input = inputFor(editor->resourceRef());
        if (input == nullptr)
            return;
        input->setText(editor->toPlainText());
        input->setDirty(false);
        // 刚编辑就保存时防抖可能还没到点，先补一次对齐，其它视图才会拿到落盘内容。
        if (m_pendingKey == refKeyOf(editor->resourceRef()))
            flushSync();
        for (const auto &widget : m_widgets.value(refKeyOf(editor->resourceRef())))
            if (!widget.isNull() && widget != editor)
                widget->markSaved();
        // 脏态广播由 input->setDirty 一处发出，这里不再重复 emit。
    });
    editor->setModelDirty(input->isDirty());
    m_widgets[key].append(editor);
    return editor;
}

QWidget *TextEditorProvider::createEditor(const ResourceRef &ref, QWidget *parent)
{
    auto input = createInput(ref);
    return createView(input, ref, parent);
}

void TextEditorProvider::pruneWidgets(const QString &key, bool releaseInput)
{
    auto it = m_widgets.find(key);
    if (it == m_widgets.end())
        return;
    QList<QPointer<TextFileEditor>> &widgets = it.value();
    for (int i = widgets.size() - 1; i >= 0; --i)
        if (widgets.at(i).isNull())
            widgets.removeAt(i);
    if (!widgets.isEmpty())
        return;
    m_widgets.erase(it);
    // 视图全关：共享输入一并释放，避免下次打开沿用旧内容与旧脏态。
    if (releaseInput)
        m_inputs.remove(key);
}

bool TextEditorProvider::save(const ResourceRef &ref)
{
    TextFileInput *input = inputFor(ref);
    if (input == nullptr)
        return false;
    if (!input->save())
        return false;
    for (const auto &widget : m_widgets.value(refKeyOf(ref)))
        if (!widget.isNull())
            widget->markSaved();
    // 脏态广播由 input->save() 内的 setDirty 一处发出，这里不再重复 emit。
    return true;
}

bool TextEditorProvider::isDirty() const
{
    for (const auto &input : m_inputs)
        if (input && input->isDirty())
            return true;
    return false;
}

void TextEditorProvider::setDirtyCallback(std::function<void(bool)> callback)
{
    m_dirtyCallback = std::move(callback);
    for (const auto &input : m_inputs)
        if (input)
            input->setDirtyCallback([this](bool) { emitDirty(); });
    for (const auto &widgets : m_widgets)
        for (const auto &widget : widgets)
            if (!widget.isNull())
                wireDirtyCallback(widget);
}

void TextEditorProvider::emitDirty()
{
    if (m_dirtyCallback)
        m_dirtyCallback(isDirty());
}

void TextEditorProvider::wireDirtyCallback(TextFileEditor *editor)
{
    // 页签回调取全部共享模型的聚合脏态；单个视图保存后别的资源仍脏时不能报 clean。
    editor->setDirtyCallback([this, editor](bool dirty) {
        if (m_syncing)
            return;
        TextFileInput *input = inputFor(editor->resourceRef());
        if (input == nullptr)
            return;
        input->setText(editor->toPlainText());
        input->setDirty(dirty);
        syncViews(editor);
        emitDirty();
    });
}

void TextEditorProvider::syncViews(TextFileEditor *source)
{
    if (m_syncing || source == nullptr)
        return;
    if (inputFor(source->resourceRef()) == nullptr)
        return;
    // 模型已即时更新；视图间对齐按 150ms 防抖，连续输入只同步一次。
    // 换资源编辑时先把上一份待同步的视图对齐，单槽位不会把前一个资源漏掉。
    if (!m_pendingKey.isEmpty() && m_pendingKey != refKeyOf(source->resourceRef()))
        flushSync();
    m_pendingKey = refKeyOf(source->resourceRef());
    m_pendingSource = source;
    m_syncTimer.start();
}

void TextEditorProvider::flushSync()
{
    const QString key = m_pendingKey;
    m_syncTimer.stop();
    TextFileInput *input = m_inputs.value(key) ? static_cast<TextFileInput *>(m_inputs.value(key).get()) : nullptr;
    if (input == nullptr)
    {
        m_pendingKey.clear();
        m_pendingSource.clear();
        return;
    }

    struct SyncGuard
    {
        explicit SyncGuard(bool &flag) : flag(flag) { flag = true; }
        ~SyncGuard() { flag = false; }
        bool &flag;
    } guard(m_syncing);

    TextFileEditor *source = m_pendingSource.data();
    for (const auto &widget : m_widgets.value(key))
    {
        if (widget.isNull() || widget == source)
            continue;
        // 选区（anchor/position 两处）在替换前后保持，undo 栈由局部替换保住。
        const QTextCursor before = widget->textCursor();
        const int anchor = before.anchor();
        const int position = before.position();
        {
            QSignalBlocker blocker(widget.data());
            widget->applyModelText(input->text());
        }
        const qsizetype limit = qMax<qsizetype>(0, widget->document()->characterCount() - 1);
        QTextCursor restored(widget->document());
        restored.setPosition(qMin(anchor, limit));
        restored.setPosition(qMin(position, limit), QTextCursor::KeepAnchor);
        widget->setTextCursor(restored);
        widget->setModelDirty(input->isDirty());
    }
    m_pendingKey.clear();
    m_pendingSource.clear();
}

bool TextEditorProvider::isTextMime(const QString &mime)
{
    if (mime.isEmpty())
        return false;
    const QMimeType type = QMimeDatabase().mimeTypeForName(mime);
    if (!type.isValid())
        return false;
    // JSON/XML/YAML 在多数系统 mime 库里不继承 text/plain，按纯文本打开需显式放行。
    return type.inherits(QStringLiteral("text/plain")) || mime.startsWith(QStringLiteral("text/")) ||
           mime == QStringLiteral("application/json") || mime == QStringLiteral("application/xml") ||
           mime == QStringLiteral("application/x-yaml");
}

} // namespace nextpilot::plotscope::workbench::files
