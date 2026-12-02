#include "ScriptingContribution.h"

#include "LuaEditorProvider.h"
#include "platform/commands/common/ICommandService.h"
#include "workbench/common/contributions/ContributionParser.h"
#include "workbench/common/contributions/WorkbenchContributionsRegistry.h"
#include "workbench/common/include/WorkbenchServiceIds.h"
#include "workbench/common/views/ViewRegistry.h"

#include <QDebug>

namespace nextpilot::plotscope::script {

namespace {
constexpr const char *kScriptingOwner = "core.scripting";
constexpr const char *kLuaViewType = "script.lua";
} // namespace

ScriptingContribution::ScriptingContribution() = default;
ScriptingContribution::~ScriptingContribution() { dispose(); }

void ScriptingContribution::initialize(nextpilot::plotscope::instantiation::InstantiationService &services)
{
    auto *commands = services.accessor().get(nextpilot::plotscope::workbench::kCommandServiceId);
    m_registry = services.accessor().get(nextpilot::plotscope::workbench::kViewRegistryServiceId);
    if (!commands || !m_registry)
        return;

    nextpilot::plotscope::workbench::ContributesDoc doc;
    nextpilot::plotscope::workbench::ContributedCustomEditor editor;
    editor.viewType = QString::fromLatin1(kLuaViewType);
    editor.displayName = QStringLiteral("Lua Script");
    nextpilot::plotscope::workbench::ContributedEditorSelector selector;
    selector.filenamePattern = QStringLiteral("*.lua");
    editor.selector.append(selector);
    editor.priority = 10;
    doc.customEditors.append(editor);
    if (!m_registry->declare(doc, QString::fromLatin1(kScriptingOwner)))
        qWarning() << "[ScriptingContribution] customEditor 声明失败";

    m_provider = std::make_unique<LuaEditorProvider>(*commands);
    m_registration = m_registry->registerEditorProvider(QString::fromLatin1(kLuaViewType), m_provider.get(),
                                                        QString::fromLatin1(kScriptingOwner));
}

void ScriptingContribution::dispose()
{
    m_registration.reset();
    m_provider.reset();
    if (m_registry)
        m_registry->undeclare(QString::fromLatin1(kScriptingOwner));
}

} // namespace nextpilot::plotscope::script

namespace {

const bool g_scriptingContributionRegistered = []() {
    using namespace nextpilot::plotscope;
    workbench::registerWorkbenchContribution2(QStringLiteral("core.scripting"),
                                              instantiation::SyncDescriptor<workbench::IWorkbenchContribution>(
                                                  []() { return new script::ScriptingContribution(); }),
                                              workbench::LifecyclePhase::Starting);
    return true;
}();

} // namespace
