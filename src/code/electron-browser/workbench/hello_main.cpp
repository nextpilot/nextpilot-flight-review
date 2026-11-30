// plotscope-hello —— minimal 可扩展闭环的最小产品入口。
//
// 组合根在 minimal 内部：产品入口只给产品身份、登记 hello 内置扩展，然后 startup。
// 扩展代码在 src/contrib/examples/hello，不进 minimal 本身；plotscope-minimal 仍是零扩展空壳。

#include "Workbench.h"
#include "WorkbenchStarter.h"
#include "ProductConfiguration.h"
#include "HelloExtension.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QTimer>

#include <cstdio>

namespace {

nextpilot::plotscope::product::ProductConfiguration helloProductConfiguration()
{
    using nextpilot::plotscope::product::ProductConfiguration;
    ProductConfiguration spec;
    spec.id = QStringLiteral("plotscope-hello");
    spec.displayName = QStringLiteral("PlotScope Hello");
    spec.version = QStringLiteral("0.1.0");
    return spec;
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    const nextpilot::plotscope::product::ProductConfiguration spec = helloProductConfiguration();
    QApplication::setApplicationName(spec.id);
    QApplication::setApplicationVersion(spec.version);

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption smokeOpt(QStringLiteral("smoke"), QStringLiteral("启动后执行 hello.say 并退出"));
    parser.addOption(smokeOpt);
    parser.process(app);

    // 组合根在 minimal 内部：产品入口只给身份和扩展清单，不持有服务容器。
    nextpilot::plotscope::workbench::WorkbenchStarter starter(spec, QString());
    const bool registered =
        starter.registerExtension(nextpilot::plotscope::contrib::examples::HelloExtension::description(),
                                  nextpilot::plotscope::contrib::examples::HelloExtension::create);
    if (!registered)
    {
        std::fprintf(stderr, "[hello] 扩展登记失败\n");
        return 1;
    }
    starter.startup();
    auto *window = starter.workbench();

    if (parser.isSet(smokeOpt))
    {
        QString error;
        const bool ok = window->invokeCommand(QStringLiteral("hello.say"), &error);
        if (!ok)
        {
            std::fprintf(stderr, "[hello-smoke] hello.say 失败: %s\n", qPrintable(error));
            return 1;
        }
        std::printf("[hello-smoke] hello.say ok\n");
        window->showCommandPalette();
        if (!window->commandPalette()->visibleIds().contains(QStringLiteral("hello.say")))
        {
            std::fprintf(stderr, "[hello-smoke] commandPalette 未消费 hello.say\n");
            return 1;
        }
        std::printf("[hello-smoke] commandPalette ok\n");
        return 0;
    }

    window->show();
    return app.exec();
}
