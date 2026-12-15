#include "editor/contrib/quickAccess/browser/commandsQuickAccess.h"

#include "editor/browser/editorExtensions.h"
#include "editor/common/fuzzyScorerLite.h"
#include "platform/commands/common/commands.h"

namespace nextpilot::plotscope::editor {

QList<CommandQuickPickItem> AbstractEditorCommandsQuickAccessProvider::getEditorCommands(
    const QString &query) const
{
    // 对位 commandsQuickAccess.ts :30-60 getEditorCommands：编辑器动作全量 + query 打分。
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

bool AbstractEditorCommandsQuickAccessProvider::provideWithTextEditor(const QuickAccessTextEditorContext &,
                                                                      const QString &query, QString &)
{
    // 对位基准 accept 路径：首候选经 CommandsRegistry 执行（runEditorCommand 同构）。
    const QList<CommandQuickPickItem> items = getEditorCommands(query);
    if (items.isEmpty())
        return true;
    nextpilot::plotscope::commands::commandsRegistry().executeById(items.first().commandId, QVariantMap(), nullptr);
    return true;
}

} // namespace nextpilot::plotscope::editor
