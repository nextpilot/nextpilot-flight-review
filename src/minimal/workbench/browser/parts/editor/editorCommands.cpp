#include "workbench/browser/parts/editor/editorCommands.h"

namespace nextpilot::plotscope::workbench {

std::vector<std::unique_ptr<base::IDisposable>> registerEditorCommands(commands::CommandsRegistry &commands,
                                                                       MenuRegistry &menus,
                                                                       const SplitEditorDelegate &splitEditor)
{
    std::vector<std::unique_ptr<base::IDisposable>> registrations;

    // 元数据：对位基准 SplitEditorAction 的 descriptor（title/category/f1: true）与默认键位
    // Ctrl+\（editorActions.ts 的 keybinding）。本仓元数据仍走 CommandPresentation 聚合。
    commands::CommandPresentation metadata;
    metadata.id = QString::fromLatin1(SPLIT_EDITOR);
    metadata.title = QStringLiteral("拆分编辑器组");
    metadata.category = QStringLiteral("视图");
    metadata.shortcut = QStringLiteral("Ctrl+\\");
    metadata.provider = QStringLiteral("app.shell");
    (void)commands.addCommandPresentation(metadata);
    registrations.push_back(menus.appendMenuItem(MenuId::commandPalette(),
                                                 RibbonMenuItem(QString::fromLatin1(SPLIT_EDITOR), QString(), QString(),
                                                                QVariant(), 0, QStringLiteral("app.skeleton"))));

    // handler：基准 run = splitEditor(accessor.get(IEditorGroupsService), direction, ctx)。
    // 本仓拆分由组合根注入（EditorPart::splitGroup），失败提示也在注入侧完成。
    commands::ICommandHandler handler = [splitEditor](const instantiation::ServicesAccessor &,
                                                      const QVariantMap &) -> QVariant {
        if (splitEditor)
            (void)splitEditor();
        return QVariant();
    };
    registrations.push_back(commands.registerCommand(QString::fromLatin1(SPLIT_EDITOR), handler));

    return registrations;
}

} // namespace nextpilot::plotscope::workbench
