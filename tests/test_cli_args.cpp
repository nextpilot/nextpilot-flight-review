// CLI 产品适配层单测：shouldSpawnCliProcess 判据逐字对位 VSCode cli.ts:33-42。
// 对位基线：VSCode 1.148.0 (661626d0) src/vs/code/node/cli.ts
#include "cliArgs.h"

#include "platform/environment/common/argv.h"

#include <doctest/doctest.h>

namespace nextpilot::plotscope::code::cli {
namespace {

using environment::NativeParsedArgs;

// 每个判据字段单独置真，断言 shouldSpawnCliProcess 返回 true；全空返回 false。
// 逐字覆盖基准 8 字段：install-source / list-extensions / install-extension /
// uninstall-extension / update-extensions / locate-extension / add-mcp / telemetry。
TEST_CASE("cli.args: shouldSpawnCliProcess 无判据字段命中时返回 false")
{
    const NativeParsedArgs args;
    CHECK_FALSE(shouldSpawnCliProcess(args));
}

TEST_CASE("cli.args: shouldSpawnCliProcess 八字段判据逐字对位")
{
    {
        NativeParsedArgs a;
        a.install_source = QStringLiteral("ms-vscode");
        CHECK(shouldSpawnCliProcess(a));
    }
    {
        NativeParsedArgs a;
        a.list_extensions = true;
        CHECK(shouldSpawnCliProcess(a));
    }
    {
        NativeParsedArgs a;
        a.install_extension = {QStringLiteral("some.ext")};
        CHECK(shouldSpawnCliProcess(a));
    }
    {
        NativeParsedArgs a;
        a.uninstall_extension = {QStringLiteral("some.ext")};
        CHECK(shouldSpawnCliProcess(a));
    }
    {
        NativeParsedArgs a;
        a.update_extensions = true;
        CHECK(shouldSpawnCliProcess(a));
    }
    {
        NativeParsedArgs a;
        a.locate_extension = {QStringLiteral("some.ext")};
        CHECK(shouldSpawnCliProcess(a));
    }
    {
        NativeParsedArgs a;
        a.add_mcp = {QStringLiteral("{}")};
        CHECK(shouldSpawnCliProcess(a));
    }
    {
        NativeParsedArgs a;
        a.telemetry = true;
        CHECK(shouldSpawnCliProcess(a));
    }
}

} // namespace
} // namespace nextpilot::plotscope::code::cli
