#include "plotscope/base/common/result.h"
#include "HelloExtension.h"

#include "base/common/errors.h"
#include "platform/commands/common/commands.h"
#include "workbench/services/statusbar/browser/statusbar.h"

#include <QDebug>
#include <QVariant>

namespace nextpilot::plotscope::contrib::examples {

using nextpilot::plotscope::commands::ICommandService;
using nextpilot::plotscope::contrib::Result;
using nextpilot::plotscope::workbench::IStatusbarService;

nextpilot::plotscope::workbench::IExtensionDescription HelloExtension::description()
{
    nextpilot::plotscope::workbench::IExtensionDescription description;
    description.identifier = QStringLiteral("example.hello");
    description.name = QStringLiteral("Hello");
    description.version = QStringLiteral("0.1.0");
    description.activationEvents = {QStringLiteral("onStartupFinished")};
    description.contributes.owner = description.identifier;

    // VSCode package.json 的 contributes.commands / menus.commandPalette：
    // 声明归 manifest，运行期只负责注册 handler。
    // 命令面板消费链路待壳侧补齐；当前样例的可验证路径是 invokeCommand("hello.say")。
    nextpilot::plotscope::workbench::ICommand command;
    command.command = QStringLiteral("hello.say");
    command.title = QStringLiteral("Hello");
    command.category = QStringLiteral("Hello");
    description.contributes.commands.append(command);

    nextpilot::plotscope::workbench::IMenu paletteItem;
    paletteItem.place = QStringLiteral("commandPalette");
    paletteItem.command = command.command;
    paletteItem.group = QStringLiteral("hello@1");
    description.contributes.menuItems.append(paletteItem);
    return description;
}

nextpilot::plotscope::workbench::IWorkbenchContribution *
HelloExtension::create(const nextpilot::plotscope::instantiation::ServicesAccessor &accessor)
{
    return new HelloExtension(accessor);
}

HelloExtension::HelloExtension(const nextpilot::plotscope::instantiation::ServicesAccessor &accessor)
{
    // ctor 经 ServicesAccessor 取依赖并完成装配（原 initialize 逻辑并入构造）。
    auto *commands = accessor.get(nextpilot::plotscope::workbench::Extensions::CommandService);
    if (!commands)
        return;

    // 对位 VSCode `ICommandHandler`：handler 首参 ServicesAccessor，执行时现取服务，
    // 不捕获构造期的对象指针。registerCommand 返回 disposable，dispose 时撤销本次注册。
    m_commandRegistration = nextpilot::plotscope::commands::commandsRegistry().registerCommand(
        QStringLiteral("hello.say"),
        [](const nextpilot::plotscope::instantiation::ServicesAccessor &accessor, const QVariantMap &) {
            if (auto *statusbar = accessor.get(nextpilot::plotscope::workbench::Extensions::StatusbarService))
                statusbar->flash(QStringLiteral("hello from extension"));
            return QVariant(QStringLiteral("hello"));
        });
}

void HelloExtension::dispose()
{
    if (m_commandRegistration)
        m_commandRegistration->dispose();
}

} // namespace nextpilot::plotscope::contrib::examples
