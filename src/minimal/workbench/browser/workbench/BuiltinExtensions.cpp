#include "BuiltinExtensions.h"

#include "WorkbenchActions.h"
#include "WorkbenchStarter.h"
#include "WorkbenchViewContributions.h"
#include "workbench/contrib/files/browser/FileExplorerContribution.h"
#include "workbench/contrib/settings/browser/SettingsContribution.h"

#include <QDebug>

namespace nextpilot::plotscope::workbench {

void registerStandardBuiltinExtensions(WorkbenchStarter &starter)
{
    // VSCode `workbench.web.main.ts` 的集中 import 对位：标准内置只在这一处登记。
    ExtensionDescription shellDescription;
    ContributesDoc shellDoc = shellContributes();
    shellDoc.owner = QStringLiteral("core.workbench.shell");
    shellDescription.identifier = shellDoc.owner;
    shellDescription.name = QStringLiteral("Workbench Shell");
    shellDescription.activationEvents = {QStringLiteral("onStartupFinished")};
    shellDescription.contributes = shellDoc;
    if (!starter.registerBuiltinExtension(shellDescription, {}))
        qWarning() << "[BuiltinExtensions] 壳扩展登记失败";

    ExtensionDescription builtinViewsDescription;
    builtinViewsDescription.identifier = QStringLiteral("core.workbench");
    builtinViewsDescription.name = QStringLiteral("Workbench Builtin Views");
    builtinViewsDescription.activationEvents = {QStringLiteral("onStartupFinished")};
    builtinViewsDescription.contributes = builtinWorkbenchViewContributes();
    if (!starter.registerBuiltinExtension(builtinViewsDescription, {}))
        qWarning() << "[BuiltinExtensions] 内置视图扩展登记失败";

    // Settings 不再是声明型扩展：声明、provider、命令由 contribution initialize 自包含。
    if (!settings::registerSettingsContribution(*starter.contributions(), starter.minimalConfiguration()))
        qWarning() << "[BuiltinExtensions] Settings contribution 登记失败";

    // files 是标准内置 workbench contribution：声明、provider 由 initialize 自包含。
    if (!files::registerFileExplorerContribution(*starter.contributions(),
                                                 starter.productConfiguration().workspaceFolder))
        qWarning() << "[BuiltinExtensions] File Explorer contribution 登记失败";
}

} // namespace nextpilot::plotscope::workbench
