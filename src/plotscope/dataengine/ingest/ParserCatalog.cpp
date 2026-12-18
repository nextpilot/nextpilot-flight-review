#include "ParserCatalog.h"

#include "ParserProviders.h"

#include <QFileInfo>

namespace nextpilot::plotscope::context {
namespace ParserCatalog {

namespace {

// 宿主索引只有一份，安装/撤销都在工作台启动/关闭期（单线程）；指针生命周期由安装方持有。
const IFormatIndex *g_formatIndex = nullptr;

// 无宿主索引时的兜底（headless CLI / 单测 / 无工作台装配）：直读 PS_REGISTER_PARSER
// 运行期元数据。与工作台路径的唯一差别是数据来源，查询语义一致——两种路径下
// "某文件用什么格式解析"都只有一份事实（有索引时走 DatatypesRegistry，无索引走 parserProviders）。
QString normalizedSuffix(const QString &suffix)
{
    QString out = suffix.trimmed().toLower();
    if (!out.startsWith(QLatin1Char('.')))
        out.prepend(QLatin1Char('.'));
    return out;
}

QString fallbackFormatForSuffix(const QString &suffix)
{
    const auto *entry = parser::parserProviders::findByExtension(normalizedSuffix(suffix));
    return entry ? QString::fromUtf8(entry->info.id) : QString();
}

QStringList fallbackSuffixes()
{
    QStringList out;
    for (const QString &id : parser::parserProviders::ids())
    {
        const auto *entry = parser::parserProviders::entry(id);
        if (!entry || !entry->info.extensions)
            continue;
        for (const QString &piece :
             QString::fromUtf8(entry->info.extensions).split(QLatin1Char(','), Qt::SkipEmptyParts))
        {
            const QString ext = piece.trimmed().toLower();
            if (ext.startsWith(QLatin1Char('.')))
                out << ext;
        }
    }
    out.removeDuplicates();
    return out;
}

QStringList fallbackIds()
{
    QStringList out;
    for (const QString &id : parser::parserProviders::ids())
        out << id;
    return out;
}

QString fallbackDisplayName(const QString &id)
{
    const auto *entry = parser::parserProviders::entry(id);
    if (!entry || !entry->info.display_name || !*entry->info.display_name)
        return id;
    return QString::fromUtf8(entry->info.display_name);
}

QStringList fallbackExtensions(const QString &id)
{
    const auto *entry = parser::parserProviders::entry(id);
    if (!entry || !entry->info.extensions)
        return {};
    QStringList out;
    for (const QString &piece : QString::fromUtf8(entry->info.extensions).split(QLatin1Char(','), Qt::SkipEmptyParts))
    {
        const QString ext = piece.trimmed().toLower();
        if (ext.startsWith(QLatin1Char('.')))
            out << ext;
    }
    out.removeDuplicates();
    return out;
}

} // namespace

const IFormatIndex *setFormatIndex(const IFormatIndex *index)
{
    const IFormatIndex *previous = g_formatIndex;
    g_formatIndex = index;
    return previous;
}

const IFormatIndex *formatIndex() { return g_formatIndex; }

QString formatForSuffix(const QString &suffix)
{
    return g_formatIndex ? g_formatIndex->idForSuffix(suffix) : fallbackFormatForSuffix(suffix);
}

QString formatForPath(const QString &path)
{
    if (g_formatIndex)
        return g_formatIndex->idForPath(path);
    return fallbackFormatForSuffix(QStringLiteral(".") + QFileInfo(path).suffix().toLower());
}

QStringList suffixes() { return g_formatIndex ? g_formatIndex->suffixes() : fallbackSuffixes(); }

QStringList patterns()
{
    QStringList out;
    for (const QString &ext : suffixes())
        out << QStringLiteral("*") + ext;
    return out;
}

QStringList ids() { return g_formatIndex ? g_formatIndex->ids() : fallbackIds(); }

QString displayNameOf(const QString &id)
{
    const QString name = g_formatIndex ? g_formatIndex->displayName(id) : fallbackDisplayName(id);
    return name.isEmpty() ? id : name;
}

QStringList extensionsOf(const QString &id)
{
    return g_formatIndex ? g_formatIndex->extensions(id) : fallbackExtensions(id);
}

bool canSniff(const QString &id)
{
    // 执行面能力位：是解析器实现自带的能力（PS_REGISTER_PARSER 元数据），不属声明索引。
    const auto *entry = parser::parserProviders::entry(id);
    return entry && entry->info.can_sniff;
}

} // namespace ParserCatalog
} // namespace nextpilot::plotscope::context
