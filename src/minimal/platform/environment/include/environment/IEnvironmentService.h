#pragma once

// VSCode `IEnvironmentService`（platform/environment/common）的最小对位。
//
// 只读环境事实：应用目录、用户数据目录、扩展目录、应用名/版本、开发模式。
// 所有值由构造参数注入（不读全局 getenv / QCoreApplication），headless 可测、
// 跨进程可复现。纯接口，无 QObject。

#include "ServiceIdentifier.h"

#include <QString>

namespace nextpilot::plotscope::environment {

class IEnvironmentService
{
public:
    virtual ~IEnvironmentService() = default;

    virtual QString appRoot() const = 0;       // 安装根目录
    virtual QString userDataDir() const = 0;   // 用户数据目录（设置/缓存）
    virtual QString extensionsDir() const = 0; // 外部扩展扫描根
    virtual QString appName() const = 0;
    virtual QString appVersion() const = 0;
    virtual bool isDevelopment() const = 0;
};

} // namespace nextpilot::plotscope::environment

namespace nextpilot::plotscope::instantiation {
template <> struct ServiceTypeTag<environment::IEnvironmentService>
{
    static QString value() { return QStringLiteral("vscode.environment"); }
};
} // namespace nextpilot::plotscope::instantiation
