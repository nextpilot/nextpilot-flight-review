#include "FormatDiscoveryContribution.h"

#include "ParserProviders.h"

#include "platform/instantiation/common/instantiationService.h"
#include "platform/extensions/common/extensions.h"
#include "workbench/common/contributions.h" // WorkbenchPhase 归位基准 contributions.ts
#include "workbench/services/extensions/common/extensions.h"

#include <QDebug>

namespace nextpilot::plotscope::contrib::data {

namespace {

constexpr const char *kOwner = "core.dataLoad.formats";

// PS_REGISTER_PARSER 的 extensions 是逗号分隔、带点小写（".ulg,.ulog"）；空指针 = 未声明。
QStringList splitExtensions(const char *raw)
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

QList<nextpilot::plotscope::workbench::ILanguageContribution> parserProvidersAsDatatypes()
{
    QList<nextpilot::plotscope::workbench::ILanguageContribution> out;
    for (const QString &id : parser::parserProviders::ids())
    {
        const auto *entry = parser::parserProviders::entry(id);
        if (!entry)
            continue;
        nextpilot::plotscope::workbench::ILanguageContribution datatype;
        datatype.id = id;
        datatype.extensions = splitExtensions(entry->info.extensions);
        if (entry->info.display_name && *entry->info.display_name)
            datatype.aliases << QString::fromUtf8(entry->info.display_name);
        out << datatype;
    }
    return out;
}

FormatIndexAdapter::FormatIndexAdapter(const nextpilot::plotscope::workbench::DatatypesRegistry *catalog)
    : m_catalog(catalog)
{
}

QString FormatIndexAdapter::idForSuffix(const QString &suffix) const
{
    return m_catalog ? m_catalog->formatForSuffix(suffix) : QString();
}

QString FormatIndexAdapter::idForPath(const QString &path) const
{
    return m_catalog ? m_catalog->formatForPath(path) : QString();
}

QString FormatIndexAdapter::idForFirstLine(const QByteArray &head) const
{
    return m_catalog ? m_catalog->sniffFormat(head) : QString();
}

QStringList FormatIndexAdapter::ids() const { return m_catalog ? m_catalog->formats() : QStringList(); }

QStringList FormatIndexAdapter::suffixes() const { return m_catalog ? m_catalog->suffixes() : QStringList(); }

QString FormatIndexAdapter::displayName(const QString &id) const
{
    if (!m_catalog)
        return id;
    const auto *entry = m_catalog->entry(id);
    if (!entry || entry->aliases.isEmpty())
        return id;
    return entry->aliases.first();
}

QStringList FormatIndexAdapter::extensions(const QString &id) const
{
    if (!m_catalog)
        return {};
    const auto *entry = m_catalog->entry(id);
    return entry ? entry->extensions : QStringList();
}

FormatDiscoveryContribution::FormatDiscoveryContribution(
    const nextpilot::plotscope::instantiation::ServicesAccessor &accessor)
{
    m_extensions = accessor.get(workbench::Extensions::ExtensionService);
    if (!m_extensions)
    {
        qWarning() << "dataload: ExtensionService 未就绪，格式发现索引不装配";
        return;
    }
    // 内置解析器没有 manifest：把运行期元数据投影成声明，与外部扩展的声明汇总到同一份索引。
    m_extensions->declareDatatypes(QString::fromLatin1(kOwner), parserProvidersAsDatatypes());
    m_adapter = std::make_unique<FormatIndexAdapter>(&m_extensions->datatypesRegistry());
    // 业务侧（ParserCatalog）只读这一份索引，不再自建后缀表。
    m_previousIndex = context::ParserCatalog::setFormatIndex(m_adapter.get());
}

FormatDiscoveryContribution::~FormatDiscoveryContribution() = default;

void FormatDiscoveryContribution::dispose()
{
    context::ParserCatalog::setFormatIndex(m_previousIndex);
    m_previousIndex = nullptr;
    m_adapter.reset();
    if (m_extensions)
    {
        m_extensions->undeclareDatatypes(QString::fromLatin1(kOwner));
        m_extensions = nullptr;
    }
}

} // namespace nextpilot::plotscope::contrib::data

namespace {

// 自注册 TU：对位 VSCode 里扩展声明在激活期汇总的形态（本仓无 JS 宿主，改用贡献自注册）。
struct FormatDiscoveryContributionRegistrar
{
    FormatDiscoveryContributionRegistrar() noexcept
    {
        using namespace nextpilot::plotscope;
        workbench::registerWorkbenchContribution2(
            QStringLiteral("core.dataLoad.formats"),
            [](const instantiation::ServicesAccessor &a) {
                return std::make_unique<contrib::data::FormatDiscoveryContribution>(a).release();
            },
            workbench::WorkbenchPhase::BlockRestore);
    }
};
[[maybe_unused]] const FormatDiscoveryContributionRegistrar g_formatDiscoveryContributionRegistered;

} // namespace
