#include "DataCommands.h"

#include "AppContext.h"
#include "ICommands.h"
#include "IFormatHints.h"
#include "IIntentExecutor.h"
#include "IStatusbarService.h"
#include "InstantiationService.h"

#include <QApplication>
#include <QFileDialog>
#include <QFileInfo>
#include <QVariantMap>
#include <QWidget>

namespace nextpilot::plotscope::data {
namespace {

using foundation::fail;
using foundation::Result;

} // namespace

bool installDataCommands(nextpilot::plotscope::instantiation::InstantiationService *services,
                         nextpilot::plotscope::context::AppContext *appCtx,
                         nextpilot::plotscope::intent::IIntentExecutor *executor)
{
    if (!services || !appCtx || !executor)
        return false;
    auto *commands =
        services->getService<nextpilot::plotscope::workbench::ICommands>(QStringLiteral("vscode.commands"));
    if (!commands)
        return false;
    const auto *hints =
        services->getService<nextpilot::plotscope::workbench::IFormatHints>(QStringLiteral("format.hints"));
    auto *statusbar =
        services->getService<nextpilot::plotscope::workbench::IStatusbarService>(QStringLiteral("vscode.statusbar"));

    int installed = 0;
    const QStringList drivers = hints ? hints->formatIds() : QStringList();
    for (const QString &driverId : drivers)
    {
        if (driverId.isEmpty())
            continue;
        for (const QString &commandId :
             {QStringLiteral("data.source.") + driverId, QStringLiteral("data.source.common.") + driverId})
        {
            commands->registerCommand(commandId, [=](const QVariantMap &) {
                QString filter = QStringLiteral("全部 (*)");
                QString displayName;
                if (hints)
                {
                    const QString hint = hints->fileFilter(driverId);
                    if (!hint.isEmpty())
                        filter = hint + QStringLiteral(";;全部 (*)");
                    displayName = hints->displayName(driverId);
                }
                const QStringList files = QFileDialog::getOpenFileNames(
                    QApplication::activeWindow(),
                    QStringLiteral("打开 %1").arg(displayName.isEmpty() ? driverId : displayName), QString(), filter);
                for (const QString &path : files)
                {
                    nextpilot::plotscope::intent::Intent intent;
                    intent.op = QStringLiteral("data.load");
                    intent.params[QStringLiteral("path")] = path;
                    intent.params[QStringLiteral("format")] = driverId;
                    const Result<nextpilot::plotscope::intent::IntentResult> r = executor->execute(intent);
                    if (!r)
                    {
                        if (statusbar)
                            statusbar->flash(QStringLiteral("载入失败: %1").arg(r.error().message));
                        return Result<QVariant>(r.error());
                    }
                    const int dsId = r.value().payload.toMap().value(QStringLiteral("dataset")).toInt();
                    if (statusbar)
                        statusbar->flash(QStringLiteral("已载入数据集 #%1").arg(dsId));
                }
                return Result<QVariant>(QVariant(true));
            });
            ++installed;
        }
    }
    return true;
}

} // namespace nextpilot::plotscope::data
