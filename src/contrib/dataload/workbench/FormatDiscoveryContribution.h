#pragma once

// 格式发现的装配点。
//
// 背景：`contributes.datatypes` 是宿主级的声明面，索引只有一份——`ExtensionService`
// 里的 `DatatypesRegistry`。但它的两个来源必须在这里合并：
//   1. 外部扩展：manifest 里写 `contributes.datatypes`，ExtensionService 登记时自动汇总；
//   2. 内置解析器：`PS_REGISTER_PARSER` 编译期自注册，没有 manifest，本贡献把它们的
//      运行期元数据投影成同样的声明（走 `declareDatatypes`，不伪装成扩展）。
// 合并完成后，把 `DatatypesRegistry` 适配成 `ParserCatalog::IFormatIndex` 装上，
// 业务侧（UI/命令）仍经 `ParserCatalog` 查询，但不再有第二张后缀表。
//
// 分层：`ps_context` 是 L1，不能 include minimal 的 `DatatypesRegistry`，故以窄接口隔离；
// 适配器与投影都放在 dataload（同时看得见两侧），壳与业务互不反向依赖。

#include "ParserCatalog.h"

#include "base/common/lifecycle.h"
#include "platform/instantiation/common/instantiation.h"
#include "workbench/common/contributions.h"
#include "workbench/services/extensions/common/extensionContributions.h"

#include <QList>
#include <memory>

namespace nextpilot::plotscope::workbench {
class DatatypesRegistry;
class IExtensionService;
} // namespace nextpilot::plotscope::workbench

namespace nextpilot::plotscope::contrib::data {

// 把内置解析器（`PS_REGISTER_PARSER` 元数据）投影成 `contributes.datatypes` 条目：
// id + 展示名（aliases）+ 后缀。首行嗅探能力位（can_sniff）是执行面能力，不进声明。
QList<nextpilot::plotscope::workbench::ILanguageContribution> parserProvidersAsDatatypes();

// 宿主 `DatatypesRegistry` → L1 窄接口的适配器。
class FormatIndexAdapter final : public context::ParserCatalog::IFormatIndex
{
public:
    explicit FormatIndexAdapter(const nextpilot::plotscope::workbench::DatatypesRegistry *catalog);

    QString idForSuffix(const QString &suffix) const override;
    QString idForPath(const QString &path) const override;
    QString idForFirstLine(const QByteArray &head) const override;
    QStringList ids() const override;
    QStringList suffixes() const override;
    QString displayName(const QString &id) const override;
    QStringList extensions(const QString &id) const override;

private:
    const nextpilot::plotscope::workbench::DatatypesRegistry *m_catalog = nullptr; // 借用，宿主持有
};

// 启动期装配：投影内置解析器声明 + 安装宿主索引。阶段 BlockRestore（Ready），
// 晚于 ExtensionService::initialize()，保证手工声明的扩展也已汇总完。
class FormatDiscoveryContribution final : public nextpilot::plotscope::workbench::IWorkbenchContribution,
                                          public nextpilot::plotscope::base::IDisposable
{
public:
    explicit FormatDiscoveryContribution(const nextpilot::plotscope::instantiation::ServicesAccessor &accessor);
    ~FormatDiscoveryContribution() override;

    void dispose() override;

private:
    nextpilot::plotscope::workbench::IExtensionService *m_extensions = nullptr;
    std::unique_ptr<FormatIndexAdapter> m_adapter;
    const context::ParserCatalog::IFormatIndex *m_previousIndex = nullptr;
};

} // namespace nextpilot::plotscope::contrib::data
