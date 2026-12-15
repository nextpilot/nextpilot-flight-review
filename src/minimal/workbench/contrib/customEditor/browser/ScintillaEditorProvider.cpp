#include "ScintillaEditorProvider.h"

#include "ScintillaEditorWidget.h"
#include "ScintillaLexerFactory.h"
#include "base/common/uri.h"
#include "editor/common/services/languageService.h"
#include "platform/files/common/files.h"
#include "platform/quickinput/common/quickInput.h" // 面包屑 useQuickPick 走 quickAccess
#include "workbench/common/editor.h"               // DEFAULT_EDITOR_ASSOCIATION（工作副本 typeId 即默认编辑器 id）
#include "workbench/common/editor/editorInput.h"
#include "platform/configuration/common/configuration.h" // IConfigurationService.reloadConfiguration（settings.json 保存后刷新）
#include "workbench/services/workingCopy/common/workingCopyService.h"
#include "base/common/lifecycle.h"

#include "Scintilla.h"

#include <QFile>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QMimeType>
#include <QSaveFile>

namespace nextpilot::plotscope::scintillaeditor {

namespace {
// 对位基准 TextFileEditor 的大文件上限（本仓既有取值 5 MiB，不随退役改变）：
// 超过则正文不装载、编辑器只给提示（载入判定与提示同源，避免两处阈值漂移）。
constexpr qint64 kMaxTextFileBytes = 5LL * 1024 * 1024;
// 工作副本的 typeId 即本编辑器注册的 viewType（与 ScintillaEditorContribution.cpp 的 kViewType 同源）：
// 默认编辑器归位后即 DEFAULT_EDITOR_ASSOCIATION.id（"default"），不再用旧的 editor.scintilla / workbench.editor.text。
constexpr const char *kWorkingCopyTypeId = workbench::DEFAULT_EDITOR_ASSOCIATION.id;
QString refKeyOf(const workbench::IResourceEditorInput &ref) { return ref.resource + QLatin1Char('\n') + ref.mime; }

// 对位基准 TextFileEditor：文本编辑器只接文本 MIME，二进制资源由二进制编辑器承载
// （1.148.0 textFileEditor.ts 的 FILE_IS_BINARY → openAsBinary）。本仓没有二进制编辑器，
// 二进制 MIME 一律拒绝打开，由 ExplorerViewPaneContainer::openFile 报"没有可用的编辑器"。
// 判定沿用退役前 TextEditorProvider::isTextMime 的口径（本仓既有行为，不随 Scintilla 化改变）。
bool isTextMime(const QString &mime)
{
    if (mime.isEmpty())
        return false;
    const QMimeType type = QMimeDatabase().mimeTypeForName(mime);
    if (!type.isValid())
        return false;
    return type.inherits(QStringLiteral("text/plain")) || mime.startsWith(QStringLiteral("text/")) ||
           mime == QStringLiteral("application/json") || mime == QStringLiteral("application/xml") ||
           mime == QStringLiteral("application/x-yaml");
}
} // namespace

// 对位基准 TextFileWorkingCopy：一个文件一份模型（文本 + 脏态 + 保存），
// 多组视图共享它。保存/脏态归 EditorInput（对位 VSCode editorInput.ts:249/63/72），
// provider 只建输入与视图。Qt 以 QByteArray 承载文本（Scintilla 按字节，含内嵌 \0）。
// 对位 VSCode TextFileWorkingCopy：一个文件一份模型，同时是 EditorInput（工作台页签语义）
// 与 IWorkingCopy（备份/崩溃恢复语义）。两个契约共用同一份 m_text/m_dirty，不复制状态。
class ScintillaEditorProvider::ScintillaEditorInput final : public workbench::EditorInput,
                                                            public workbench::IWorkingCopy
{
public:
    // saveAs 产出的输入由 setText 填充、不读盘，fileService 可为空。
    explicit ScintillaEditorInput(const workbench::IResourceEditorInput &ref,
                                  files::IFileService *fileService = nullptr)
        : m_ref(ref), m_fileService(fileService)
    {
    }
    ~ScintillaEditorInput() override
    {
        // 输入丢弃（所有视图关闭）时撤销工作副本登记，杜绝 WorkingCopyService 持有悬垂裸指针。
        // 对位基准 registerWorkingCopy 返回的 IDisposable.dispose() → onDidUnregister。
        if (m_registration)
            m_registration->dispose();
    }

    workbench::IResourceEditorInput resource() const override { return m_ref; }
    bool isDirty() const override { return m_dirty; }
    void setDirtyCallback(std::function<void(bool)> callback) override { m_dirtyCallback = std::move(callback); }
    // 对位基准 EditorInput.onDidChangeDirty: Event<boolean>：组模型/页签角标各订一份，
    // 返回 disposable 供订户撤销。Listener 用 shared_ptr + alive 标志（对位组模型 Listener 口径）：
    // dispose 只置 alive=false，不立即从列表删除，避免 setDirty 遍历中途删除元素。
    std::unique_ptr<base::IDisposable> onDidChangeDirty(std::function<void(bool)> listener) override
    {
        auto token = std::make_shared<DirtyListener>(DirtyListener{std::move(listener), true});
        m_dirtyListeners.push_back(token);
        return base::toDisposable([weak = std::weak_ptr<DirtyListener>(token)]() {
            if (auto strong = weak.lock())
                strong->alive = false;
        });
    }
    // 对位基准 EditorInput.capabilities / isReadonly：加载失败（unavailable）时为只读。
    workbench::EditorInputCapabilities capabilities() const override
    {
        return m_unavailable ? workbench::EditorInputCapabilities::Readonly : workbench::EditorInputCapabilities::None;
    }
    bool save() override
    {
        if (m_ref.resource.isEmpty() || m_unavailable)
            return false;
        QSaveFile file(m_ref.resource);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
            return false;
        if (file.write(m_text) != m_text.size())
            return false;
        if (!file.commit())
            return false;
        setDirty(false);
        notifySaved();
        // 对位基准 workingCopy.onDidSave → service 转发 didSave → tracker.onDidSave 丢弃备份。
        workbench::WorkingCopyService::instance().notifySaved(this);
        return true;
    }
    void addSaveListener(std::function<void()> listener) override { m_saveListeners.append(std::move(listener)); }
    void notifySaved()
    {
        for (const auto &listener : m_saveListeners)
            if (listener)
                listener();
    }
    // 对位基准 AbstractTextResourceEditorInput.doSave(saveAs=true)：落盘到新资源后返回
    // "新资源身份的 input"（基准返回 {resource: target}，由 editorService 替换）。
    // 新输入复用同一份模型文本、共享保存通知链；调用方（EditorService）据此替换旧 input。
    workbench::EditorInputPtr saveAs(const workbench::IResourceEditorInput &ref) override
    {
        if (ref.resource.isEmpty())
            return nullptr;
        QSaveFile file(ref.resource);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
            return nullptr;
        if (file.write(m_text) != m_text.size())
            return nullptr;
        if (!file.commit())
            return nullptr;
        auto result = std::make_shared<ScintillaEditorInput>(ref);
        result->m_text = m_text;
        setDirty(false);
        notifySaved();
        workbench::WorkingCopyService::instance().notifySaved(this);
        return result;
    }

    const QByteArray &text() const { return m_text; }
    bool available() const { return !m_unavailable; }

    // ---- IWorkingCopy 契约（对位基准 workingCopy.ts:115 / TextFileWorkingCopy）----
    // typeId 用真实 viewType，不用已死的 workbench.editor.text。
    workbench::IWorkingCopyIdentifier identifier() const override
    {
        return {QString::fromLatin1(kWorkingCopyTypeId), m_ref.resource};
    }
    QString name() const override { return m_ref.label.isEmpty() ? m_ref.resource : m_ref.label; }
    bool isModified() const override { return m_dirty; }
    QByteArray backupContent() const override { return m_text; }
    // 崩溃恢复回填：写回模型文本并标脏，供 tracker 呈现"未保存"。视图回灌由 provider
    // 在注册时注入的回调完成（模型 → 视图单向写，不回灌模型，对位基准 workingCopy.resolve）。
    bool applyBackupContent(const QByteArray &content) override
    {
        if (content == m_text && m_dirty)
            return false;
        m_text = content;
        setDirty(true);
        if (m_applyBackupToViews)
            m_applyBackupToViews(content);
        return true;
    }
    void setApplyBackupCallback(std::function<void(const QByteArray &)> cb) { m_applyBackupToViews = std::move(cb); }
    void setRegistered(std::unique_ptr<base::IDisposable> reg) { m_registration = std::move(reg); }

    void setText(const QByteArray &text) { m_text = text; }
    void setDirty(bool dirty)
    {
        if (m_dirty == dirty)
            return;
        m_dirty = dirty;
        if (m_dirtyCallback)
            m_dirtyCallback(dirty);
        // 对位基准 onDidChangeDirty 广播：所有订阅者（组模型 notifyEditorDirty → 页签角标）
        // 在同一次翻转里收到。拷贝快照，回调里可能 dispose 某个订阅。
        auto snapshot = m_dirtyListeners;
        for (const auto &listener : snapshot)
            if (listener && listener->alive && listener->fn)
                listener->fn(dirty);
    }
    bool load()
    {
        // 对位 VSCode TextFileWorkingCopy：经 platform IFileService 读盘；bare QFile 兜底。
        const foundation::URI uri = foundation::URI::file(m_ref.resource);
        if (m_fileService)
        {
            files::IStat stat;
            if (!m_fileService->resolve(uri, stat) || stat.type != files::FileType::File ||
                stat.size > kMaxTextFileBytes)
            {
                m_unavailable = true;
                return false;
            }
            QByteArray bytes;
            if (!m_fileService->readFile(uri, bytes))
            {
                m_unavailable = true;
                return false;
            }
            m_text = std::move(bytes);
            m_dirty = false;
            return true;
        }
        const QFileInfo info(m_ref.resource);
        if (!info.isFile() || info.size() > kMaxTextFileBytes)
        {
            m_unavailable = true;
            return false;
        }
        QFile file(m_ref.resource);
        if (!file.open(QIODevice::ReadOnly))
        {
            m_unavailable = true;
            return false;
        }
        m_text = file.readAll();
        m_dirty = false;
        return true;
    }

private:
    workbench::IResourceEditorInput m_ref;
    files::IFileService *m_fileService = nullptr;
    QByteArray m_text;
    bool m_dirty = false;
    bool m_unavailable = false;
    // 对位基准 EditorInput.onDidChangeDirty 的多个 listener；与单回调 m_dirtyCallback 并存。
    struct DirtyListener
    {
        std::function<void(bool)> fn;
        bool alive = true;
    };
    std::function<void(bool)> m_dirtyCallback;
    std::vector<std::shared_ptr<DirtyListener>> m_dirtyListeners;
    QList<std::function<void()>> m_saveListeners;
    std::function<void(const QByteArray &)> m_applyBackupToViews;
    std::unique_ptr<base::IDisposable> m_registration;
};

ScintillaEditorProvider::ScintillaEditorProvider(workbench::IThemeService *theme,
                                                 workbench::IStatusbarService *statusbar,
                                                 workbench::IDebugService *debug, files::IFileService *fileService,
                                                 workbench::ILanguageService *languages,
                                                 workbench::IConfigurationService *configuration,
                                                 std::function<void(const QPoint &screenPos)> contextMenuHandler,
                                                 quickinput::IQuickInputService *quickInput)
    : m_theme(theme), m_statusbar(statusbar), m_debug(debug), m_fileService(fileService), m_languages(languages),
      m_configuration(configuration), m_contextMenuHandler(std::move(contextMenuHandler)), m_quickInput(quickInput)
{
    // 跨视图同步防抖（对位基准 TextFileWorkingCopy）：连续输入只对齐一次，避免逐键 O(N) 拷贝。
    m_syncTimer.setSingleShot(true);
    m_syncTimer.setInterval(150);
    QObject::connect(&m_syncTimer, &QTimer::timeout, [this]() { flushSync(); });
}

bool ScintillaEditorProvider::canOpen(const workbench::IResourceEditorInput &ref) const
{
    // 对位基准 TextFileEditor：文本编辑器只接文本 MIME；二进制资源拒绝（本仓无二进制编辑器）。
    // 资源是否已存在不影响 canOpen（新建/尚未落盘也要能打开），语言只决定 lexer。
    return isTextMime(ref.mime);
}

ScintillaEditorProvider::ScintillaEditorInput *
ScintillaEditorProvider::inputFor(const workbench::IResourceEditorInput &ref)
{
    return static_cast<ScintillaEditorInput *>(m_inputs.value(refKeyOf(ref)).get());
}

std::shared_ptr<workbench::EditorInput> ScintillaEditorProvider::createInput(const workbench::IResourceEditorInput &ref)
{
    const QString key = refKeyOf(ref);
    const auto existing = m_inputs.constFind(key);
    if (existing != m_inputs.constEnd() && existing.value())
        return existing.value();
    auto input = std::make_shared<ScintillaEditorInput>(ref, m_fileService);
    input->load();
    // 捕获裸指针而非 shared_ptr：后者会让 input → dirtyCallback → shared_ptr(input) 成环，
    // 导致 input 永不析构、工作副本登记无法撤销。回调只在 input 存活期间被触发，裸指针安全。
    ScintillaEditorInput *rawInput = input.get();
    input->setDirtyCallback([this, rawInput](bool) {
        emitDirty();
        // 对位基准 workingCopy.onDidChangeDirty/onDidChangeContent → service 转发 → tracker 落备份。
        // 变脏/变干净都发 didChangeDirty（订阅者读 isDirty() 判方向），对位基准 Event 语义。
        workbench::WorkingCopyService::instance().notifyChanged(rawInput);
    });
    // 崩溃恢复回填的视图回灌：模型 → 各视图单向写（replaceContentPreservingUndo 置 internalUpdate
    // 不回灌模型），再 markDirty 呈现未保存态。对位基准 workingCopy.resolve 写回共享 text model。
    // input 存于 provider 的 m_inputs，生命周期不长于 provider；且回调只在 input 的
    // applyBackupContent 里触发，provider 析构后 input 一并析构、回调不再可达。裸捕获安全。
    input->setApplyBackupCallback([this, key](const QByteArray &content) { applyBackupToViews(key, content); });
    // 对位基准 registerWorkingCopy：生产链路登记，使备份/恢复服务有真实工作副本可驱动。
    input->setRegistered(workbench::WorkingCopyService::instance().registerWorkingCopy(input.get()));
    m_inputs.insert(key, input);
    return input;
}

QWidget *ScintillaEditorProvider::createView(const std::shared_ptr<workbench::EditorInput> &in,
                                             const workbench::IResourceEditorInput &ref, QWidget *parent)
{
    const QString key = refKeyOf(ref);
    if (!in || in->resource().resource != ref.resource || in->resource().mime != ref.mime)
        return nullptr;
    ScintillaEditorInput *input = dynamic_cast<ScintillaEditorInput *>(in.get());
    if (input == nullptr)
        return nullptr;

    auto *editor = new ScintillaEditorWidget(m_theme, ref, parent, m_statusbar, m_languages, m_configuration);
    // 对位 VSCode editor.onContextMenu：把工作台注入的右键 handler 下发到每个视图，
    // 正文右键按 MenuId.EditorContext 弹菜单（与旧 TextEditorProvider 下发 handler 同构）。
    editor->setContextMenuHandler(m_contextMenuHandler);
    // 对位 VSCode breadcrumbs.useQuickPick=true：装配层注入 IQuickInputService，editor 用它弹 quickAccess。
    if (m_quickInput)
    {
        quickinput::IQuickInputService *quickInput = m_quickInput;
        editor->setBreadcrumbQuickPickHandler([quickInput](const QStringList &labels, std::function<void(int)> onPick) {
            std::vector<quickinput::QuickPickInput> picks;
            for (int i = 0; i < labels.size(); ++i)
            {
                quickinput::IQuickPickItem item;
                item.id = QString::number(i);
                item.label = labels[i];
                picks.push_back(std::move(item));
            }
            quickinput::IQuickInputService::PickOptions options;
            options.placeHolder = QStringLiteral("选择符号");
            const auto chosen = quickInput->pick(picks, options);
            const int index = chosen.empty() ? -1 : chosen.front().id.toInt();
            onPick(index);
        });
    }
    // 对位 VSCode BreakpointEditorContribution 注入 IDebugService：断点 decoration 由 DebugModel 驱动。
    editor->setDebugService(m_debug);
    // 对位 VSCode TextFileEditor：外部变更监听经 IFileService.watch/onDidFilesChange（老自管 watcher 退役）。
    editor->setFileService(m_fileService);
    if (input->available())
        editor->applyModelText(input->text());
    else
    {
        // 对位基准 TextFileEditor 的不可用表现（本仓既有阈值 5 MiB）：正文不装载时只读，
        // 并在文档里写明原因——用户看到"为什么没内容"，不是一份空白可编辑文档。
        const QFileInfo info(ref.resource);
        const QString notice = info.isFile() && info.size() > kMaxTextFileBytes
                                   ? QStringLiteral("文件过大，未打开（上限 5 MiB）：%1").arg(ref.resource)
                                   : QStringLiteral("无法读取文件：%1").arg(ref.resource);
        const QByteArray bytes = notice.toUtf8();
        editor->send(SCI_SETTEXT, 0, reinterpret_cast<sptr_t>(bytes.constData()));
        editor->send(SCI_SETREADONLY, 1);
        editor->send(SCI_EMPTYUNDOBUFFER);
    }
    wireDirtyCallback(editor);
    // save listener 存在 EditorInput 内，生命周期长于 widget（页签关闭即销毁 widget）。
    // 裸捕获会在关闭页签后 saveAll/save 时回调悬垂指针 → QPointer 守卫使其自动失效。
    // （dirtyCallback 存在 widget 自身内、随 widget 一起销毁，无此问题，无需守卫。）
    QPointer<ScintillaEditorWidget> guarded(editor);
    // W53-E：保存 settings.json 后 reload 配置 → 触发 onDidChangeConfiguration(reloaded) →
    // 设置页 refresh 生效值。判断 basename（本仓配置为单一 settings.json，键带分层前缀）。
    const bool isSettingsFile = QFileInfo(ref.resource).fileName() == QStringLiteral("settings.json");
    workbench::IConfigurationService *cfg = m_configuration; // 值捕获，避免 provider 析构后 this 悬垂
    input->addSaveListener([guarded, isSettingsFile, cfg]() {
        if (guarded)
            guarded->markSaved();
        if (isSettingsFile && cfg)
            cfg->reloadConfiguration();
    });
    m_widgets[key].append(editor);
    return editor;
}

QWidget *ScintillaEditorProvider::createEditor(const workbench::IResourceEditorInput &ref, QWidget *parent)
{
    auto input = createInput(ref);
    return createView(input, ref, parent);
}

void ScintillaEditorProvider::wireDirtyCallback(ScintillaEditorWidget *editor)
{
    editor->setDirtyCallback([this, editor](bool dirty) {
        if (m_syncing)
            return;
        ScintillaEditorInput *input = inputFor(editor->resource());
        if (input == nullptr)
            return;
        input->setText(editor->content());
        // 脏态广播只在 input.setDirty 翻转时经 input 的 dirtyCallback 发出（createInput 挂接），
        // input 是单一事实源。这里不再 emitDirty：否则 save 时 input.save→setDirty(false)
        // 与 widget markSaved→markDirty(false) 两条链会各广播一次，单次保存变成两次。
        input->setDirty(dirty);
    });
    // 对位 TextFileWorkingCopy 的内容变更驱动：每次文档修改都把文本写回输入并重启
    // 视图同步防抖。脏态回调只在翻转时来一次，连续输入不能靠它更新模型。
    editor->setContentChangedCallback([this, editor]() {
        if (m_syncing)
            return;
        ScintillaEditorInput *input = inputFor(editor->resource());
        if (input == nullptr)
            return;
        input->setText(editor->content());
        syncViews(editor);
    });
}

void ScintillaEditorProvider::syncViews(ScintillaEditorWidget *source)
{
    if (m_syncing || source == nullptr)
        return;
    if (inputFor(source->resource()) == nullptr)
        return;
    // 换资源编辑时先把上一份待同步的视图对齐，单槽位不漏前一个资源（对位基准 TextFileWorkingCopy）。
    if (!m_pendingKey.isEmpty() && m_pendingKey != refKeyOf(source->resource()))
        flushSync();
    m_pendingKey = refKeyOf(source->resource());
    m_pendingSource = source;
    m_syncTimer.start();
}

void ScintillaEditorProvider::flushSync()
{
    const QString key = m_pendingKey;
    ScintillaEditorWidget *source = m_pendingSource.data();
    m_syncTimer.stop();
    m_pendingKey.clear();
    m_pendingSource.clear();
    ScintillaEditorInput *input =
        m_inputs.value(key) ? static_cast<ScintillaEditorInput *>(m_inputs.value(key).get()) : nullptr;
    if (input == nullptr)
        return;

    m_syncing = true;
    struct SyncGuard
    {
        explicit SyncGuard(bool &flag) : flag(flag) {}
        ~SyncGuard() { flag = false; }
        bool &flag;
    } guard(m_syncing);

    for (const QPointer<ScintillaEditorWidget> &widget : m_widgets.value(key))
    {
        if (widget.isNull() || widget.data() == source)
            continue;
        // 选区两处保留；undo 栈由 REPLACETARGET 局部替换保住（对位基准局部替换）。
        const auto sel = widget->byteSelection();
        widget->replaceContentPreservingUndo(input->text());
        widget->setByteSelection(sel);
    }
}

void ScintillaEditorProvider::emitDirty()
{
    if (m_dirtyCallback)
        m_dirtyCallback(isDirty());
}

bool ScintillaEditorProvider::save(const workbench::IResourceEditorInput &ref)
{
    // 兼容保留：工作台主路径已改走 EditorService.save(input) → EditorInput.save；
    // 这里转给输入（单一保存语义），视图清脏由 input 的 save listener 统一通知。
    ScintillaEditorInput *input = inputFor(ref);
    return input != nullptr && input->save();
}

bool ScintillaEditorProvider::saveAs(const workbench::IResourceEditorInput &ref)
{
    // 兼容口（CustomTextEditorProvider::saveAs 为 bool，见 editorInput.h）：
    // 转调输入的新契约（返回新资源身份的输入），成功则按新资源重键本 provider 的模型/视图表。
    // 工作台主路径走 EditorService.saveAs → EditorInput.saveAs，不经此口。
    for (auto it = m_inputs.begin(); it != m_inputs.end(); ++it)
    {
        auto *input = static_cast<ScintillaEditorInput *>(it.value().get());
        if (!input)
            continue;
        // 用 saveAs 返回的新资源身份 input 替换模型表旧条目：旧 input 的 resource() 仍是
        // 旧路径，按新键重插旧对象会让键与身份错位、脏态回写错文件。新 input 共享同一份文本。
        auto savedAs = input->saveAs(ref);
        if (!savedAs)
            continue;
        const QString oldKey = it.key();
        auto widgets = m_widgets.take(oldKey);
        m_inputs.remove(oldKey);
        if (refKeyOf(ref) != oldKey)
        {
            m_inputs.insert(refKeyOf(ref), savedAs);
            m_widgets.insert(refKeyOf(ref), widgets);
        }
        else
        {
            m_inputs.insert(oldKey, savedAs);
            m_widgets.insert(oldKey, widgets);
        }
        return true;
    }
    return false;
}

bool ScintillaEditorProvider::isDirty() const
{
    for (const auto &input : m_inputs)
        if (input && input->isDirty())
            return true;
    return false;
}

void ScintillaEditorProvider::setDirtyCallback(std::function<void(bool)> callback)
{
    m_dirtyCallback = std::move(callback);
}

workbench::IWorkingCopy *ScintillaEditorProvider::workingCopyFor(const workbench::IResourceEditorInput &ref)
{
    // 对位基准 IWorkingCopyEditorHandler.isOpen：按资源返回已打开的工作副本；未打开返回 nullptr，
    // 由 restoreBackups 走 openEditor 重建后再读回。
    return inputFor(ref);
}

void ScintillaEditorProvider::applyBackupToViews(const QString &key, const QByteArray &content)
{
    // 模型 → 视图单向写：replaceContentPreservingUndo 置 internalUpdate，避免回灌模型形成环；
    // 按资源键写全部已开视图（同资源多组共用一份恢复内容，对位基准共享 text model）。
    m_syncing = true;
    struct SyncGuard
    {
        explicit SyncGuard(bool &flag) : flag(flag) {}
        ~SyncGuard() { flag = false; }
        bool &flag;
    } guard(m_syncing);
    for (const QPointer<ScintillaEditorWidget> &widget : m_widgets.value(key))
    {
        if (widget.isNull())
            continue;
        widget->replaceContentPreservingUndo(content);
        widget->markUnsaved();
    }
}

} // namespace nextpilot::plotscope::scintillaeditor
