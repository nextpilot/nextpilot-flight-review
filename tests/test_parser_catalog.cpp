#include "ParserCatalog.h"

#include "ParserProviders.h"

#include <QFileInfo>
#include <QStringList>

#include "doctest_compat.h"

/*
 * ParserCatalog 验收（门面，被 modules 与 CLI 共用）：
 *   - 后缀 → 解析器 id 来自**宿主注入的唯一索引**，未登记返回空串（不猜默认格式）
 *   - 后缀大小写不敏感；路径无后缀返回空串
 *   - suffixes()/patterns() 同源：pattern 恰为 "*" + 后缀，且无重复
 *   - 未安装宿主索引（无工作台宿主：headless/单测）时直读 parserProviders 兜底，
 *     保证无工作台装配的路径也能解析；有索引时统一走宿主唯一索引，不自建第二张表
 *
 * 产品里索引由 `FormatDiscoveryContribution` 装配：内置解析器元数据经
 * `declareDatatypes` 投影进 `DatatypesRegistry`，再由 `FormatIndexAdapter` 作为
 * `IFormatIndex` 装上。测试只验门面的委托语义，故用直读 parserProviders 的
 * 等价实现，不拖整个工作台。
 */

namespace ParserCatalog = nextpilot::plotscope::context::ParserCatalog;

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

// 测试索引：直读 parserProviders（= 产品里被投影进 DatatypesRegistry 的同一份元数据）。
class ProviderBackedIndex final : public ParserCatalog::IFormatIndex
{
public:
    QString idForSuffix(const QString &suffix) const override
    {
        QString normalized = suffix.trimmed().toLower();
        if (!normalized.startsWith(QLatin1Char('.')))
            normalized.prepend(QLatin1Char('.'));
        const auto *entry = nextpilot::plotscope::parser::parserProviders::findByExtension(normalized);
        return entry ? QString::fromUtf8(entry->info.id) : QString();
    }

    QString idForPath(const QString &path) const override
    {
        return idForSuffix(QStringLiteral(".") + QFileInfo(path).suffix().toLower());
    }

    QString idForFirstLine(const QByteArray &head) const override
    {
        const auto *entry = nextpilot::plotscope::parser::parserProviders::findBySniff(head);
        return entry ? QString::fromUtf8(entry->info.id) : QString();
    }

    QStringList ids() const override
    {
        QStringList out;
        for (const QString &id : nextpilot::plotscope::parser::parserProviders::ids())
            out << id;
        return out;
    }

    QStringList suffixes() const override
    {
        QStringList out;
        for (const QString &id : ids())
        {
            const auto *entry = nextpilot::plotscope::parser::parserProviders::entry(id);
            if (entry)
                out << extensionsOf(entry->info.extensions);
        }
        out.removeDuplicates();
        return out;
    }

    QString displayName(const QString &id) const override
    {
        const auto *entry = nextpilot::plotscope::parser::parserProviders::entry(id);
        return entry && entry->info.display_name && *entry->info.display_name
                   ? QString::fromUtf8(entry->info.display_name)
                   : id;
    }

    QStringList extensions(const QString &id) const override
    {
        const auto *entry = nextpilot::plotscope::parser::parserProviders::entry(id);
        return entry ? extensionsOf(entry->info.extensions) : QStringList();
    }
};

} // namespace

TEST_CASE("test parser catalog")
{
    // 未安装宿主索引（headless/单测）：直读 parserProviders 兜底，查询语义与有索引时一致。
    OK(ParserCatalog::formatIndex() == nullptr, "默认未安装宿主索引");
    OK(!ParserCatalog::suffixes().isEmpty(), "无索引时兜底仍报出已登记后缀");
    OK(!ParserCatalog::formatForSuffix(QStringLiteral(".csv")).isEmpty(), "无索引时兜底仍能识别已登记后缀");

    ProviderBackedIndex index;
    const auto *previous = ParserCatalog::setFormatIndex(&index);
    OK(previous == nullptr, "首次安装返回空前一索引");

    // 已登记后缀必须能映射到非空 id；大小写不敏感。
    const QStringList suffixes = ParserCatalog::suffixes();
    OK(!suffixes.isEmpty(), "注册表至少登记一个后缀");
    for (const QString &ext : suffixes)
    {
        OK(ext.startsWith(QLatin1Char('.')), "后缀带前导点");
        OK(!ParserCatalog::formatForSuffix(ext).isEmpty(), "已登记后缀映射到解析器 id");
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
    OK(ParserCatalog::formatForSuffix(QStringLiteral("CSV")) == ParserCatalog::formatForSuffix(QStringLiteral(".csv")),
       "无前导点且大写后缀等价");

    // patterns 恰为 "*" + suffixes，顺序一致且无重复。
    const QStringList patterns = ParserCatalog::patterns();
    OK(patterns.size() == suffixes.size(), "pattern 与后缀一一对应");
    for (int i = 0; i < patterns.size(); ++i)
        OK(patterns.at(i) == QStringLiteral("*") + suffixes.at(i), "pattern 由后缀派生");
    QStringList dedup = suffixes;
    dedup.removeDuplicates();
    OK(dedup.size() == suffixes.size(), "后缀无重复");

    // 展示名 / 后缀读回，与 ids() 同源。
    const QStringList ids = ParserCatalog::ids();
    OK(!ids.isEmpty(), "至少登记一个解析器 id");
    for (const QString &id : ids)
    {
        const auto *entry = nextpilot::plotscope::parser::parserProviders::entry(id);
        const QString expectedName = entry && entry->info.display_name && *entry->info.display_name
                                         ? QString::fromUtf8(entry->info.display_name)
                                         : id;
        OK(ParserCatalog::displayNameOf(id) == expectedName, "展示名与索引登记一致，缺省回退 id");
        const QStringList expectedExt = entry ? extensionsOf(entry->info.extensions) : QStringList();
        OK(ParserCatalog::extensionsOf(id) == expectedExt, "后缀读回与索引登记一致");
    }

    // 撤销：还原到前一索引（nullptr），门面回到空表。
    OK(ParserCatalog::setFormatIndex(previous) == &index, "撤销返回被撤销的索引");
    OK(!ParserCatalog::suffixes().isEmpty(), "撤销后回到 parserProviders 兜底，仍有后缀");
}
