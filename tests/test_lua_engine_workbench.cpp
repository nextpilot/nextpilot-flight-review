// LuaEngine 在 Workbench Contribution 目标里的独立验收：commands 通道 + 沙箱白名单。
#include "LuaEngine.h"
#include "LuaEditorProvider.h"
#include "platform/commands/common/ICommandService.h"

#include <QApplication>
#include <QTemporaryDir>
#include <QVariant>
#include <QVariantMap>

#include <cstdio>
#include <cstdlib>

#define CHECK(cond)                                                                                                    \
    do                                                                                                                 \
    {                                                                                                                  \
        if (!(cond))                                                                                                   \
        {                                                                                                              \
            std::fprintf(stderr, "[FAIL] %s:%d  %s\n", __FILE__, __LINE__, #cond);                                     \
            std::exit(1);                                                                                              \
        }                                                                                                              \
    } while (0)

namespace {

using nextpilot::plotscope::commands::ICommandService;
using nextpilot::plotscope::foundation::Result;

class FakeCommandService final : public ICommandService
{
public:
    bool registerCommand(const QString &, nextpilot::plotscope::commands::CommandHandler) override { return true; }
    bool unregisterCommand(const QString &) override { return true; }
    Result<QVariant> executeCommand(const QString &id, const QVariantMap &args) override
    {
        if (id == QStringLiteral("test.echo"))
            return QVariant(args);
        return nextpilot::plotscope::foundation::fail(QStringLiteral("eunsupported"), QStringLiteral("no command"));
    }
    bool addCommandMetadata(const nextpilot::plotscope::commands::CommandMetadata &) override { return true; }
    int removeCommandMetadata(const QString &) override { return 0; }
    const nextpilot::plotscope::commands::CommandMetadata *getCommandMetadata(const QString &) const override
    {
        return nullptr;
    }
    QList<nextpilot::plotscope::commands::CommandMetadata> commandMetadata() const override { return {}; }
};

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    FakeCommandService commands;
    nextpilot::plotscope::script::LuaEngine engine(commands);

    CHECK(engine.runString(QStringLiteral("local r = app.call('test.echo', {x = 1}); assert(r.x == 1)").toUtf8()));
    CHECK(engine.runString(QStringLiteral("assert(string.format('%d', 3) == '3')").toUtf8()));
    CHECK(engine.runString(QStringLiteral("assert(table.concat({'a','b'}, '-') == 'a-b')").toUtf8()));
    CHECK(engine.runString(QStringLiteral("assert(math.floor(2.9) == 2)").toUtf8()));

    CHECK(!engine.runString(QStringLiteral("io.open('/tmp/ps-lua-sandbox')").toUtf8()));
    CHECK(!engine.runString(QStringLiteral("os.execute('true')").toUtf8()));
    CHECK(!engine.runString(QStringLiteral("loadfile('/tmp/ps-lua-sandbox')").toUtf8()));
    CHECK(!engine.runString(QStringLiteral("package.loaded").toUtf8()));
    CHECK(!engine.runString(QStringLiteral("debug.traceback()").toUtf8()));
    CHECK(!engine.runString(QStringLiteral("coroutine.create(function() end)").toUtf8()));

    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("smoke.lua"));
    {
        QFile f(path);
        CHECK(f.open(QIODevice::WriteOnly | QIODevice::Text));
        f.write("print('smoke')\n");
    }
    nextpilot::plotscope::workbench::ResourceRef ref{path, QStringLiteral("text/x-lua"), QStringLiteral("smoke.lua")};
    nextpilot::plotscope::script::LuaEditorProvider provider(commands);
    CHECK(provider.canOpen(ref));
    QWidget *editor = provider.createEditor(ref, nullptr);
    CHECK(editor != nullptr);

    std::fprintf(stdout, "[ok] LuaEngine commands 通道、沙箱白名单与 .lua editor provider\n");
    return 0;
}
