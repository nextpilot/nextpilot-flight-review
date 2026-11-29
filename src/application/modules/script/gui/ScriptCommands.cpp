#include "IIntentExecutor.h"

#include "AppContext.h"
#include "DialogLauncherHub.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QString>
#include <QWidget>

// script 的动作面（VSCode 口径：动作 = 命令，交互归 owner 呈现层）。
//
// 运行脚本要先选文件（GUI 交互），属 script 模块自己的呈现层；壳按 id 交给
// 启动器表，不 include、不知道 script.run 的参数形状。
// 选完仍走 script.run 意图——与 CLI --run 同一条路径。

namespace {

void launchRunScript(QWidget *parent, nextpilot::plotscope::context::AppContext &appCtx,
                     nextpilot::plotscope::intent::IIntentExecutor &executor)
{
    Q_UNUSED(appCtx);
    const QString path = QFileDialog::getOpenFileName(parent, QStringLiteral("运行脚本"), QString(),
                                                      QStringLiteral("脚本 (*.lua *.py);;全部 (*)"));
    if (path.isEmpty())
        return; // 用户取消

    nextpilot::plotscope::intent::Intent intent;
    intent.op = QStringLiteral("script.run");
    intent.params[QStringLiteral("path")] = path;
    const auto r = executor.execute(intent);
    if (!r)
        QMessageBox::warning(parent, QStringLiteral("脚本失败"), r.error().message);
}

} // namespace

PS_REGISTER_DIALOG_LAUNCHER("app.action.runScript", scriptRun, launchRunScript)
