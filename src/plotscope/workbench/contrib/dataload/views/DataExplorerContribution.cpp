#include "DataExplorerContribution.h"
#include "DataExplorerShared.h"
#include "DataExplorerTree.h"

#include "IDataEngineService.h"
#include "commands/DatasetCommands.h"

#include "platform/instantiation/common/instantiation.h"
#include "platform/commands/common/commands.h"
#include "platform/contextview/browser/contextView.h" // Extensions::ContextMenuService
#include "workbench/common/views.h"
#include "workbench/common/contributions.h"
#include "workbench/services/editor/common/editorService.h"

#include <QVector>
#include <memory>
#include <utility>

namespace nextpilot::plotscope::contrib::data {

using namespace explorer;

DataExplorerContribution::DataExplorerContribution(const ServicesAccessor &accessor)
{
    using namespace nextpilot::plotscope;
    m_declarations = &workbench::viewsRegistry();
    m_providers = accessor.get(workbench::Extensions::ViewProviderService);
    m_commands = accessor.get(workbench::Extensions::CommandService);
    m_editors = accessor.get(workbench::Extensions::EditorService);
    if (!m_providers || !m_editors)
    {
        rollback();
        return;
    }

    const auto doc = declaredViews();
    if (!m_declarations->validate(doc, QString::fromLatin1(kOwner)))
    {
        rollback();
        return;
    }
    m_declarations->declare(doc, QString::fromLatin1(kOwner));

    // 值捕获 m_editors / service：视图 widget 生命周期可能长于本贡献，lambda 不捕获 this。
    // service 经契约解析后传入 widget，widget 不读进程级全局函数。
    auto *editors = m_editors;
    auto *service = ::nextpilot::plotscope::dataengine::serviceFrom(accessor);
    auto *models = ::nextpilot::plotscope::dataengine::modelsFrom(accessor);
    auto *notify = notifierFrom(accessor);
    auto *fileDialogs = fileDialogsFrom(accessor);
    auto *contextMenu = accessor.get(workbench::Extensions::ContextMenuService);
    m_viewRegistration = m_providers->registerProvider(
        QString::fromLatin1(kViewId),
        [editors, service, models, notify, fileDialogs, contextMenu](workbench::Workbench &,
                                                                     commands::ICommandService &, QWidget *parent) {
            return createDataSourceTree(editors, service, models, notify, fileDialogs, contextMenu, parent);
        },
        QString::fromLatin1(kOwner));
    if (!m_viewRegistration)
    {
        rollback();
        return;
    }

    // 数据命令的注册与撤销收敛在 commands/DatasetCommands.cpp（命令层单一入口）。
    m_commandTokens = registerDataExplorerCommands(accessor, m_editors);
    m_registered = true;
}

DataExplorerContribution::~DataExplorerContribution() { unregister(); }

void DataExplorerContribution::dispose() { unregister(); }

void DataExplorerContribution::unregister()
{
    if (!m_registered)
        return;
    m_registered = false;
    // IDisposable 析构不触发撤销 lambda：逐个显式 dispose() 再清空（命令注册精确撤销）。
    for (const auto &token : m_commandTokens)
        if (token)
            token->dispose();
    m_commandTokens.clear();
    if (m_viewRegistration)
        m_viewRegistration->dispose();
    m_viewRegistration.reset();
    rollback();
}

void DataExplorerContribution::rollback()
{
    if (m_declarations)
        m_declarations->undeclare(QString::fromLatin1(kOwner));
    if (m_providers)
        m_providers->unregisterOwner(QString::fromLatin1(kOwner));
    m_declarations = nullptr;
    m_providers = nullptr;
}

} // namespace nextpilot::plotscope::contrib::data

namespace { // 全局：静态自注册 TU（对位 VSCode 模块副作用导入）

// 静态自注册 TU：对位 VSCode 模块副作用导入（noexcept + make_unique().release()）。
struct DataExplorerContributionRegistrar
{
    DataExplorerContributionRegistrar() noexcept
    {
        using namespace nextpilot::plotscope;
        workbench::registerWorkbenchContribution2(
            QStringLiteral("core.dataExplorer"),
            [](const instantiation::ServicesAccessor &a) {
                return std::make_unique<contrib::data::DataExplorerContribution>(a).release();
            },
            // 本贡献构造需 EditorService（build() 内才入 serviceCollection），
            // 对位基准 UI/editor 贡献的 BlockRestore（Ready，build 之后）。
            workbench::WorkbenchPhase::BlockRestore);
    }
};
[[maybe_unused]] const DataExplorerContributionRegistrar g_dataExplorerContributionRegistered;

} // namespace
