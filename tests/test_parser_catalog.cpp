#include "ParserCatalog.h"

#include "dataengine/common/format/DataFormatRegistry.h"

#include <QJsonObject>
#include <QStringList>

#include "doctest_compat.h"

/*
 * ParserCatalog 验收（门面，被 modules 与 CLI 共用）：
 *   - 后缀 → 格式 id 全部落数据引擎的 `DataFormatRegistry`（唯一真相），
 *     未登记返回空串（不猜默认格式）
 *   - 后缀大小写不敏感；路径无后缀返回空串
 *   - suffixes()/patterns() 同源：pattern 恰为 "*" + 后缀，且无重复
 *   - 内置格式由各解析器 TU 在模块顶层直接声明（对位基准
 *     `ModesRegistry.registerLanguage` 的调用形态），门面只读不建表
 *   - 外置声明（manifest 的 `contributes.datatypes`）与内置声明同表合并，
 *     按声明者整批撤后门面立即看不到
 */

namespace ParserCatalog = nextpilot::plotscope::context::ParserCatalog;
using DataFormatRegistry = nextpilot::plotscope::dataengine::DataFormatRegistry;

namespace {

QStringList extensionsOf(const char *raw)
{
    if (!raw || !*raw)
        return {};
    QStringList out;
    for (const QString &piece : QString::fromUtf8(raw).split(QLatin1Char(','), Qt::SkipEmptyParts))
    {
        const QString ext = piece.trimmed().toLower();
        if (!ext.isEmpty())
            out << (ext.startsWith(QLatin1Char('.')) ? ext : QLatin1Char('.') + ext);
    }
    return out;
}

} // namespace

TEST_CASE("test parser catalog")
{
    // 内置解析器 TU 的静态注册已把格式身份声明进数据引擎（进程启动期一次）。
    OK(!ParserCatalog::suffixes().isEmpty(), "内置解析器已声明格式身份");
    OK(!ParserCatalog::formatForSuffix(QStringLiteral(".csv")).isEmpty(), "内置格式能按后缀命中");

    // 已登记后缀必须能映射到非空 id；大小写不敏感。
    const QStringList suffixes = ParserCatalog::suffixes();
    for (const QString &ext : suffixes)
    {
        OK(ext.startsWith(QLatin1Char('.')), "后缀带前导点");
        OK(!ParserCatalog::formatForSuffix(ext).isEmpty(), "已登记后缀映射到格式 id");
        OK(ParserCatalog::formatForSuffix(ext.toUpper()) == ParserCatalog::formatForSuffix(ext), "后缀大小写不敏感");
    }

    // 未登记后缀 / 无后缀路径一律空串，不回退默认格式。
    OK(ParserCatalog::formatForSuffix(QStringLiteral(".foo")).isEmpty(), "未登记后缀返回空串");
    OK(ParserCatalog::formatForPath(QStringLiteral("/tmp/junk.foo")).isEmpty(), "未登记扩展名的路径返回空串");
    OK(ParserCatalog::formatForPath(QStringLiteral("/tmp/noext")).isEmpty(), "无扩展名的路径返回空串");

    // 路径查询与后缀查询必须同源（带点、小写、取最后一段）。
    OK(ParserCatalog::formatForPath(QStringLiteral("/tmp/a.CSV")) ==
           ParserCatalog::formatForSuffix(QStringLiteral(".csv")),
       "路径查询按最后一段后缀、大小写不敏感");
    // 契约：前导点可省，与带点写法等价。
    OK(ParserCatalog::formatForSuffix(QStringLiteral("csv")) == ParserCatalog::formatForSuffix(QStringLiteral(".csv")),
       "无前导点后缀与带点后缀等价");

    // patterns 恰为 "*" + suffixes，顺序一致且无重复。
    const QStringList patterns = ParserCatalog::patterns();
    OK(patterns.size() == suffixes.size(), "pattern 与后缀一一对应");
    for (int i = 0; i < patterns.size(); ++i)
        OK(patterns.at(i) == QStringLiteral("*") + suffixes.at(i), "pattern 由后缀派生");
    QStringList dedup = suffixes;
    dedup.removeDuplicates();
    OK(dedup.size() == suffixes.size(), "后缀无重复");

    // 展示名 / 后缀读回，与声明同源。
    const QStringList ids = ParserCatalog::ids();
    OK(!ids.isEmpty(), "至少登记一个格式 id");
    for (const QString &id : ids)
    {
        const auto *entry = DataFormatRegistry::instance().entry(id);
        OK(entry != nullptr, "门面报出的 id 在声明表里有条目");
        OK(ParserCatalog::displayNameOf(id) == entry->displayName, "展示名与声明一致");
        OK(ParserCatalog::extensionsOf(id) == entry->extensions, "后缀读回与声明一致");
    }

    // 外置声明与内置声明同表：登记后可查，按声明者整批撤后消失。
    const QString owner = QStringLiteral("test-ext");
    QJsonObject declaration;
    declaration.insert(QStringLiteral("id"), QStringLiteral("catalogProbe"));
    declaration.insert(QStringLiteral("displayName"), QStringLiteral("Catalog Probe"));
    declaration.insert(QStringLiteral("extensions"), QStringLiteral(".zzprobe"));
    OK(DataFormatRegistry::instance().declare(owner, declaration), "外置格式声明被接受");
    OK(ParserCatalog::formatForSuffix(QStringLiteral(".zzprobe")) == QStringLiteral("catalogProbe"),
       "外置声明的后缀门面可见");
    OK(ParserCatalog::displayNameOf(QStringLiteral("catalogProbe")) == QStringLiteral("Catalog Probe"),
       "外置声明的展示名门面可见");
    OK(DataFormatRegistry::instance().entry(QStringLiteral("catalogProbe")) != nullptr, "外置条目在声明表里");
    DataFormatRegistry::instance().undeclare(owner);
    OK(ParserCatalog::formatForSuffix(QStringLiteral(".zzprobe")).isEmpty(), "撤销后后缀不再命中");
    OK(DataFormatRegistry::instance().entry(QStringLiteral("catalogProbe")) == nullptr, "撤销后条目消失");
    // 内置项不受外置撤销影响。
    OK(!ParserCatalog::formatForSuffix(QStringLiteral(".csv")).isEmpty(), "撤销外置项不影响内置格式");
}
