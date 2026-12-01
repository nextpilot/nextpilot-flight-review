#include "MinimalBuiltins.h"

#include "WorkbenchStarter.h"
#include "workbench/contrib/files/browser/FileExplorerContribution.h"

#include <QDebug>

namespace nextpilot::plotscope::workbench {

nextpilot::plotscope::product::ProductConfiguration minimalProductConfiguration()
{
    using nextpilot::plotscope::product::ProductConfiguration;

    ProductConfiguration spec;
    spec.id = QStringLiteral("minimal");
    spec.displayName = QStringLiteral("PlotScope Minimal");
    spec.version = QStringLiteral("0.1.0");
    // aboutText 留空：空工作台不带 PlotScope 的用途说明（19b——业务文案不随产品身份外溢）。
    // defaultPanels 的 viewId 只在 files 模块内取，入口不写。
    spec.defaultPanels = {{files::fileExplorerViewId(), QString(), true}};
    // moduleIds 留空：不装载任何模块。
    return spec;
}

void registerMinimalBuiltinExtensions(WorkbenchStarter &starter)
{
    // 对位 VSCode workbench.desktop.main.ts 的 `import '.../files.contribution'`：
    // files 是 minimal 的内置 workbench contribution，声明面与 provider 由 initialize 自包含。
    if (!files::registerFileExplorerContribution(*starter.contributions(),
                                                 starter.productConfiguration().workspaceFolder))
        qWarning() << "[MinimalBuiltins] File Explorer contribution 登记失败";
}

} // namespace nextpilot::plotscope::workbench
