#include "ProtocolEditorContribution.h"

#include "ProtocolEditorProvider.h"
#include "platform/theme/common/themeService.h"
#include "workbench/common/contributions.h"
#include "workbench/services/editor/browser/editorResolverService.h"

#include <QDebug>
#include <memory>

namespace nextpilot::plotscope::protocol {

namespace {
constexpr const char *kOwner = "core.protocol";
constexpr const char *kViewType = "workbench.editor.protocol";
constexpr const char *kFilenamePattern = "*.psproto";
} // namespace

ProtocolEditorContribution::ProtocolEditorContribution(
    const nextpilot::plotscope::instantiation::ServicesAccessor &accessor)
{
    using namespace nextpilot::plotscope;
    m_registry = accessor.get(workbench::Extensions::EditorResolverService);
    auto *theme = accessor.get(workbench::Extensions::ThemeService);
    if (!m_registry)
        return;

    workbench::IWebviewEditor editor;
    editor.viewType = QString::fromLatin1(kViewType);
    editor.displayName = QStringLiteral("Protocol");
    editor.owner = QString::fromLatin1(kOwner);
    workbench::ContributedEditorSelector selector;
    selector.filenamePattern = QString::fromLatin1(kFilenamePattern);
    editor.selector.append(selector);
    editor.priority = workbench::EditorPriority::Default;

    m_provider = std::make_unique<ProtocolEditorProvider>(theme);
    m_registration = m_registry->registerEditor(editor, m_provider.get());
}

void ProtocolEditorContribution::dispose()
{
    if (m_registration)
        m_registration->dispose();
    m_registration.reset();
    m_provider.reset();
}

} // namespace nextpilot::plotscope::protocol

namespace {

const bool g_protocolPageContributionRegistered = []() {
    using namespace nextpilot::plotscope;
    workbench::registerWorkbenchContribution2(
        QStringLiteral("core.protocol"),
        [](const instantiation::ServicesAccessor &a) {
            return std::make_unique<protocol::ProtocolEditorContribution>(a).release();
        },
        workbench::WorkbenchPhase::BlockStartup);
    return true;
}();

} // namespace
