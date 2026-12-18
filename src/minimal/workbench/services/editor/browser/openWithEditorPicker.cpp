#include "workbench/services/editor/browser/openWithEditorPicker.h"

#include "workbench/common/editor.h" // DEFAULT_EDITOR_ASSOCIATION（默认编辑器 id）
#include "workbench/common/editor/editorInput.h"
#include "workbench/services/editor/common/editorResolverService.h"
#include "platform/extensions/common/extensions.h" // IWebviewEditor / RegisteredEditorPriority

#include <QEventLoop>
#include <QFileInfo>

namespace nextpilot::plotscope::workbench {

const QString OpenWithEditorPicker::kConfigureDefaultId = QStringLiteral("promptOpenWith.configureDefault");

namespace {

// 对位基准 basename(resource) / extname(resource) 的占位文案。本仓 ref.resource 是文件路径。
QString resourceName(const IResourceEditorInput &ref) { return QFileInfo(ref.resource).fileName(); }

// 对位基准 defaultRule.associationPattern（`*.ext`）：本仓 resolver 无该读回 API，取等价口径
// ——按文件名后缀构造 glob（与既有 reopenWithEditor 的关联键一致）；无后缀用完整文件名。
QString associationPattern(const IResourceEditorInput &ref)
{
    const QString fileName = QFileInfo(ref.resource).fileName();
    const int dot = fileName.lastIndexOf(QLatin1Char('.'));
    return dot > 0 ? QLatin1Char('*') + fileName.mid(dot) : fileName;
}

} // namespace

OpenWithEditorPicker::OpenWithEditorPicker(quickinput::IQuickInputService *quickInput, IEditorResolverService *resolver)
    : m_quickInput(quickInput), m_resolver(resolver)
{
}

std::vector<quickinput::QuickPickInput> OpenWithEditorPicker::buildPicks(IEditorResolverService *resolver,
                                                                         const IResourceEditorInput &ref,
                                                                         const QString &currentViewType,
                                                                         bool showDefaultPicker)
{
    std::vector<quickinput::QuickPickInput> picks;
    if (!resolver)
        return picks;

    // 对位基准 getEditorPicks（:176-192）：registeredEditors = getEditorMatches(resource).matches
    // 的 editor 列表，按 DEFAULT_EDITOR_ASSOCIATION 置顶 + priority rank 排序。本仓 getEditors
    // 已按 builtin→default→option 排序（editorResolverService.cpp:294-311），等价基准排序结果。
    const QList<IWebviewEditor> editors = resolver->getEditors(ref);
    const QString defaultViewType = resolver->editorAssociationFor(ref); // 空 = 内置默认
    for (const auto &editor : editors)
    {
        quickinput::IQuickPickItem item;
        item.id = editor.viewType;
        item.label = editor.displayName;
        // 对位基准 description：Active / Default / Active and Default（:194-207），
        // isDefault 基于 editor.id == defaultRule.editor.id（:203）。默认编辑器归位后 id 即
        // DEFAULT_EDITOR_ASSOCIATION.id，无用户关联时它就是默认项（不再是旧的 Builtin 档）。
        const bool isActive = !currentViewType.isEmpty() && editor.viewType == currentViewType;
        const bool isDefault = defaultViewType.isEmpty()
                                   ? editor.viewType == QLatin1String(DEFAULT_EDITOR_ASSOCIATION.id)
                                   : editor.viewType == defaultViewType;
        if (isActive && isDefault)
            item.description = QStringLiteral("Active and Default");
        else if (isActive)
            item.description = QStringLiteral("Active");
        else if (isDefault)
            item.description = QStringLiteral("Default");
        picks.push_back(std::move(item));
    }

    // 对位基准 :208-216：非 configureDefault picker 且资源有后缀时，末尾追加分隔项 + 齿轮项。
    if (!showDefaultPicker && !associationPattern(ref).isEmpty() &&
        associationPattern(ref).startsWith(QLatin1Char('*')))
    {
        quickinput::IQuickPickSeparator sep;
        picks.push_back(std::move(sep));
        quickinput::IQuickPickItem gear;
        gear.id = kConfigureDefaultId;
        gear.label = QStringLiteral("Configure default editor for '%1'...").arg(associationPattern(ref));
        quickinput::IQuickInputButton button;
        button.iconClass = QStringLiteral("gear");
        button.tooltip = QStringLiteral("Configure default");
        gear.buttons.push_back(std::move(button)); // 对位基准每项都可带齿轮按钮
        picks.push_back(std::move(gear));
    }
    return picks;
}

QString OpenWithEditorPicker::configureDefaultFor(IEditorResolverService *resolver, const IResourceEditorInput &ref,
                                                  const QString &viewType)
{
    if (!resolver || viewType.isEmpty())
        return QString();
    const QString pattern = associationPattern(ref);
    if (pattern.isEmpty())
        return QString();
    // 对位基准 persistDefaultAssociation（:73-81）+ 命令层 associationId（内置写 "default"）。
    // 默认编辑器归位后 viewType 即 DEFAULT_EDITOR_ASSOCIATION.id，选中它时写入的 id 天然是 "default"。
    // 纯一比一：只有 id==default 本体写 "default"，无 Builtin 档兼容。
    QString id = viewType;
    if (resolver->providerFor(viewType) != nullptr)
    {
        for (const auto &e : resolver->getEditors(ref))
            if (e.viewType == viewType && e.viewType == QLatin1String(DEFAULT_EDITOR_ASSOCIATION.id))
            {
                id = QString::fromLatin1(DEFAULT_EDITOR_ASSOCIATION.id);
                break;
            }
    }
    (void)resolver->setEditorAssociation(pattern, id);
    return pattern;
}

OpenWithPickResult OpenWithEditorPicker::pick(const IResourceEditorInput &ref, const OpenWithPickerOptions &options,
                                              const QString &currentViewType)
{
    OpenWithPickResult result;
    if (!m_quickInput || !m_resolver)
        return result;

    // 对位基准 doPick（:55-140）：createQuickPick(useSeparators) + 候选 + placeholder + 选中首项。
    auto picker = m_quickInput->createQuickPick(/*useSeparators=*/true);
    picker->setItems(buildPicks(m_resolver, ref, currentViewType, options.configureDefault));
    picker->setPlaceholder(options.configureDefault
                               ? QStringLiteral("Select new default editor for '%1'").arg(associationPattern(ref))
                               : QStringLiteral("Select editor for '%1'").arg(resourceName(ref)));

    const auto items = picker->items();
    for (const auto &entry : items)
        if (const auto *item = std::get_if<quickinput::IQuickPickItem>(&entry))
        {
            picker->setSelectedItems({*item});
            break;
        }

    // Promise→同步（已登记）：事件回路等到 accept / button / hide。
    // 基准 onDidAccept→返回 override；onDidTriggerItemButton→返回并持久关联；onDidHide→取消。
    bool accepted = false;
    bool buttonTriggered = false;
    quickinput::IQuickPickItem chosen;
    QEventLoop loop;
    bool quit = false;
    auto quitOnce = [&]() {
        if (!quit)
        {
            quit = true;
            loop.quit();
        }
    };
    quickinput::IQuickPick *pickerPtr = picker.get();
    const auto a =
        picker->onDidAccept()([pickerPtr, &chosen, &accepted, &quitOnce](const quickinput::IQuickPickDidAcceptEvent &) {
            const auto active = pickerPtr->activeItems();
            const auto selected = active.empty() ? pickerPtr->selectedItems() : active;
            if (selected.empty())
                return;
            chosen = selected.front();
            accepted = true;
            quitOnce();
        });
    const auto b = picker->onDidTriggerItemButton()([&](const quickinput::IQuickPickItemButtonEvent &e) {
        chosen = e.item;
        accepted = true;
        buttonTriggered = true;
        quitOnce();
    });
    const auto h = picker->onDidHide()([&]() { quitOnce(); });

    picker->show();
    // 测试用假 service：show() 内同步触发事件，loop.quit 已排队；真实 UI 才进入回路。
    if (!quit)
        loop.exec();

    if (!accepted || chosen.id.isEmpty())
        return result; // 取消

    // 对位基准 :158-164：选「Configure default」项时递归进入 showDefaultPicker 流程。
    if (chosen.id == kConfigureDefaultId)
    {
        OpenWithPickerOptions again = options;
        again.configureDefault = true;
        OpenWithPickResult nested = pick(ref, again, currentViewType);
        nested.configuredDefault = true;
        return nested;
    }
    // 对位基准 :166-171：返回 override = 选中 id；默认不改关联。
    result.viewType = chosen.id;
    if (options.configureDefault || buttonTriggered)
    {
        configureDefaultFor(m_resolver, ref, chosen.id);
        result.configuredDefault = true;
    }
    return result;
}

} // namespace nextpilot::plotscope::workbench
