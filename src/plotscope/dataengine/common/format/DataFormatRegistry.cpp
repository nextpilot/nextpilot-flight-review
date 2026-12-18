#include "DataFormatRegistry.h"

#include <QFileInfo>
#include <QJsonArray>
#include <QJsonValue>

namespace nextpilot::plotscope::dataengine {

namespace {

// 后缀归一化：去空白、小写、补前导点（对位基准 LanguagesRegistry 的后缀归一化）。
QString normalizeSuffix(QString suffix)
{
    suffix = suffix.trimmed().toLower();
    if (!suffix.isEmpty() && !suffix.startsWith(QLatin1Char('.')))
        suffix.prepend(QLatin1Char('.'));
    return suffix;
}

// 字符串字段既接受数组也接受逗号分隔串（manifest 写数组、内置投影写 "a,b" 都能读）。
QStringList readStringList(const QJsonValue &value)
{
    QStringList out;
    if (value.isArray())
    {
        for (const QJsonValue &item : value.toArray())
        {
            const QString piece = item.toString().trimmed();
            if (!piece.isEmpty())
                out << piece;
        }
    }
    else if (value.isString())
    {
        for (const QString &piece : value.toString().split(QLatin1Char(','), Qt::SkipEmptyParts))
        {
            const QString trimmed = piece.trimmed();
            if (!trimmed.isEmpty())
                out << trimmed;
        }
    }
    return out;
}

void appendUnique(QStringList &target, const QStringList &extra)
{
    for (const QString &item : extra)
    {
        if (!target.contains(item))
            target << item;
    }
}

// 一条声明的语义解释（不含合并）：id 必填，其余字段缺省合法。
bool interpret(const QString &owner, const QJsonObject &value, DataFormatContribution *out, QString *issue)
{
    const QString id = value.value(QStringLiteral("id")).toString().trimmed();
    if (id.isEmpty())
    {
        if (issue)
            *issue = QStringLiteral("datatypes 条目缺少 id");
        return false;
    }

    out->id = id;
    out->provider = owner;
    out->displayName = value.value(QStringLiteral("displayName")).toString().trimmed();

    for (const QString &suffix : readStringList(value.value(QStringLiteral("extensions"))))
    {
        const QString normalized = normalizeSuffix(suffix);
        if (!normalized.isEmpty() && !out->extensions.contains(normalized))
            out->extensions << normalized;
    }

    out->aliases = readStringList(value.value(QStringLiteral("aliases")));
    if (out->displayName.isEmpty() && !out->aliases.isEmpty())
        out->displayName = out->aliases.first();
    if (out->displayName.isEmpty())
        out->displayName = id;

    out->firstLine = value.value(QStringLiteral("firstLine")).toString();
    return true;
}

// 合并口径照基准 LanguagesRegistry._mergeLanguage：同 id 累加，不覆盖。
void merge(DataFormatContribution &target, const DataFormatContribution &extra)
{
    appendUnique(target.extensions, extra.extensions);
    appendUnique(target.aliases, extra.aliases);
    if (target.displayName.isEmpty() || target.displayName == target.id)
        target.displayName = extra.displayName;
    if (target.firstLine.isEmpty())
        target.firstLine = extra.firstLine;
    // provider 保留首次声明者：卸载按"谁最先把它带进来"归批。
}

} // namespace

DataFormatRegistry &DataFormatRegistry::instance()
{
    static DataFormatRegistry registry;
    return registry;
}

bool DataFormatRegistry::declare(const QString &owner, const QJsonObject &value, QStringList *issues)
{
    DataFormatContribution probe;
    QString issue;
    if (!interpret(owner, value, &probe, &issue))
    {
        if (issues)
            *issues << issue;
        return false;
    }
    // 同一声明者重复声明同一 id：按合并语义幂等，不重复堆声明。
    for (const Declaration &declaration : m_declarations)
    {
        if (declaration.owner == owner &&
            declaration.value.value(QStringLiteral("id")).toString().trimmed() == probe.id)
            return true;
    }
    m_declarations.append(Declaration{owner, value});
    rebuild();
    return true;
}

void DataFormatRegistry::undeclare(const QString &owner)
{
    if (owner.isEmpty())
        return;
    const qsizetype before = m_declarations.size();
    for (qsizetype i = m_declarations.size() - 1; i >= 0; --i)
    {
        if (m_declarations.at(i).owner == owner)
            m_declarations.removeAt(i);
    }
    if (m_declarations.size() != before)
        rebuild();
}

void DataFormatRegistry::clear()
{
    m_declarations.clear();
    m_byId.clear();
    m_order.clear();
    m_suffixToFormat.clear();
}

void DataFormatRegistry::rebuild()
{
    m_byId.clear();
    m_order.clear();
    m_suffixToFormat.clear();

    for (const Declaration &declaration : m_declarations)
    {
        DataFormatContribution parsed;
        QString issue;
        if (!interpret(declaration.owner, declaration.value, &parsed, &issue))
            continue; // 拒收的条目由声明方在 declare() 处拿到原因；重建路径静默跳过
        auto it = m_byId.find(parsed.id);
        if (it == m_byId.end())
        {
            m_order << parsed.id;
            m_byId.insert(parsed.id, parsed);
        }
        else
        {
            merge(it.value(), parsed);
        }
    }

    // 后缀索引按声明顺序先到先得（同后缀被多格式声明时，先声明者胜）。
    for (const QString &id : m_order)
    {
        for (const QString &suffix : m_byId.value(id).extensions)
        {
            if (!m_suffixToFormat.contains(suffix))
                m_suffixToFormat.insert(suffix, id);
        }
    }

    fire();
}

QString DataFormatRegistry::formatForSuffix(const QString &suffix) const
{
    const QString normalized = normalizeSuffix(suffix);
    if (normalized.isEmpty())
        return QString();
    return m_suffixToFormat.value(normalized);
}

QString DataFormatRegistry::formatForPath(const QString &path) const
{
    const QFileInfo info(path);
    if (info.suffix().isEmpty())
        return QString();
    return formatForSuffix(QLatin1Char('.') + info.suffix());
}

QString DataFormatRegistry::sniffFormat(const QByteArray &head) const
{
    if (head.isEmpty())
        return QString();
    const QString text = QString::fromUtf8(head);
    for (const QString &id : m_order)
    {
        const DataFormatContribution &entry = m_byId.value(id);
        if (!entry.firstLine.isEmpty() && text.contains(entry.firstLine))
            return id;
    }
    return QString();
}

QStringList DataFormatRegistry::formats() const { return m_order; }

QStringList DataFormatRegistry::suffixes() const
{
    QStringList out;
    for (const QString &id : m_order)
    {
        for (const QString &suffix : m_byId.value(id).extensions)
        {
            if (!out.contains(suffix))
                out << suffix;
        }
    }
    return out;
}

const DataFormatContribution *DataFormatRegistry::entry(const QString &id) const
{
    const auto it = m_byId.constFind(id);
    return it == m_byId.constEnd() ? nullptr : &it.value();
}

int DataFormatRegistry::onDidChange(const std::function<void()> &listener)
{
    if (!listener)
        return 0;
    const int token = m_nextToken++;
    m_listeners.insert(token, listener);
    return token;
}

void DataFormatRegistry::offDidChange(int token) { m_listeners.remove(token); }

void DataFormatRegistry::fire()
{
    const auto listeners = m_listeners;
    for (const auto &listener : listeners)
        listener();
}

} // namespace nextpilot::plotscope::dataengine
