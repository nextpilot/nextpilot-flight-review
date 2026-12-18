#pragma once

#include <QWidget>
#include "platform/commands/common/commands.h"
#include "base/common/lifecycle.h"

#include <memory>

class QPlainTextEdit;

namespace nextpilot::plotscope::workbench {
class Workbench;
class IOutputService;
}

namespace nextpilot::plotscope::workbench {

// 输出面板（ViewContainerLocation::Panel）：**全量**消息流。
//
// 与终端的分工：终端是交互式 REPL（能输入、能求值），输出是只读的进程日志视图
// （脚本 print、外壳提示、调试事件全收）。与问题的分工：问题只留 warn/error，
// 输出保留全部级别——排查"为什么这条错误前面还有一堆 info"时用。
//
// 数据源是 IOutputService 的 active channel：订阅通道 onDidChangeContent / onActiveOutputChannel
// 增量刷新（对位基准 OutputViewPane.showChannel）；bare 工作台无服务时回退 messageAppended。
class OutputViewPane final : public QWidget
{
    Q_OBJECT
public:
    explicit OutputViewPane(workbench::Workbench &workbench, QWidget *parent = nullptr);
    ~OutputViewPane() override;

    // 追加一条（内部在信号上调用；公开是为了单测直接喂数据）。
    void appendMessage(const QString &level, const QString &source, const QString &text, const QString &locator);
    void clearLog();

private:
    void reloadFromLog();
    void reloadFromChannel();

    workbench::Workbench &m_workbench;
    QPlainTextEdit *m_view = nullptr;
    IOutputService *m_outputService = nullptr;
    std::unique_ptr<base::IDisposable> m_contentSub;
    std::unique_ptr<base::IDisposable> m_activeSub;
};

// 视图工厂（导出）：工作台装配经它把本视图的 provider 注册进 ViewProviderService
// （registerViewProvider，owner core.workbench，见 WorkbenchViewContributions.cpp）。
QWidget *createOutputPanel(nextpilot::plotscope::workbench::Workbench &workbench, commands::ICommandService &exec,
                           QWidget *parent);

} // namespace nextpilot::plotscope::workbench
