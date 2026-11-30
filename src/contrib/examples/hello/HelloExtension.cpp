#include "HelloExtension.h"

#include "Result.h"
#include "commands/ICommandService.h"
#include "IStatusbarService.h"
#include "workbench/common/include/WorkbenchServiceIds.h"

#include <QVariant>

namespace nextpilot::plotscope::contrib::examples {

using nextpilot::plotscope::commands::ICommandService;
using nextpilot::plotscope::foundation::Result;
using nextpilot::plotscope::workbench::IStatusbarService;

nextpilot::plotscope::workbench::ExtensionDescription HelloExtension::description()
{
    nextpilot::plotscope::workbench::ExtensionDescription description;
    description.identifier = QStringLiteral("example.hello");
    description.name = QStringLiteral("Hello");
    description.version = QStringLiteral("0.1.0");
    description.activationEvents = {QStringLiteral("onStartupFinished")};
    description.contributes.owner = description.identifier;
    return description;
}

nextpilot::plotscope::workbench::IWorkbenchContribution *HelloExtension::create() { return new HelloExtension(); }

void HelloExtension::initialize(nextpilot::plotscope::instantiation::InstantiationService &services)
{
    m_commands = services.accessor().get(nextpilot::plotscope::workbench::kCommandServiceId);
    m_statusbar = services.accessor().get(nextpilot::plotscope::workbench::kStatusbarServiceId);
    if (!m_commands)
        return;

    (void)m_commands->registerCommand(QStringLiteral("hello.say"), [this](const QVariantMap &) {
        if (m_statusbar)
            m_statusbar->flash(QStringLiteral("hello from extension"));
        return Result<QVariant>(QVariant(QStringLiteral("hello")));
    });
}

void HelloExtension::dispose()
{
    if (m_commands)
        m_commands->unregisterCommand(QStringLiteral("hello.say"));
    m_commands = nullptr;
    m_statusbar = nullptr;
}

} // namespace nextpilot::plotscope::contrib::examples
