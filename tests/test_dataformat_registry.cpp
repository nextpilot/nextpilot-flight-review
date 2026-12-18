#include "DataFormatRegistry.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QStringList>

#include "doctest_compat.h"

/*
 * DataFormatRegistry 验收（数据格式身份表，对位基准 LanguagesRegistry）：
 *   - 声明 → 后缀/路径/首行三条查询都命中；后缀带点/不带点、大小写不敏感
 *   - 同 id 多次声明**合并**（后缀累加），不后声明覆盖 —— 对位基准 _mergeLanguage
 *   - 缺 id 的声明被拒收，并给出原因
 *   - 按声明者整批撤（undeclare）后，表里不再有该格式
 *   - displayName 未声明时回落 aliases[0]，再回落 id
 *
 * 表是进程单例，每个用例用独立的 owner（"ut:xxx"）登记，结束时 undeclare 清干净。
 */

using nextpilot::plotscope::dataengine::DataFormatRegistry;

namespace {

QJsonObject formatDecl(const QString &id, const QStringList &extensions, const QString &firstLine = QString())
{
    QJsonObject decl;
    decl.insert(QStringLiteral("id"), id);
    if (!extensions.isEmpty())
    {
        QJsonArray array;
        for (const QString &extension : extensions)
            array.append(extension);
        decl.insert(QStringLiteral("extensions"), array);
    }
    if (!firstLine.isEmpty())
        decl.insert(QStringLiteral("firstLine"), firstLine);
    return decl;
}

} // namespace

TEST_CASE("dataformat: 声明后后缀/路径查询命中，大小写与点号归一")
{
    DataFormatRegistry &registry = DataFormatRegistry::instance();
    const QString owner = QStringLiteral("ut:csv");

    QStringList issues;
    CHECK(registry.declare(owner, formatDecl(QStringLiteral("csv"), {QStringLiteral(".csv")}), &issues));
    CHECK(issues.isEmpty());

    CHECK(registry.formatForSuffix(QStringLiteral(".csv")) == QStringLiteral("csv"));
    CHECK(registry.formatForSuffix(QStringLiteral("CSV")) == QStringLiteral("csv"));
    CHECK(registry.formatForPath(QStringLiteral("/tmp/run.csv")) == QStringLiteral("csv"));
    CHECK(registry.formatForPath(QStringLiteral("/tmp/run.unknown")) == QString());
    CHECK(registry.formats().contains(QStringLiteral("csv")));
    CHECK(registry.suffixes().contains(QStringLiteral(".csv")));

    registry.undeclare(owner);
    CHECK(registry.formatForSuffix(QStringLiteral(".csv")) == QString());
}

TEST_CASE("dataformat: 同 id 多次声明合并后缀，不清空已有声明")
{
    DataFormatRegistry &registry = DataFormatRegistry::instance();
    const QString first = QStringLiteral("ut:merge-a");
    const QString second = QStringLiteral("ut:merge-b");

    CHECK(registry.declare(first, formatDecl(QStringLiteral("utmerged"), {QStringLiteral(".m1")})));
    CHECK(registry.declare(second, formatDecl(QStringLiteral("utmerged"), {QStringLiteral(".m2")})));

    const auto *entry = registry.entry(QStringLiteral("utmerged"));
    REQUIRE(entry != nullptr);
    CHECK(entry->extensions.contains(QStringLiteral(".m1")));
    CHECK(entry->extensions.contains(QStringLiteral(".m2")));
    CHECK(registry.formatForSuffix(QStringLiteral(".m2")) == QStringLiteral("utmerged"));

    registry.undeclare(first);
    registry.undeclare(second);
    CHECK(registry.entry(QStringLiteral("utmerged")) == nullptr);
}

TEST_CASE("dataformat: 缺 id 的声明被拒收并给出原因")
{
    DataFormatRegistry &registry = DataFormatRegistry::instance();
    QStringList issues;
    QJsonObject decl;
    decl.insert(QStringLiteral("extensions"), QJsonArray{QStringLiteral(".noid")});

    CHECK_FALSE(registry.declare(QStringLiteral("ut:noid"), decl, &issues));
    CHECK_FALSE(issues.isEmpty());
    CHECK(registry.formatForSuffix(QStringLiteral(".noid")) == QString());
}

TEST_CASE("dataformat: 首行嗅探按声明顺序匹配，displayName 回落 aliases")
{
    DataFormatRegistry &registry = DataFormatRegistry::instance();
    const QString owner = QStringLiteral("ut:sniff");

    QJsonObject decl = formatDecl(QStringLiteral("utsniff"), {}, QStringLiteral("###PSRAW"));
    decl.insert(QStringLiteral("aliases"), QJsonArray{QStringLiteral("Raw Text")});
    CHECK(registry.declare(owner, decl));

    CHECK(registry.sniffFormat(QByteArray("###PSRAW\n1,2,3")) == QStringLiteral("utsniff"));
    CHECK(registry.sniffFormat(QByteArray("plain header")).isEmpty());

    const auto *entry = registry.entry(QStringLiteral("utsniff"));
    REQUIRE(entry != nullptr);
    CHECK(entry->displayName == QStringLiteral("Raw Text"));

    registry.undeclare(owner);
    CHECK(registry.entry(QStringLiteral("utsniff")) == nullptr);
}
