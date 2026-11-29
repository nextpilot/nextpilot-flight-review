#include "IIntentExecutor.h"

#include "AppContext.h"
#include "DialogLauncherHub.h"

#include <QInputDialog>
#include <QJsonArray>
#include <QLineEdit>
#include <QMessageBox>
#include <QString>
#include <QStringList>
#include <QWidget>

// workspace 的动作面（VSCode 口径：动作 = 命令，交互归 owner 呈现层）。
//
// 打开/保存工作区预设要先输入/选择预设名（GUI 交互），属 workspace 模块自己的
// 呈现层；壳按 id 交给启动器表，不 include、不知道 workspace.preset.* 的参数形状。
// 落盘与重建仍走 workspace.preset.* 意图——与 CLI 同一条路径。

namespace {

void launchSaveWorkspace(QWidget *parent, nextpilot::plotscope::context::AppContext &appCtx,
                         nextpilot::plotscope::intent::IIntentExecutor &executor)
{
    Q_UNUSED(appCtx);
    bool ok = false;
    const QString name =
        QInputDialog::getText(parent, QStringLiteral("保存工作区"), QStringLiteral("预设名（源清单 + 画布布局）"),
                              QLineEdit::Normal, QString(), &ok)
            .trimmed();
    if (!ok || name.isEmpty())
        return;

    nextpilot::plotscope::intent::Intent intent;
    intent.op = QStringLiteral("workspace.preset.save");
    intent.params[QStringLiteral("name")] = name;
    const auto r = executor.execute(intent);
    if (!r)
    {
        QMessageBox::warning(parent, QStringLiteral("保存失败"), r.error().message);
        return;
    }
    const QVariantMap payload = r.value().payload.toMap();
    QMessageBox::information(parent, QStringLiteral("已保存工作区"),
                             QStringLiteral("%1（源 %2，页 %3）")
                                 .arg(name)
                                 .arg(payload.value(QStringLiteral("sources")).toInt())
                                 .arg(payload.value(QStringLiteral("pages")).toInt()));
}

void launchOpenWorkspace(QWidget *parent, nextpilot::plotscope::context::AppContext &appCtx,
                         nextpilot::plotscope::intent::IIntentExecutor &executor)
{
    Q_UNUSED(appCtx);
    // 先问有哪些预设（同一份目录由模块扫），再让用户选，最后按名整体打开。
    nextpilot::plotscope::intent::Intent listIntent;
    listIntent.op = QStringLiteral("workspace.preset.list");
    const auto listed = executor.execute(listIntent);
    if (!listed)
    {
        QMessageBox::warning(parent, QStringLiteral("读取预设列表失败"), listed.error().message);
        return;
    }
    QStringList names;
    const QJsonArray presets = listed.value().payload.toJsonArray();
    for (const QJsonValue &v : presets)
        names.append(v.toObject().value(QStringLiteral("name")).toString());
    if (names.isEmpty())
    {
        QMessageBox::information(parent, QStringLiteral("打开工作区"), QStringLiteral("还没有保存过工作区"));
        return;
    }

    bool ok = false;
    const QString name =
        QInputDialog::getItem(parent, QStringLiteral("打开工作区"), QStringLiteral("选择预设"), names, 0, false, &ok);
    if (!ok || name.isEmpty())
        return;

    nextpilot::plotscope::intent::Intent intent;
    intent.op = QStringLiteral("workspace.preset.open");
    intent.params[QStringLiteral("name")] = name;
    const auto r = executor.execute(intent);
    if (!r)
    {
        QMessageBox::warning(parent, QStringLiteral("打开失败"), r.error().message);
        return;
    }
}

} // namespace

PS_REGISTER_DIALOG_LAUNCHER("workspace.save", workspaceSave, launchSaveWorkspace)
PS_REGISTER_DIALOG_LAUNCHER("workspace.open", workspaceOpen, launchOpenWorkspace)
