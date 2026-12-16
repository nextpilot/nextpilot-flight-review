#include "editor/contrib/quickAccess/browser/commandsQuickAccess.h"

#include <functional>
#include <utility>
#include <vector>

#include "editor/browser/editorExtensions.h"
#include "editor/common/fuzzyScorerLite.h"
#include "platform/commands/common/commands.h"
#include "platform/quickinput/common/quickInput.h"

namespace nextpilot::plotscope::editor {

using base::DisposableStore;
using base::IDisposable;
using base::toDisposable;
using quickinput::IQuickAccessProviderRunOptions;
using quickinput::IQuickPick;
using quickinput::IQuickPickDidAcceptEvent;
using quickinput::IQuickPickItem;

AbstractEditorCommandsQuickAccessProvider::AbstractEditorCommandsQuickAccessProvider()
    : AbstractEditorNavigationQuickAccessProvider(IEditorNavigationQuickAccessOptions{/* canAcceptInBackground */ true})
{
}

QList<CommandQuickPickItem> AbstractEditorCommandsQuickAccessProvider::getEditorCommands(const QString &query) const
{
    // 对位 :30-60 getEditorCommands：编辑器动作全量 + query 打分。
    QList<CommandQuickPickItem> matched;
    const QString value = query.trimmed();
    const std::vector<EditorAction *> actions = EditorExtensionsRegistry::getEditorActions();
    for (EditorAction *action : actions)
    {
        CommandQuickPickItem item;
        item.commandId = action->id;
        item.label = action->label();
        const QVariant description = action->metadata.value(QStringLiteral("description"));
        if (description.isValid() && !description.toString().isEmpty())
            item.commandDescription = description.toString(); // 基准 :44-52 description 呈现面
        if (value.isEmpty())
        {
            item.score = 1; // 空 query = 全量（基准 picker.items 全量填充）
            matched.append(item);
            continue;
        }
        item.score = fuzzyScoreLite(item.label, value);
        if (item.score > 0)
            matched.append(item);
    }
    std::sort(matched.begin(), matched.end(),
              [](const CommandQuickPickItem &a, const CommandQuickPickItem &b) { return a.score > b.score; });
    return matched;
}

std::unique_ptr<IDisposable>
AbstractEditorCommandsQuickAccessProvider::provideWithoutTextEditor(IQuickPick *picker,
                                                                    const foundation::CancellationToken &)
{
    const QString label = QStringLiteral("No matching commands.");
    IQuickPickItem item;
    item.label = label;
    item.ariaLabel = label;
    picker->setAriaLabel(label);
    picker->setItems(quickinput::toQuickPickInputs({item}));
    return toDisposable([]() {});
}

std::unique_ptr<IDisposable> AbstractEditorCommandsQuickAccessProvider::provideWithTextEditor(
    const IQuickAccessTextEditorContext &, IQuickPick *picker, const foundation::CancellationToken &,
    const IQuickAccessProviderRunOptions &)
{
    auto *disposables = new DisposableStore();

    picker->setAriaLabel(QStringLiteral("Go to command. Type a command name, then press Enter to run it."));

    // 输入变化即重算候选（基准 picker.items 填充面）。
    auto updatePicker = std::make_shared<std::function<void()>>();
    *updatePicker = [this, picker, updatePicker]() {
        const QList<CommandQuickPickItem> commands = getEditorCommands(picker->value());
        std::vector<IQuickPickItem> items;
        items.reserve(static_cast<size_t>(commands.size()));
        for (const CommandQuickPickItem &command : commands)
        {
            IQuickPickItem item;
            item.id = command.commandId;
            item.label = command.label;
            item.description = command.commandDescription;
            item.accept = [commandId = command.commandId]() {
                commands::commandsRegistry().executeById(commandId, QVariantMap(), nullptr);
            };
            items.push_back(std::move(item));
        }
        picker->setItems(quickinput::toQuickPickInputs(std::move(items)));
    };

    disposables->add(picker->onDidChangeValue()([updatePicker](const QString &) { (*updatePicker)(); }).release());

    disposables->add(picker
                         ->onDidAccept()([picker](const IQuickPickDidAcceptEvent &event) {
                             auto items = picker->activeItems();
                             if (items.empty())
                                 items = picker->selectedItems();
                             if (items.empty())
                                 return;
                             const IQuickPickItem &item = items.front();
                             if (item.accept)
                                 item.accept();
                             if (!event.inBackground)
                                 picker->hide();
                         })
                         .release());

    (*updatePicker)();

    return std::unique_ptr<IDisposable>(disposables);
}

} // namespace nextpilot::plotscope::editor
