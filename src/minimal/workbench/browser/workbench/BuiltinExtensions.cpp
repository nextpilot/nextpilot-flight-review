#include "BuiltinExtensions.h"

#include "workbench/common/include/WorkbenchServiceIds.h"

#include "Workbench.h"
#include "WorkbenchActions.h"
#include "WorkbenchViewContributions.h"
#include "workbench/services/extensions/common/ExtensionDescription.h"
#include "workbench/common/contributions/WorkbenchContributionsRegistry.h"
#include "workbench/contrib/files/browser/FileExplorerContribution.h"
#include "workbench/contrib/settings/browser/SettingsContribution.h"

#include <QDebug>

namespace nextpilot::plotscope::workbench {

void registerStandardBuiltinExtensions(Workbench &workbench)
{
    // VSCode `workbench.web.main.ts` 的集中 import 对位：标准内置只在这一处登记。
    // 4/4：内置登记门面由 Workbench 组合根持有，经它登记（core.* owner 占位）。
    ExtensionDescription shellDescription;
    ContributesDoc shellDoc = shellContributes();
    shellDoc.owner = QStringLiteral("core.workbench.shell");
    shellDescription.identifier = shellDoc.owner;
    shellDescription.name = QStringLiteral("Workbench Shell");
    shellDescription.activationEvents = {QStringLiteral("onStartupFinished")};
    shellDescription.contributes = shellDoc;
    if (!workbench.registerBuiltinExtension(shellDescription, {}))
        qWarning() << "[BuiltinExtensions] 壳扩展登记失败";

    ExtensionDescription builtinViewsDescription;
    builtinViewsDescription.identifier = QStringLiteral("core.workbench");
    builtinViewsDescription.name = QStringLiteral("Workbench Builtin Views");
    builtinViewsDescription.activationEvents = {QStringLiteral("onStartupFinished")};
    builtinViewsDescription.contributes = builtinWorkbenchViewContributes();
    if (!workbench.registerBuiltinExtension(builtinViewsDescription, {}))
        qWarning() << "[BuiltinExtensions] 内置视图扩展登记失败";

    // Settings / files 的贡献在各自文件的模块顶层 `registerWorkbenchContribution2` 已登记
    // （对位基准），组合根不重复登记。
}

} // namespace nextpilot::plotscope::workbench
