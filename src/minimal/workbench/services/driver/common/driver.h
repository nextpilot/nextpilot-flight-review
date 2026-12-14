#pragma once

// 工作台驱动契约：对位 VSCode `src/vs/workbench/services/driver/common/driver.ts`（1.148.0）。
// 基准该文件定义 IElement/ILocaleInfo/ILocalizedStrings/ILogFile 数据契约与 IWindowDriver
// 接口（smoketest 构建 parse 的 START/END 段）；本仓逐一镜像同名类型与方法（方法去掉
// Promise 包装——本仓驱动与工作台同进程同步调用，无 IPC）。
//
// selector 口径：基准是 CSS selector（smoketest createSelector 生成 DOM 选择器）；本仓是
// Qt 单进程，收窄为 objectName（findChild 寻址）——语义对位"按稳定名找到唯一控件"。
// 实现见 browser/driver.h 的 BrowserWindowDriver（对位基准 browser/driver.ts 同名类）。

#include <QString>
#include <QVariantList>
#include <QVariantMap>

namespace nextpilot::plotscope::workbench {

// 对位基准 IElement：DOM 元素序列化。Qt 侧 tagName=metaObject 类名、className=样式类、
// textContent=可读文本、attributes=动态属性、children=子控件（recursive 时递归）。
struct DriverElement
{
    QString tagName;
    QString className;
    QString textContent;
    QVariantMap attributes;
    QVariantList children;
    int top = 0;
    int left = 0;
};

// 对位基准 ILocaleInfo。
struct DriverLocaleInfo
{
    QString language;
    QString locale;
};

// 对位基准 ILocalizedStrings（基准 platform/languagePacks 的 open/close/find 三串）。
struct DriverLocalizedStrings
{
    QString open;
    QString close;
    QString find;
};

// 对位基准 ILogFile。
struct DriverLogFile
{
    QString relativePath;
    QString contents;
};

// 对位基准 IWindowDriver（12 方法同名同序）。
class IWindowDriver
{
public:
    virtual ~IWindowDriver() = default;

    virtual void setValue(const QString &selector, const QString &text, QString *error = nullptr) = 0;
    virtual bool isActiveElement(const QString &selector, QString *error = nullptr) = 0;
    virtual std::vector<DriverElement> getElements(const QString &selector, bool recursive,
                                                   QString *error = nullptr) = 0;
    virtual QVariantMap getElementXY(const QString &selector, int xoffset = -1, int yoffset = -1,
                                     QString *error = nullptr) = 0;
    virtual void typeInEditor(const QString &selector, const QString &text, QString *error = nullptr) = 0;
    virtual QVariantMap getEditorSelection(const QString &selector, QString *error = nullptr) = 0;
    virtual QStringList getTerminalBuffer(const QString &selector, QString *error = nullptr) = 0;
    virtual void writeInTerminal(const QString &selector, const QString &text, QString *error = nullptr) = 0;
    virtual DriverLocaleInfo getLocaleInfo() = 0;
    virtual DriverLocalizedStrings getLocalizedStrings() = 0;
    virtual std::vector<DriverLogFile> getLogs() = 0;
    virtual void whenWorkbenchRestored() = 0;
};

} // namespace nextpilot::plotscope::workbench
