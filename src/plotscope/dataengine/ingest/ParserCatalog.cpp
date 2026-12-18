#include "ParserCatalog.h"

#include "dataengine/common/format/DataFormatRegistry.h"

#include "ParserProviders.h"

#include <QFileInfo>

namespace nextpilot::plotscope::context {
namespace ParserCatalog {

namespace {

// 格式身份的唯一来源（对位基准 LanguagesRegistry）：manifest 声明与内置格式声明都在这一张表里。
const dataengine::DataFormatRegistry &registry() { return dataengine::DataFormatRegistry::instance(); }

} // namespace

QString formatForSuffix(const QString &suffix) { return registry().formatForSuffix(suffix); }

QString formatForPath(const QString &path)
{
    if (path.isEmpty())
        return QString();
    return registry().formatForPath(path);
}

QStringList suffixes() { return registry().suffixes(); }

QStringList patterns()
{
    QStringList out;
    for (const QString &ext : suffixes())
        out << QStringLiteral("*") + ext;
    return out;
}

QStringList ids() { return registry().formats(); }

QString displayNameOf(const QString &id)
{
    const dataengine::DataFormatContribution *entry = registry().entry(id);
    if (!entry || entry->displayName.isEmpty())
        return id;
    return entry->displayName;
}

QStringList extensionsOf(const QString &id)
{
    const dataengine::DataFormatContribution *entry = registry().entry(id);
    return entry ? entry->extensions : QStringList();
}

bool canSniff(const QString &id)
{
    // 执行面能力位：解析器实现自带（解析器注册点的元数据），不属格式身份声明。
    const auto *entry = parser::parserProviders::entry(id);
    return entry && entry->info.can_sniff;
}

} // namespace ParserCatalog
} // namespace nextpilot::plotscope::context
