// W53 组1-B：设置搜索语法解析契约验收（对位 VSCode settingsTreeModels.ts parseQuery）。
// 纯逻辑 header-only，自检式 doctest，headless 可跑。
#include "workbench/contrib/preferences/browser/settingsSearchQuery.h"

#include <QString>

#include "doctest_compat.h"

using namespace nextpilot::plotscope::workbench::settings;

TEST_CASE("settings.search.freeText")
{
    const auto q = parseSettingsQuery(QStringLiteral("font size"));
    CHECK(q.query == QStringLiteral("font size"));
    CHECK(q.modified == false);
    CHECK(q.idFilters.isEmpty());
}

TEST_CASE("settings.search.quotedPhrase")
{
    // 对位 @id:"foo bar"：引号内允许空格，作为单个 id 过滤值。
    const auto q = parseSettingsQuery(QStringLiteral("@id:\"foo bar\""));
    REQUIRE(q.idFilters.size() == 1);
    CHECK(q.idFilters.first() == QStringLiteral("foo bar"));
    CHECK(q.query.isEmpty());
}

TEST_CASE("settings.search.allPrefixes")
{
    const auto q = parseSettingsQuery(
        QStringLiteral("@modified @tag:editor @ext:myext @feature:chat @id:editor.font @lang:python hello"));
    CHECK(q.modified);
    REQUIRE(q.tags.size() == 1);
    CHECK(q.tags.first() == QStringLiteral("editor"));
    REQUIRE(q.extensionFilters.size() == 1);
    CHECK(q.extensionFilters.first() == QStringLiteral("myext"));
    REQUIRE(q.featureFilters.size() == 1);
    CHECK(q.featureFilters.first() == QStringLiteral("chat"));
    REQUIRE(q.idFilters.size() == 1);
    CHECK(q.idFilters.first() == QStringLiteral("editor.font"));
    CHECK(q.languageFilter == QStringLiteral("python"));
    CHECK(q.query == QStringLiteral("hello"));
}

TEST_CASE("settings.search.commaSeparatedTags")
{
    // 对位 getTagsForType 的 split(',').map(trim)：@id:a,b,c → 多个过滤值。
    // 注意基准正则 [^"]\S* 遇空白截断，逗号后的空格不属于该前缀值。
    const auto q = parseSettingsQuery(QStringLiteral("@id:editor.font,editor.tabSize,workbench.color"));
    REQUIRE(q.idFilters.size() == 3);
    CHECK(q.idFilters.at(0) == QStringLiteral("editor.font"));
    CHECK(q.idFilters.at(1) == QStringLiteral("editor.tabSize"));
    CHECK(q.idFilters.at(2) == QStringLiteral("workbench.color"));
}

TEST_CASE("settings.search.prefixMustAtBoundary")
{
    // 对位 /(^|\s)@id:/：前缀必须在串首或空白后，嵌在词中不识别。
    const auto q = parseSettingsQuery(QStringLiteral("foo@id:bar"));
    CHECK(q.idFilters.isEmpty());
    CHECK(q.query == QStringLiteral("foo@id:bar"));
}

TEST_CASE("settings.search.langFirstOnly")
{
    // 对位基准 languageFilter 只取第一个语言。
    const auto q = parseSettingsQuery(QStringLiteral("@lang:python,@lang:lua"));
    CHECK(q.languageFilter == QStringLiteral("python"));
    CHECK(q.query.isEmpty());
}

TEST_CASE("settings.search.unclosedQuote")
{
    // 无闭合引号：取到串尾，不崩溃（对位基准容错）。
    const auto q = parseSettingsQuery(QStringLiteral("@tag:\"open"));
    REQUIRE(q.tags.size() == 1);
    CHECK(q.tags.first() == QStringLiteral("open"));
}
