#pragma once

// BrowserWindowDriver：对位 VSCode `src/vs/workbench/services/driver/browser/driver.ts`
// （1.148.0）的同名类——基准在 browser 侧实现 IWindowDriver（DOM 查询 + 事件派发），
// 本仓在 Qt Widgets 上实现同名 12 方法（selector=objectName）。
//
// 自动化动作（key/click/capturePage/command/settle/terminate/runScript）：基准归
// test/automation（npm vscode-smoketest + Playwright，仓库外客户端经 IPC 调
// IWindowDriver）；本仓单进程无 IPC/Playwright，这部分以进程内等价并入本类实现，
// 方法名对位 Playwright API（keyboard.press / mouse.click / page.screenshot）。
// DriverStep 与 runScript 即 test/automation 的 smoketest flow 等价物。

#include "workbench/services/driver/common/driver.h"

#include <QPointer>
#include <QString>
#include <QVariantMap>
#include <functional>
#include <vector>

class QLineEdit;

namespace nextpilot::plotscope::workbench {

// test/automation 等价：单个驱动步骤（op 词表见 runScript 注释）。
struct DriverStep
{
    QString op;
    QVariantMap params;
};

class BrowserWindowDriver : public IWindowDriver
{
public:
    explicit BrowserWindowDriver(QWidget *workbenchWindow);

    // —— IWindowDriver 12 方法（对位基准同名方法，Qt 语义）——
    void setValue(const QString &selector, const QString &text, QString *error = nullptr) override;
    bool isActiveElement(const QString &selector, QString *error = nullptr) override;
    std::vector<DriverElement> getElements(const QString &selector, bool recursive, QString *error = nullptr) override;
    QVariantMap getElementXY(const QString &selector, int xoffset = -1, int yoffset = -1,
                             QString *error = nullptr) override;
    void typeInEditor(const QString &selector, const QString &text, QString *error = nullptr) override;
    QVariantMap getEditorSelection(const QString &selector, QString *error = nullptr) override;
    QStringList getTerminalBuffer(const QString &selector, QString *error = nullptr) override;
    void writeInTerminal(const QString &selector, const QString &text, QString *error = nullptr) override;
    DriverLocaleInfo getLocaleInfo() override;
    DriverLocalizedStrings getLocalizedStrings() override;
    std::vector<DriverLogFile> getLogs() override;
    void whenWorkbenchRestored() override;

    // —— test/automation 等价（Playwright API 名）——
    // keyboard.press：QKeySequence 解析后向焦点控件发 QKeyEvent。
    void key(const QString &keys, QString *error = nullptr);
    // mouse.click：控件中心点发 QMouseEvent（press+release）。
    void click(const QString &selector, QString *error = nullptr);
    // page.screenshot：全屏软光栅截图落盘。
    bool capturePage(const QString &absolutePath);
    // smoketest executeCommand：命令层是工作台唯一稳定意图入口。
    void command(const QString &id, QString *error = nullptr);

    // smoketest flow 等价：顺序执行步骤、事件循环驱动（QTimer 链）、任一步失败记数继续，
    // 结束后回调退出码（失败数>0 → 1）。op 词表：
    //   command {id}            executeCommand
    //   settle {ms=600}         waitFor 系列
    //   capturePage {out}       page.screenshot（相对 outDir）
    //   key {keys}              keyboard.press
    //   click {widget}          mouse.click
    //   setValue {widget,text}  IWindowDriver.setValue
    //   terminate               提前收场（其余步骤跳过）
    void runScript(const std::vector<DriverStep> &steps, const QString &outDir, std::function<void(int)> onDone);

private:
    QWidget *findSelector(const QString &selector, QString *error = nullptr) const;
    DriverElement serializeElement(QWidget *widget, bool recursive) const; // 对位基准同名私有方法
    void runStep();
    void scheduleNext(int delayMs = 120);

    QPointer<QWidget> m_window;
    int m_failed = 0;
    QString m_outDir;
    std::function<void(int)> m_onDone;
    std::vector<DriverStep> m_steps;
    int m_step = 0;
    bool m_terminated = false;
};

} // namespace nextpilot::plotscope::workbench
