#pragma once

// VSCode `platform/environment/common/environmentService.ts`：EnvironmentService 实现（接口在 environment.h）。
#include "base/common/uri.h"
#include "platform/environment/common/environment.h"

#include <QString>

namespace nextpilot::plotscope::environment {

// 对位基准 environmentService.ts:20 INativeEnvironmentPaths。
struct INativeEnvironmentPaths
{
    QString userDataDir; // 用户数据目录（持久化，不含 homeDir 内容）
    QString homeDir;     // 用户主目录（持久化扩展与全局配置）
    QString tmpDir;      // 操作系统临时目录
};

// 对位基准 environmentService.ts:43 AbstractNativeEnvironmentService implements INativeEnvironmentService。
// 基准以 @memoize getter 暴露路径；C++ 用普通 getter（值语义）承载，路径由构造注入的 paths/args 计算。
// 基准构造依赖 IProductService/isBuilt，本仓无 IProductService 具名类型，故以两个纯虚钩子
// productDataFolderName()/isBuilt() 承载该依赖，子类实现——保持 abstract 语义与依赖方向。
class AbstractNativeEnvironmentService : public INativeEnvironmentService
{
public:
    AbstractNativeEnvironmentService(NativeParsedArgs args, INativeEnvironmentPaths paths)
        : m_args(std::move(args)), m_paths(std::move(paths))
    {
    }
    ~AbstractNativeEnvironmentService() override = default;

    // 基准对 IProductService / isBuilt 的依赖钩子（子类实现）。
    virtual QString productDataFolderName() const = 0;
    virtual bool isBuilt() const = 0;

    // === INativeEnvironmentService getter 面（对位基准各 @memoize getter）===
    const NativeParsedArgs &args() const override { return m_args; }
    QString appRoot() const override { return m_appRoot.isEmpty() ? m_paths.homeDir : m_appRoot; }
    QString userDataDir() const override { return m_paths.userDataDir; }
    QString userDataPath() const override { return m_paths.userDataDir; }
    QString extensionsDir() const override { return extensionsPath(); }
    QString extensionsPath() const override { return m_paths.homeDir + QStringLiteral("/extensions"); }
    QString builtinExtensionsPath() const override { return appRoot() + QStringLiteral("/../extensions"); }
    bool isDevelopment() const override { return !m_args.extensionDevelopmentPath.isEmpty(); }
    bool useInMemorySecretStorage() const override { return false; }
    bool crossOriginIsolated() const override { return false; }
    QString exportPolicyData() const override { return {}; }
    QString exportDefaultKeybindings() const override { return {}; }
    QString appBundleRoot() const override { return appRoot(); }
    foundation::URI userHome() const override { return foundation::URI::file(m_paths.homeDir); }
    foundation::URI appSettingsHome() const override
    {
        return foundation::URI::file(userDataPath() + QStringLiteral("/User"));
    }
    foundation::URI tmpDir() const override { return foundation::URI::file(m_paths.tmpDir); }
    foundation::URI extensionsDownloadLocation() const override
    {
        return foundation::URI::file(userDataPath() + QStringLiteral("/CachedExtensionVSIXs"));
    }

    // 基准附加 getter（供子类/消费端使用）
    foundation::URI cacheHome() const { return foundation::URI::file(userDataPath()); }
    foundation::URI userRoamingDataHome() const { return appSettingsHome().with(Schemas_vscodeUserData()); }
    foundation::URI userDataSyncHome() const
    {
        return foundation::URI::file(userDataPath() + QStringLiteral("/User/sync"));
    }

    void setAppRoot(const QString &root) { m_appRoot = root; }

protected:
    // 基准 appSettingsHome.with({ scheme: Schemas.vscodeUserData })。
    static QString Schemas_vscodeUserData() { return QStringLiteral("vscode-userdata"); }

    NativeParsedArgs m_args;
    INativeEnvironmentPaths m_paths;
    QString m_appRoot;
};

// 本仓运行承载：轻量 EnvironmentService（继续 implements IEnvironmentService，供 workbench 注入）。
// 与基准 AbstractNativeEnvironmentService 并存：后者是平台原生契约的完整承载，前者是本仓实际注入点。
class EnvironmentService final : public IEnvironmentService
{
public:
    // 构造参数载体：基准 environmentService.ts 的构造函数接收
    // (NativeParsedArgs, INativeEnvironmentPaths, IProductService) 三个注入依赖，C++ 侧以聚合
    // struct 承载同类输入。类内嵌套，作用域限定为 EnvironmentService::Options，不与基准任何
    // 文件级类型重名——属语言承载差异。
    struct Options
    {
        QString appRoot;
        QString userDataDir;
        QString extensionsDir;
        bool isDevelopment = false;
    };
    explicit EnvironmentService(Options options);
    QString appRoot() const override { return m_options.appRoot; }
    QString userDataDir() const override { return m_options.userDataDir; }
    QString extensionsDir() const override { return m_options.extensionsDir; }
    bool isDevelopment() const override { return m_options.isDevelopment; }

private:
    const Options m_options;
};

} // namespace nextpilot::plotscope::environment
