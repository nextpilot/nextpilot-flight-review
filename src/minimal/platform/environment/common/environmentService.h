#pragma once

// VSCode `platform/environment/common/environmentService.ts`：EnvironmentService 实现（接口在 environment.h）。
#include "platform/environment/common/environment.h"

namespace nextpilot::plotscope::environment {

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
