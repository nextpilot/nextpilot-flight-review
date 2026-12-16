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

// 对位基准 uri.ts:102 URI 类（uri.ts:426 的 UriComponents 定义在类后，故先前置声明）。
// 不可变值语义，各段只读。
struct UriComponents;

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

    // 对位基准 uri.ts:341 URI.from(components, strict?)。
    static URI from(const UriComponents &components, bool strict = false);

    // 对位基准 uri.ts:390 URI.toJSON()：URI 自身就是 UriComponents 形态。
    UriComponents toJSON() const;

    // 对位基准 uri.ts:404 URI.revive(data)：已是 URI 原样返回，UriComponents 走 from。
    static URI revive(const URI &data) { return data; }
    static URI revive(const UriComponents &data) { return from(data); }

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

// 对位基准 uri.ts:426 UriComponents：URI 的可序列化分量形式（scheme 必填，其余段可选）。
// 基准 IMarkdownString.baseUri / uris 用 UriComponents 承载，故在此补齐具名契约。
struct UriComponents
{
    QString scheme;
    std::optional<QString> authority;
    std::optional<QString> path;
    std::optional<QString> query;
    std::optional<QString> fragment;

    // 段结构逐字段等值（uriIpc 判定“变换结果是否与原值同一”用；C++ 值语义下的引用同一性替代）。
    bool operator==(const UriComponents &other) const
    {
        return scheme == other.scheme && authority == other.authority && path == other.path && query == other.query &&
               fragment == other.fragment;
    }
    bool operator!=(const UriComponents &other) const { return !(*this == other); }
};

// 对位基准 uri.ts:434 isUriComponents(thing)：scheme 必为 string，其余段为 string 或未给。
// C++ 无 unknown 运行时类型探测：按 UriComponents 形态构造即成立，故对合法值恒真。
inline bool isUriComponents(const UriComponents &) { return true; }

// 对位基准 uri.ts:341 URI.from(components, strict?)。
// 载体差异：基准 strict 走 `_strict` 的 scheme 校验与 `_referenceResolution`，本仓 URI 构造不做
// 路径引用解析也不校验 scheme，故 strict 形参保留但不参与计算。
inline URI URI::from(const UriComponents &components, bool /*strict*/)
{
    return URI(components.scheme, components.authority.value_or(QString()), components.path.value_or(QString()),
               components.query.value_or(QString()), components.fragment.value_or(QString()));
}

// 对位基准 uri.ts:390 URI.toJSON()：基准直接 `return this`（URI 实现 UriComponents 形态）。
inline UriComponents URI::toJSON() const { return UriComponents{scheme(), authority(), path(), query(), fragment()}; }

// 对位基准 uri.ts:636 uriToFsPath(uri, keepDriveLetterCasing)：
// UNC 路径拼 `//authority/path`；盘符路径按需保留大小写；Windows 上把 `/` 换成 `\`。
inline QString uriToFsPath(const URI &uri, bool keepDriveLetterCasing)
{
    QString value;
    if (!uri.authority().isEmpty() && uri.path().size() > 1 && uri.scheme() == QStringLiteral("file"))
    {
        // unc path: file://shares/c$/far/boo
        value = QStringLiteral("//") + uri.authority() + uri.path();
    }
    else if (uri.path().size() > 2 && uri.path().at(0) == QLatin1Char('/') && uri.path().at(1).isLetter() &&
             uri.path().at(2) == QLatin1Char(':'))
    {
        // windows drive letter: file:///c:/far/boo
        value = keepDriveLetterCasing ? uri.path().mid(1) : uri.path().mid(1, 1).toLower() + uri.path().mid(2);
    }
    else
    {
        // other path
        value = uri.path();
    }
#ifdef Q_OS_WIN
    value.replace(QLatin1Char('/'), QLatin1Char('\\'));
#endif
    return value;
}

// 对位基准 uri.ts:763 UriDto<T>：把 T 里所有 URI 字段序列化成 UriComponents 的映射类型。
// C++ 无映射类型（mapped type）：承载为单字段 DTO 模板，T 为 URI 时取 UriComponents。
template <typename T> struct UriDto
{
    using type = T;
};
template <> struct UriDto<URI>
{
    using type = UriComponents;
};

} // namespace nextpilot::plotscope::foundation
