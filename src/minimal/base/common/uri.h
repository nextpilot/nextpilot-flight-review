#pragma once

// 对位 VSCode base/common/uri.ts:102 URI：统一资源标识。
// C++ 承载：QString 存各段（scheme/authority/path/query/fragment），复刻 parse/toString/
// with 的语义。本仓 IResourceEditorInput.resource 目前是裸 QString（语义归 owner），
// 本类提供 1:1 的 URI 结构，供 dataset:/<id>/<table>/<column> 这类 scheme 寻址。
// 无 Qt Widgets 依赖，headless 可用。

#include <QString>
#include <QStringList>

#include <optional>

namespace nextpilot::plotscope::foundation {

// 对位基准 URI 类（uri.ts:102）：不可变值语义，各段只读。
class URI
{
public:
    URI() = default;
    URI(const QString &scheme, const QString &authority, const QString &path, const QString &query = {},
        const QString &fragment = {})
        : m_scheme(scheme), m_authority(authority), m_path(path), m_query(query), m_fragment(fragment)
    {
    }

    // 对位基准 URI.file(path)：scheme="file"，空 authority。
    static URI file(const QString &path) { return URI(QStringLiteral("file"), {}, path); }

    // 对位基准 URI.parse(value)：scheme://authority/path?query#fragment。
    static URI parse(const QString &value)
    {
        QString rest = value;
        URI result;
        const int hash = rest.indexOf(QLatin1Char('#'));
        if (hash >= 0)
        {
            result.m_fragment = rest.mid(hash + 1);
            rest.truncate(hash);
        }
        const int q = rest.indexOf(QLatin1Char('?'));
        if (q >= 0)
        {
            result.m_query = rest.mid(q + 1);
            rest.truncate(q);
        }
        const int colon = rest.indexOf(QLatin1Char(':'));
        if (colon >= 0)
        {
            result.m_scheme = rest.left(colon);
            rest = rest.mid(colon + 1);
        }
        if (rest.startsWith(QStringLiteral("//")))
        {
            const QString after = rest.mid(2);
            const int slash = after.indexOf(QLatin1Char('/'));
            result.m_authority = slash >= 0 ? after.left(slash) : after;
            result.m_path = slash >= 0 ? after.mid(slash) : QStringLiteral("/");
        }
        else
            result.m_path = rest;
        return result;
    }

    const QString &scheme() const { return m_scheme; }
    const QString &authority() const { return m_authority; }
    const QString &path() const { return m_path; }
    const QString &query() const { return m_query; }
    const QString &fragment() const { return m_fragment; }

    // 对位基准 URI.with()：返回只改指定段的副本（不可变）。
    URI with(const QString &scheme = {}, const QString &authority = {}, const QString &path = {},
             const QString &query = {}, const QString &fragment = {}) const
    {
        return URI(scheme.isEmpty() ? m_scheme : scheme, authority.isEmpty() ? m_authority : authority,
                   path.isEmpty() ? m_path : path, query.isEmpty() ? m_query : query,
                   fragment.isEmpty() ? m_fragment : fragment);
    }

    // 对位基准 URI.toString(skipEncoding)：scheme://authority/path?query#fragment。
    QString toString() const
    {
        QString out = m_scheme;
        if (!m_scheme.isEmpty())
            out += QLatin1Char(':');
        if (!m_authority.isEmpty())
            out += QStringLiteral("//") + m_authority;
        out += m_path;
        if (!m_query.isEmpty())
            out += QLatin1Char('?') + m_query;
        if (!m_fragment.isEmpty())
            out += QLatin1Char('#') + m_fragment;
        return out;
    }

    bool operator==(const URI &other) const
    {
        return m_scheme == other.m_scheme && m_authority == other.m_authority && m_path == other.m_path &&
               m_query == other.m_query && m_fragment == other.m_fragment;
    }
    bool operator!=(const URI &other) const { return !(*this == other); }

private:
    QString m_scheme;
    QString m_authority;
    QString m_path;
    QString m_query;
    QString m_fragment;
};

// 对位基准 uri.ts:426 UriComponents：URI 的可序列化分量形式。
// 基准 IMarkdownString.baseUri / uris 用 UriComponents 承载，故在此补齐具名契约。
struct UriComponents
{
    QString scheme;
    std::optional<QString> authority;
    std::optional<QString> path;
    std::optional<QString> query;
    std::optional<QString> fragment;
};

} // namespace nextpilot::plotscope::foundation
