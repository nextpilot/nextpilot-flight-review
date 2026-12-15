#include "editorService.h"

#include "workbench/browser/editor.h" // W53-G：EditorPane 注册面（与 customEditor 分开）
#include "parts/editor/editorPart.h"
#include "workbench/browser/layout.h"
#include "workbench/services/history/browser/historyService.h"
#include "workbench/services/themes/browser/workbenchThemeService.h"
#include "platform/notification/common/notification.h"
#include "platform/storage/common/storage.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QMainWindow>

namespace nextpilot::plotscope::workbench {

using namespace nextpilot::plotscope::workbench;

namespace {
// 对位基准 HistoryService 监听 IEditorService.onDidOpenEditor 入栈：每次 openEditor
// 成功返回可见视图时通知导航历史（含"已有视图置前"与"新建视图"两条路径）。
void trackOpened(const QString &viewType, const IResourceEditorInput &ref, QWidget *view)
{
    if (view)
        HistoryService::instance().notifyOpened(viewType, ref);
}
} // namespace

EditorService::EditorService(IEditorResolverService &resolver, Layout *layout, EditorPart *editor, QMainWindow *window,
                             notification::INotificationService *notifier, storage::IStorageService *storage)
    : m_resolver(resolver), m_layout(layout), m_editor(editor), m_window(window), m_notifier(notifier),
      m_storage(storage)
{
}

QList<IWebviewEditor> EditorService::customEditors() const { return m_resolver.allCustomEditors(); }

QString EditorService::editorViewTypeFor(const IResourceEditorInput &ref) const
{
    return m_resolver.resolveEditor(ref);
}

CustomTextEditorProvider *EditorService::providerFor(const QString &viewType) const
{
    return m_resolver.providerFor(viewType);
}

QWidget *EditorService::openEditor(const QString &viewType, const IResourceEditorInput &ref)
{
    if (viewType.isEmpty())
        return nullptr;
    // parent = 中央区宿主；不留浮窗再 reparent。
    QWidget *parent = m_layout ? m_layout->dockHost(m_window, m_editor) : m_window;
    // W53-G：EditorPane 与 customEditor 是两张独立的表（对位基准 IEditorPaneRegistry）。
    // 先查 EditorPane 注册面；命中的 pane 由 descriptor 工厂建视图，不经过 customEditor provider。
    auto paneDescriptor = EditorPaneRegistry::instance().getEditorPaneByType(viewType);
    CustomTextEditorProvider *provider = paneDescriptor ? nullptr : m_resolver.providerFor(viewType);
    if (!paneDescriptor && (provider == nullptr || !provider->canOpen(ref)))
        return nullptr;

    // 对位基准 resolveEditor:223-227：打开时若该资源存在冲突的默认编辑器，弹提示（只一次）。
    handleConflictingDefault(ref, viewType);

    // 键带 viewType：输入归 provider，同一资源换 provider 不复用上一家的模型。
    const QString refKey = viewType + QLatin1Char('\n') + ref.resource + QLatin1Char('\n') + ref.mime;
    const int activeGroup = m_editor ? m_editor->activeGroupIndex() : 0;

    pruneViews(refKey);
    // 激活组已有该资源的视图：直接置前，不重复建。
    QList<QPointer<QWidget>> &views = m_viewsByRef[refKey];
    for (QPointer<QWidget> &view : views)
    {
        if (view.isNull())
            continue;
        if (m_editor && m_editor->groupIndexOfContent(view) == activeGroup)
        {
            m_editor->activateGroupOf(view);
            if (m_layout)
                m_layout->focusPanel(view);
            trackOpened(viewType, ref, view);
            return view;
        }
    }

    // 资源已在别的组开着：按 provider 能力分派——
    //   实现 createInput（可共享模型）：按 editorInput.h 登记的契约，第二组再开走
    //     createView，两份共享同一 input（编辑互见、保存一次落盘）——对位 VSCode
    //     open to side；
    //   未实现（视图自带独立模型）：跨组造副本只会得到两个互不相通的视图，
    //     退回复用——聚焦已有页签，不重复建。
    std::shared_ptr<EditorInput> input = m_inputByRef.value(refKey);
    if (!input && provider)
        input = provider->createInput(ref);

    QWidget *elsewhere = nullptr;
    for (const QPointer<QWidget> &view : views)
        if (!view.isNull())
            elsewhere = view;
    if (elsewhere && !input)
    {
        if (m_editor)
            m_editor->activateGroupOf(elsewhere);
        if (m_layout)
            m_layout->focusPanel(elsewhere);
        trackOpened(viewType, ref, elsewhere);
        return elsewhere;
    }

    // 新建视图（首次打开，或可共享 provider 的跨组第二份）：input 复用/登记。
    // EditorPane 路径由 descriptor 工厂建视图；customEditor 路径仍走 provider。
    QWidget *widget = nullptr;
    if (paneDescriptor)
        widget = paneDescriptor->instantiate(parent, ref, input);
    else
        widget = input ? provider->createView(input, ref, parent) : provider->createEditor(ref, parent);
    if (!widget)
        return nullptr;
    if (input)
        m_inputByRef.insert(refKey, input);
    if (m_layout)
    {
        // VSCode 页签图标：setResource 时按 resource 套文件图标主题（Seti），
        // 传资源路径经 layout 的 filetype: 通道取彩色图标（fileIconFor 内部按文件名映射一次）。
        const QString iconSource = ref.resource.isEmpty() ? ref.label : ref.resource;
        m_layout->setCentralContent(widget, titleFor(ref, viewType), QStringLiteral("filetype:") + iconSource, -1,
                                    input);
    }
    views.append(widget);
    trackOpened(viewType, ref, widget);
    return widget;
}

QWidget *EditorService::openEditor(const EditorInputPtr &input)
{
    if (!input)
        return nullptr;
    // 对位基准 editorService.openEditor(editor: EditorInput, ...)：先经 EditorPaneRegistry 按输入
    // 反查 pane descriptor（基准 getEditorPane(editor) 按构造器类反查，本仓按 input.typeId）。
    auto descriptor = EditorPaneRegistry::instance().getEditorPane(input);
    if (!descriptor)
        return nullptr;
    const QString viewType = descriptor->typeId();
    const IResourceEditorInput ref = input->resource();
    const QString refKey = viewType + QLatin1Char('\n') + ref.resource + QLatin1Char('\n') + ref.mime;
    // 预置共享输入：让本视图与后续跨组再开共享同一 typed input（对位基准 editor group 持有输入）。
    if (!m_inputByRef.contains(refKey))
        m_inputByRef.insert(refKey, input);
    QWidget *widget = openEditor(viewType, ref);
    if (!widget)
        m_inputByRef.remove(refKey);
    return widget;
}

void EditorService::handleConflictingDefault(const IResourceEditorInput &ref, const QString &viewType)
{
    // 对位基准 doHandleConflictingDefaults（editorResolverService.ts:960-996）：
    // 无冲突、无通知/存储服务、或用户已就当前编辑器做过选择 → 静默。
    if (m_notifier == nullptr || m_storage == nullptr || viewType.isEmpty() || !m_resolver.hasConflictingDefault(ref))
        return;

    using namespace nextpilot::plotscope;
    const QString storageKey = QStringLiteral("editorOverrideService.conflictingDefaults"); // 基准 :87
    const int dot = ref.resource.lastIndexOf(QLatin1Char('.'));
    const int slash = qMax(ref.resource.lastIndexOf(QLatin1Char('/')), ref.resource.lastIndexOf(QLatin1Char('\\')));
    const QString globKey = QStringLiteral("*") + (dot > slash ? ref.resource.mid(dot) : QString()); // 基准 :967
    QJsonObject stored = m_storage->getObject(storageKey, storage::StorageScope::Profile);
    const auto keyIt = stored.constFind(globKey);
    if (keyIt != stored.constEnd() && keyIt->isArray())
    {
        const QJsonArray chosen = keyIt->toArray();
        for (const QJsonValue &v : chosen)
            if (v.toString() == viewType)
                return; // 已选过，不再问（基准 :976-978）
    }

    // 把当前全部候选写入存储表示"已就位选择过"；基准 writeCurrentEditorsToStorage（:969-973）。
    // 值捕获 stored/globKey/storageKey/ref：prompt 与 onDidClose 是延迟回调，函数返回后
    // 局部引用已析构，按引用捕获会悬挂（这是本仓同步承载基准异步 prompt 的关键差异）。
    // 用局部 QJsonObject 拷贝再改，保持 lambda 的 operator() 为 const，才能装进 std::function。
    const auto writeCurrent = [this, stored, globKey, storageKey, ref]() {
        QJsonArray ids;
        for (const auto &e : m_resolver.getEditors(ref))
            ids.append(e.viewType);
        QJsonObject next = stored;
        next.insert(globKey, ids);
        m_storage->store(storageKey, QJsonValue(next), storage::StorageScope::Profile);
    };

    notification::INotificationChoice configure;
    configure.label = QStringLiteral("Configure Default");
    configure.run = writeCurrent; // 承载差异：本仓无 _workbench.editor.configureDefaultEditor 命令，见对齐文档
    notification::INotificationChoice keep;
    keep.label = QStringLiteral("Keep %1").arg(viewType);
    keep.run = writeCurrent; // 基准 :987-989

    auto handle = m_notifier->prompt(notification::Severity::Warning,
                                     QStringLiteral("There are multiple default editors available for the resource."),
                                     {configure, keep});
    // 基准 :991-995：关闭通知（点 X）也视为保留当前默认，写存储后不再问。
    if (handle)
        handle->onDidClose(writeCurrent);
}

QList<OpenedEditor> EditorService::openedEditors() const
{
    // 对位基准 IEditorService.getEditors：从视图簿记读出当前仍开着的编辑器。
    // 键格式与 refForView 一致（viewType\nresource\nmime）；只收至少有一个
    // 活跃视图的条目，关掉的（QPointer 悬空）不算。用于 saveState 写 workspace 存储。
    QList<OpenedEditor> out;
    for (auto it = m_viewsByRef.constBegin(); it != m_viewsByRef.constEnd(); ++it)
    {
        bool alive = false;
        for (const QPointer<QWidget> &held : it.value())
            if (!held.isNull())
            {
                alive = true;
                break;
            }
        if (!alive)
            continue;
        const QStringList parts = it.key().split(QLatin1Char('\n'));
        if (parts.size() < 3)
            continue;
        out.append(OpenedEditor{parts.at(0), IResourceEditorInput{parts.at(1), parts.at(2), QString()}});
    }
    return out;
}

IWorkingCopy *EditorService::workingCopyFor(const IResourceEditorInput &ref) const
{
    // 对位基准 IEditorService.getEditors + handler.isOpen：崩溃恢复时判断某备份是否已有编辑器打开。
    const QString viewType = m_resolver.resolveEditor(ref);
    if (viewType.isEmpty())
        return nullptr;
    CustomTextEditorProvider *provider = m_resolver.providerFor(viewType);
    return provider ? provider->workingCopyFor(ref) : nullptr;
}

bool EditorService::refForView(QWidget *view, QString *viewType, IResourceEditorInput *ref) const
{
    // 对位基准 IEditorService.getEditors 读回：从视图簿记反查 (viewType, ref)。
    if (!view)
        return false;
    for (auto it = m_viewsByRef.constBegin(); it != m_viewsByRef.constEnd(); ++it)
    {
        for (const QPointer<QWidget> &held : it.value())
        {
            if (held.data() != view)
                continue;
            const QStringList parts = it.key().split(QLatin1Char('\n'));
            if (parts.size() < 3)
                return false;
            if (viewType)
                *viewType = parts.at(0);
            if (ref)
                *ref = IResourceEditorInput{parts.at(1), parts.at(2), QString()};
            return true;
        }
    }
    return false;
}

bool EditorService::save(const EditorInputPtr &input)
{
    // 对位 VSCode IEditorService.save：服务层只校验并转发到输入的 save（语义归 EditorInput）。
    return input && input->save();
}

EditorInputPtr EditorService::saveAs(const EditorInputPtr &input, const IResourceEditorInput &ref)
{
    // 对位基准 editorService.ts:1077-1097 save({saveAs:true})：
    // 1) input.saveAs() 落盘并返回"新资源身份"的输入；
    // 2) 若与旧输入不再 matches（资源身份变了），替换所有持有它的组里的旧输入；
    // 3) 失败/取消（nullptr）则不替换。
    // W53-G：viewState 保留由 IEditorPane.get/setViewState + EditorPaneRegistry 承载
    // （workbench/browser/editor.h），对位基准 EditorPane 工作区 viewState，本处不再缺位。
    if (!input)
        return nullptr;
    EditorInputPtr result = input->saveAs(ref);
    if (!result)
        return nullptr;
    if (result->resource() == input->resource())
        return result; // 身份未变：无需替换（对位基准 editor.matches(result)）

    // 对位基准 editorService.save 的 replaceEditors：另存为得到新资源后，以新资源
    // 重新走 openEditor（createInput + createView 完整接线，模型/脏回调/视图表均由
    // provider 正规建立），再关闭旧页签。result 仅作"新资源身份"与成功标志，
    // 不直接拿它建视图——否则新 input 不在 provider 的模型表里，脏态无法回写。
    // 视图状态经 IEditorPane.setViewState 由各 pane 在关闭前落 EditorPaneRegistry。
    for (auto it = m_viewsByRef.constBegin(); it != m_viewsByRef.constEnd(); ++it)
    {
        if (m_inputByRef.value(it.key()) != input)
            continue;
        const QString oldKey = it.key();
        const QString viewType = editorViewTypeFor(result->resource());
        if (viewType.isEmpty())
            continue;
        for (const QPointer<QWidget> &oldView : it.value())
        {
            if (oldView.isNull())
                continue;
            const int group = m_editor ? m_editor->groupIndexOfContent(oldView.data()) : -1;
            // 先激活旧视图所在的组，让新视图落到同一组（对位基准保留 group）。
            if (group >= 0 && m_editor)
                m_editor->setActiveGroup(group);
            // 按新资源开视图（从新路径读盘、完整接线），再关旧页签，避免中途无可见内容。
            QWidget *fresh = openEditor(viewType, result->resource());
            if (!fresh)
                continue;
            if (m_editor)
                m_editor->closeContent(oldView.data());
        }
        // 旧键的视图已关：清掉簿记；新键由 openEditor 正规登记（pruneViews 也会收敛）。
        m_viewsByRef.remove(oldKey);
        m_inputByRef.remove(oldKey);
        return result;
    }
    return result;
}

void EditorService::pruneViews(const QString &refKey)
{
    const auto it = m_viewsByRef.find(refKey);
    if (it == m_viewsByRef.end())
        return;
    QList<QPointer<QWidget>> &views = it.value();
    for (int i = views.size() - 1; i >= 0; --i)
        if (views.at(i).isNull() || !viewIsOpen(views.at(i).data()))
            views.removeAt(i);
    if (!views.isEmpty())
        return;
    m_viewsByRef.erase(it);
    m_inputByRef.remove(refKey);
}

bool EditorService::viewIsOpen(QWidget *view) const
{
    return m_editor != nullptr && m_editor->groupIndexOfContent(view) >= 0;
}

QString EditorService::titleFor(const IResourceEditorInput &ref, const QString &viewType) const
{
    // 页签标题：ref.label（资源名）优先，空则回退声明里的 displayName。
    if (!ref.label.isEmpty())
        return ref.label;
    for (const IWebviewEditor &editor : m_resolver.allCustomEditors())
        if (editor.viewType == viewType)
            return editor.displayName;
    return QString();
}

} // namespace nextpilot::plotscope::workbench
