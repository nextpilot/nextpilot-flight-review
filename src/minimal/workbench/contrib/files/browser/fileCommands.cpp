#include "workbench/contrib/files/browser/fileCommands.h"

namespace nextpilot::plotscope::workbench::files {

std::vector<std::unique_ptr<base::IDisposable>> registerFileCommands(commands::CommandsRegistry &commands,
                                                                     const OpenAndPassFocusDelegate &openAndPassFocus)
{
    std::vector<std::unique_ptr<base::IDisposable>> registrations;

    // 对位 fileCommands.ts:129-137：打开选中资源并把焦点交给编辑器。
    // 降级（同基准单组语义）：单编辑组下"交给焦点"= 普通打开并聚焦新页签；多组
    // openEditors 到 SIDE_GROUP 的能力落地前不改语义。
    commands::ICommandHandler handler = [openAndPassFocus](const instantiation::ServicesAccessor &,
                                                           const QVariantMap &) -> QVariant {
        if (openAndPassFocus)
            openAndPassFocus();
        return QVariant();
    };
    registrations.push_back(commands.registerCommand(QString::fromLatin1(OPEN_AND_PASS_FOCUS_COMMAND_ID), handler));

    return registrations;
}

} // namespace nextpilot::plotscope::workbench::files
