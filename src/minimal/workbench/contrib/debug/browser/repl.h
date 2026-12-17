#pragma once

// 调试控制台（workbench.panel.repl）：对位 VSCode
// `workbench/contrib/debug/browser/repl.ts`（类 `Repl`）的最小可用形态。
//
// 数据模型沿用 VSCode Debug Console 的语义（对位 replModel.ts）：由 ReplModel 持有元素集合，
// 视图订阅 onDidChangeElements 重绘；元素由调试暂停/单步/表达式求值与结果写入。
// 数据源是 DebugService/ReplModel（不再与输出面板共用单条 LogService 消息流——输出面板
// 主路径已改走 IOutputService 通道），零业务依赖。
// 空工作台无求值后端，本面板是只读事件视图——求值是宿主扩展的职责，
// 工作台不持有也不自造跳转/求值接口。

#include <QWidget>
#include <QString>
#include "platform/commands/common/commands.h"
#include "workbench/contrib/debug/common/replModel.h"

class QPlainTextEdit;

namespace nextpilot::plotscope::workbench {
class Workbench;
}

namespace nextpilot::plotscope::workbench {

class Repl final : public QWidget
{
    Q_OBJECT
public:
    explicit Repl(Workbench &workbench, QWidget *parent = nullptr);

    // 追加一条（仅 debug 级别入视图；公开供单测直接喂数据）。
    void appendMessage(const QString &level, const QString &source, const QString &text, const QString &locator);
    void clearConsole();

public:
    // 调试控制台元素模型（对位 VSCode ReplView 持有 ReplModel）：状态唯一源。
    const workbench::ReplModel &model() const { return m_model; }
    workbench::ReplModel &model() { return m_model; }

private:
    void reloadFromLog();
    void renderModel();

    Workbench &m_workbench;
    QPlainTextEdit *m_view = nullptr;
    workbench::ReplModel m_model;
};

// 视图工厂（导出）：工作台装配经 registerViewProvider 注册（owner core.workbench）。
QWidget *createReplView(Workbench &workbench, commands::ICommandService &exec, QWidget *parent);

} // namespace nextpilot::plotscope::workbench
