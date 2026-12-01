#pragma once

#include "IEnvironmentService.h"

#include <QString>

namespace nextpilot::plotscope::environment {

// 由注入值构造的环境面。目录一律按给定值保存（不去改磁盘、不读环境变量），
// 调用方（组合根）负责传入 ProductConfiguration / 运行参数的实际值。
class EnvironmentService final : public IEnvironmentService
{
public:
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
