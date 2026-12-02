#include "HelloExtension.h"

#include "base/common/Result.h"
#include "platform/commands/common/ICommandService.h"
#include "IStatusbarService.h"
#include "workbench/common/include/WorkbenchServiceIds.h"

#include <QDebug>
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

    // VSCode package.json 的 contributes.commands / menus.commandPalette：
    // 声明归 manifest，运行期只负责注册 handler。
    // 命令面板消费链路待壳侧补齐；当前样例的可验证路径是 invokeCommand("hello.say")。
    nextpilot::plotscope::workbench::ContributedCommand command;
    command.command = QStringLiteral("hello.say");
    command.title = QStringLiteral("Hello");
    command.category = QStringLiteral("Hello");
    description.contributes.commands.append(command);

    nextpilot::plotscope::workbench::CommandPaletteMenuItem paletteItem;
    paletteItem.command = command.command;
    paletteItem.group = QStringLiteral("hello@1");
    description.contributes.commandPalette.append(paletteItem);
    return description;
}

nextpilot::plotscope::workbench::IWorkbenchContribution *HelloExtension::create() { return new HelloExtension(); }

void HelloExtension::initialize(nextpilot::plotscope::instantiation::InstantiationService &services)
{
    m_commands = services.accessor().get(nextpilot::plotscope::workbench::kCommandServiceId);
    m_statusbar = services.accessor().get(nextpilot::plotscope::workbench::kStatusbarServiceId);
    if (!m_commands)
        return;

    if (!m_commands->registerCommand(QStringLiteral("hello.say"), [this](const QVariantMap &) {
            if (m_statusbar)
                m_statusbar->flash(QStringLiteral("hello from extension"));
            return Result<QVariant>(QVariant(QStringLiteral("hello")));
        }))
        qWarning() << "[HelloExtension] registerCommand failed: hello.say";
}

void HelloExtension::dispose()
{
    if (m_commands)
        m_commands->unregisterCommand(QStringLiteral("hello.say"));
    m_commands = nullptr;
    m_statusbar = nullptr;
}

} // namespace nextpilot::plotscope::contrib::examples
