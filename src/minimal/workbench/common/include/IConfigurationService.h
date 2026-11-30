#pragma once

// 配置读回与分层合并——VSCode 对位
// `vs/platform/configuration/common/configuration.ts` 的 IConfigurationService。
//
// 职责边界：
//   - 声明面（contributes.configuration，第 1 笔进 ExtensionRegistry）与持久化
//     （ConfigurationService，app 唯一出口）之间的唯一合并 / 复位 / 诊断出口。
//   - 分层合并按既有 ConfigurationScope 三层：user(App) ← workspace ← document，
//     即 document 覆盖 workspace 覆盖 user 覆盖声明默认值。
//   - 持久化只走 ConfigurationService（键 = 声明里的键原文，按 scope 分层），不造第二套
//     存储；Settings editor 写的就是消费方读的键（无 config/ 影子命名空间）。
//   - 旧值迁移：历史 "config/<键>" 位置的值在装配时一次性补位到键原文（旧值保留）。
//   - owner unmount：其属性从目录消失；旧命名空间里的残留值保留但不生效 + 诊断
//     （不删用户数据）。
//   - minimal 实现：workbench/contrib/settings/browser/MinimalConfigurationService；
//     完整产品接业务声明时在同一接口上扩展，不再恢复 assembly 适配层。

#include "workbench/common/contributions/ContributionParser.h" // ConfigurationSpec（纯数据）

#include <QJsonValue>
#include <QList>
#include <QString>

namespace nextpilot::plotscope::workbench {

// 单层来源（inspect 用）：value 为 Undefined 表示该层未显式设置。
struct ConfigurationLayer
{
    QJsonValue value;
    bool set = false;
};

// 键的全景视图：每层来源 + 声明默认值 + 合并结果 + 声明者。
struct ConfigurationInspect
{
    QString key;
    bool declared = false;        // 是否仍在某 owner 的 configuration 声明中
    QString declaredOwner;        // 声明者（未声明为空串）
    QString scope;                // 声明的 VSCode ConfigurationScope（决定哪些层参与合并）
    ConfigurationLayer user;      // ConfigurationScope::Application
    ConfigurationLayer workspace; // ConfigurationScope::Workspace
    ConfigurationLayer document;  // ConfigurationScope::Resource
    QJsonValue defaultValue;      // 声明默认值（未声明 = Undefined）
    QJsonValue effective;         // scope 允许的最外层 ← … ← user ← default
};

class IConfigurationService
{
public:
    virtual ~IConfigurationService() = default;

    // 设置目录（声明面读回，跨 owner；目录排序 (order, title) 归工作台/渲染层）。
    virtual QList<nextpilot::plotscope::workbench::ConfigurationSpec> configurations() const = 0;

    // 分层写入：value 为 Undefined 即清除该层覆盖。只落 ConfigurationService，别无出口；
    // 未声明键允许写入（残留值保留但不生效 + 诊断）。
    virtual void setUserValue(const QString &key, const QJsonValue &value) = 0;
    virtual void setWorkspaceValue(const QString &key, const QJsonValue &value) = 0;
    virtual void setDocumentValue(const QString &key, const QJsonValue &value) = 0;

    // 合并读：document ← workspace ← user ← 声明默认值；未声明且无残留 → Undefined。
    virtual QJsonValue effectiveValue(const QString &key) const = 0;

    // 每层来源全景（设置页"哪层覆盖了谁"的数据源）。
    virtual ConfigurationInspect inspect(const QString &key) const = 0;

    // 单键复位：清 user/workspace/document 三层覆盖（默认值是声明数据，不可写）。
    virtual void reset(const QString &key) = 0;

    // 诊断：旧 config/ 命名空间里仍有不在任何声明中的值 →
    // 「残留值保留但不生效」。纯状态推导（读时算），不依赖卸载时序。
    struct Diagnostic
    {
        QString key;
        QString message;
    };
    virtual QList<Diagnostic> diagnostics() const = 0;
};

} // namespace nextpilot::plotscope::workbench
