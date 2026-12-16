#pragma once

// VSCode `IEnvironmentService`（platform/environment/common/environment.ts）的最小对位。
//
// 只读环境事实：应用目录、用户数据目录、扩展目录、开发模式。
// 官方接口把 appName/appVersion 归 productService，本服务不含这些字段。
// 所有值由构造参数注入（不读全局 getenv / QCoreApplication），headless 可测、
// 跨进程可复现。纯接口，无 QObject；实现见 environmentService.h。

#include "base/common/uri.h"
#include "platform/environment/common/argv.h"
#include "platform/instantiation/common/instantiation.h"

#include <QHash>
#include <QString>
#include <optional>

namespace nextpilot::plotscope::environment {

// 对位基准 environment.ts:13 IDebugParams。
// port: number | null → std::optional<int>（null 用一个未设值承载）。
struct IDebugParams
{
    std::optional<int> port;
    bool breakOnStart = false; // 基准字段名 break（C++ 关键字，用 breakOnStart 承载）
};

// 对位基准 environment.ts:18 IExtensionHostDebugParams extends IDebugParams。
struct IExtensionHostDebugParams : IDebugParams
{
    QString debugId;
    QHash<QString, QString> env;
};

// 对位基准 environment.ts:28 ExtensionKind = 'ui' | 'workspace' | 'web'。
enum class ExtensionKind
{
    UI,
    Workspace,
    Web
};

class IEnvironmentService
{
public:
    virtual ~IEnvironmentService() = default;

    virtual QString appRoot() const = 0;       // 安装根目录
    virtual QString userDataDir() const = 0;   // 用户数据目录（设置/缓存）
    virtual QString extensionsDir() const = 0; // 外部扩展扫描根
    virtual bool isDevelopment() const = 0;
};

// 对位基准 environment.ts:114 INativeEnvironmentService extends IEnvironmentService。
// 字段保留基准语义；URI 用 foundation::URI，NativeParsedArgs 用本仓 argv.h 承载。
class INativeEnvironmentService : public IEnvironmentService
{
public:
    ~INativeEnvironmentService() override = default;

    virtual const NativeParsedArgs &args() const = 0;
    virtual QString appBundleRoot() const = 0;
    virtual foundation::URI userHome() const = 0;
    virtual foundation::URI appSettingsHome() const = 0;
    virtual foundation::URI tmpDir() const = 0;
    virtual QString userDataPath() const = 0;
    virtual QString extensionsPath() const = 0;
    virtual foundation::URI extensionsDownloadLocation() const = 0;
    virtual QString builtinExtensionsPath() const = 0;
    virtual bool useInMemorySecretStorage() const = 0;
    virtual bool crossOriginIsolated() const = 0;
    virtual QString exportPolicyData() const = 0;
    virtual QString exportDefaultKeybindings() const = 0;
};

} // namespace nextpilot::plotscope::environment

namespace nextpilot::plotscope::instantiation {
template <> struct ServiceTypeTag<environment::IEnvironmentService>
{
    static QString value() { return QStringLiteral("environmentService"); }
};
} // namespace nextpilot::plotscope::instantiation

// 服务标识（对位 VSCode 各服务文件内 Extensions 常量；去 k 前缀）。
namespace nextpilot::plotscope::workbench {
namespace Extensions {
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<
    ::nextpilot::plotscope::environment::IEnvironmentService>
    EnvironmentService{"environmentService"};
} // namespace Extensions
} // namespace nextpilot::plotscope::workbench
