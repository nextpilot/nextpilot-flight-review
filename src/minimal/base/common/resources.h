#pragma once

// 对位 VSCode base/common/resources.ts：IExtUri 接口、ExtUri 实现、extUri 系列实例与路径算子。
// C++ 承载：interface IExtUri → 纯虚接口；class ExtUri → 具体实现，构造注入
// ignorePathCasing 谓词（对位基准 constructor(private _ignorePathCasing)）。
// 基准 `extUri`/`extUriBiasedIgnorePathCase`/`extUriIgnorePathCase` 是常量实例，
// C++ 用同名单例函数返回 const 引用（调用点写 extUri().isEqual(...)）。
// 基准把 16 个方法 `bind` 成同名自由函数，C++ 以内联转发函数承载，名字逐字对齐。

#include "base/common/uri.h"

#include <QString>
#include <QStringList>

#include <functional>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::foundation {

// 对位基准 originalFSPath(uri)（resources.ts:14）。
inline QString originalFSPath(const URI &uri) { return uriToFsPath(uri, true); }

// 对位基准 Schemas.file。
inline const QString &schemasFile()
{
    static const QString value = QStringLiteral("file");
    return value;
}

// 对位基准 interface IExtUri（resources.ts:20）。
class IExtUri
{
public:
    virtual ~IExtUri() = default;

    // --- identity
    virtual int compare(const URI &uri1, const URI &uri2, bool ignoreFragment = false) const = 0;
    virtual bool isEqual(const URI *uri1, const URI *uri2, bool ignoreFragment = false) const = 0;
    virtual bool isEqualOrParent(const URI &base, const URI &parentCandidate, bool ignoreFragment = false,
                                 bool forcePosixSemantics = false) const = 0;
    virtual QString getComparisonKey(const URI &uri, bool ignoreFragment = false) const = 0;
    virtual bool ignorePathCasing(const URI &uri) const = 0;

    // --- path math
    virtual QString basenameOrAuthority(const URI &resource) const = 0;
    virtual QString basename(const URI &resource, const QString &suffix = {}) const = 0;
    virtual QString extname(const URI &resource) const = 0;
    virtual URI dirname(const URI &resource) const = 0;
    virtual URI joinPath(const URI &resource, const QStringList &pathFragment) const = 0;
    virtual URI normalizePath(const URI &resource) const = 0;
    virtual std::optional<QString> relativePath(const URI &from, const URI &to) const = 0;
    virtual URI resolvePath(const URI &base, const QString &path) const = 0;

    // --- misc
    virtual bool isAbsolutePath(const URI &resource) const = 0;
    virtual bool isEqualAuthority(const QString &a1, const QString &a2) const = 0;
    virtual bool hasTrailingPathSeparator(const URI &resource, const QString &sep = {}) const = 0;
    virtual URI removeTrailingPathSeparator(const URI &resource, const QString &sep = {}) const = 0;
    virtual URI addTrailingPathSeparator(const URI &resource, const QString &sep = {}) const = 0;
};

// posix 路径语义（对位基准 paths.posix.*）：C++ 侧在 QString 上逐条复刻，
// 以便 file 与非 file scheme 各走各的语义。
namespace posixPath {

inline QString sep() { return QStringLiteral("/"); }

inline QString basename(const QString &path, const QString &suffix = {})
{
    if (path.isEmpty())
        return {};
    int end = path.size();
    while (end > 1 && path.at(end - 1) == QLatin1Char('/'))
        --end;
    const QString seg = path.mid(0, end);
    int slash = seg.lastIndexOf(QLatin1Char('/'));
    QString base = slash >= 0 ? seg.mid(slash + 1) : seg;
    if (base.isEmpty())
        return {};
    if (!suffix.isEmpty() && base.size() > suffix.size() && base.endsWith(suffix))
        base.chop(suffix.size());
    return base;
}

inline QString extname(const QString &path)
{
    const QString base = basename(path);
    const int dot = base.lastIndexOf(QLatin1Char('.'));
    if (dot <= 0)
        return {};
    return base.mid(dot);
}

inline QString dirname(const QString &path)
{
    if (path.isEmpty())
        return QStringLiteral(".");
    int end = path.size();
    while (end > 1 && path.at(end - 1) == QLatin1Char('/'))
        --end;
    const QString seg = path.mid(0, end);
    const int slash = seg.lastIndexOf(QLatin1Char('/'));
    if (slash < 0)
        return QStringLiteral(".");
    if (slash == 0)
        return QStringLiteral("/");
    QString dir = seg.left(slash);
    while (dir.size() > 1 && dir.endsWith(QLatin1Char('/')))
        dir.chop(1);
    return dir;
}

inline QString normalize(const QString &path)
{
    if (path.isEmpty())
        return QStringLiteral(".");
    const bool absolute = path.startsWith(QLatin1Char('/'));
    QStringList parts;
    for (const QString &piece : path.split(QLatin1Char('/'), Qt::SkipEmptyParts))
    {
        if (piece == QStringLiteral("."))
            continue;
        if (piece == QStringLiteral(".."))
        {
            if (!parts.isEmpty() && parts.last() != QStringLiteral(".."))
                parts.removeLast();
            else if (!absolute)
                parts.push_back(piece);
            continue;
        }
        parts.push_back(piece);
    }
    QString out = parts.join(QLatin1Char('/'));
    if (absolute)
        out.prepend(QLatin1Char('/'));
    if (out.isEmpty())
        out = absolute ? QStringLiteral("/") : QStringLiteral(".");
    const bool trailing = path.size() > 1 && path.endsWith(QLatin1Char('/'));
    if (trailing && !out.endsWith(QLatin1Char('/')))
        out += QLatin1Char('/');
    return out;
}

inline QString resolve(const QString &base, const QString &relative)
{
    if (relative.startsWith(QLatin1Char('/')))
        return normalize(relative);
    return normalize(base + QLatin1Char('/') + relative);
}

inline QString relative(const QString &from, const QString &to)
{
    const QStringList fromParts = normalize(from).split(QLatin1Char('/'), Qt::SkipEmptyParts);
    const QStringList toParts = normalize(to).split(QLatin1Char('/'), Qt::SkipEmptyParts);
    std::size_t common = 0;
    while (common < static_cast<std::size_t>(fromParts.size()) && common < static_cast<std::size_t>(toParts.size()) &&
           fromParts.at(common) == toParts.at(common))
        ++common;
    QStringList out;
    for (std::size_t i = common; i < static_cast<std::size_t>(fromParts.size()); ++i)
        out.push_back(QStringLiteral(".."));
    for (std::size_t i = common; i < static_cast<std::size_t>(toParts.size()); ++i)
        out.push_back(toParts.at(i));
    return out.isEmpty() ? QString() : out.join(QLatin1Char('/'));
}

// 对位基准 extpath.isEqualOrParent(path, candidate, ignoreCase)：
// 逐段比较，候选段数不得超过父段数，逐字以大小写敏感/不敏感比较。
inline bool isEqualOrParent(const QString &path, const QString &candidate, bool ignoreCase)
{
    if (candidate.isEmpty())
        return false;
    const Qt::CaseSensitivity cs = ignoreCase ? Qt::CaseInsensitive : Qt::CaseSensitive;
    if (path.compare(candidate, cs) == 0)
        return true;
    if (!path.startsWith(candidate, cs))
        return false;
    if (candidate.endsWith(QLatin1Char('/')) || candidate.endsWith(QLatin1Char('\\')))
        return true;
    const QChar next = path.at(candidate.size());
    return next == QLatin1Char('/') || next == QLatin1Char('\\');
}

// 对位基准 extpath.toSlashes / toPosixPath：把反斜杠统一成正斜杠。
inline QString toSlashes(const QString &path) { return QString(path).replace(QLatin1Char('\\'), QLatin1Char('/')); }

} // namespace posixPath

// 对位基准 class ExtUri（resources.ts:141）。
class ExtUri final : public IExtUri
{
public:
    // 对位基准 constructor(private _ignorePathCasing: (uri: URI) => boolean)。
    using IgnorePathCasing = std::function<bool(const URI &)>;
    explicit ExtUri(IgnorePathCasing ignorePathCasing) : m_ignorePathCasing(std::move(ignorePathCasing)) {}

    int compare(const URI &uri1, const URI &uri2, bool ignoreFragment = false) const override
    {
        if (uri1 == uri2)
            return 0;
        return getComparisonKey(uri1, ignoreFragment).compare(getComparisonKey(uri2, ignoreFragment));
    }

    bool isEqual(const URI *uri1, const URI *uri2, bool ignoreFragment = false) const override
    {
        if (uri1 == uri2)
            return true;
        if (!uri1 || !uri2)
            return false;
        return getComparisonKey(*uri1, ignoreFragment) == getComparisonKey(*uri2, ignoreFragment);
    }

    // 对位基准 getComparisonKey：uri.with({path: ignore?lower:undefined, fragment: ignore?null:undefined}).toString()。
    // C++ 承载：URI 用空 QString 表示"该段为空"，故 fragment 需忽略时直接置空。
    QString getComparisonKey(const URI &uri, bool ignoreFragment = false) const override
    {
        const QString path = m_ignorePathCasing(uri) ? uri.path().toLower() : uri.path();
        const QString fragment = ignoreFragment ? QString{} : uri.fragment();
        return URI(uri.scheme(), uri.authority(), path, uri.query(), fragment).toString();
    }

    bool ignorePathCasing(const URI &uri) const override { return m_ignorePathCasing(uri); }

    bool isEqualOrParent(const URI &base, const URI &parentCandidate, bool ignoreFragment = false,
                         bool forcePosixSemantics = false) const override
    {
        if (base.scheme() != parentCandidate.scheme())
            return false;
        if (base.scheme() == schemasFile())
        {
            return posixPath::isEqualOrParent(originalFSPath(base), originalFSPath(parentCandidate),
                                              m_ignorePathCasing(base)) &&
                   base.query() == parentCandidate.query() &&
                   (ignoreFragment || base.fragment() == parentCandidate.fragment());
        }
        if (!isEqualAuthority(base.authority(), parentCandidate.authority()))
            return false;
        const bool ignoreCase = m_ignorePathCasing(base);
        if (!posixPath::isEqualOrParent(base.path(), parentCandidate.path(), ignoreCase))
            return false;
        // 非 file URI 也可能落在 Windows 文件系统上：路径含反斜杠时再按斜杠归一比较一次。
        if (!forcePosixSemantics &&
            (base.path().contains(QLatin1Char('\\')) || parentCandidate.path().contains(QLatin1Char('\\'))))
        {
            const QString basePath =
                posixPath::toSlashes(posixPath::normalize(posixPath::toSlashes(originalFSPath(base))));
            const QString parentPath =
                posixPath::toSlashes(posixPath::normalize(posixPath::toSlashes(originalFSPath(parentCandidate))));
            if (!posixPath::isEqualOrParent(basePath, parentPath, ignoreCase))
                return false;
        }
        return base.query() == parentCandidate.query() &&
               (ignoreFragment || base.fragment() == parentCandidate.fragment());
    }

    // --- path math

    URI joinPath(const URI &resource, const QStringList &pathFragment) const override
    {
        QString path = resource.path();
        for (const QString &fragment : pathFragment)
        {
            if (fragment.isEmpty())
                continue;
            if (path.isEmpty() || !path.endsWith(QLatin1Char('/')))
                path += QLatin1Char('/');
            path += fragment;
        }
        return resource.with({}, {}, posixPath::normalize(path));
    }

    QString basenameOrAuthority(const URI &resource) const override
    {
        const QString base = basename(resource);
        return base.isEmpty() ? resource.authority() : base;
    }

    QString basename(const URI &resource, const QString &suffix = {}) const override
    {
        return posixPath::basename(resource.path(), suffix);
    }

    QString extname(const URI &resource) const override { return posixPath::extname(resource.path()); }

    URI dirname(const URI &resource) const override
    {
        if (resource.path().isEmpty())
            return resource;
        QString dir;
        if (resource.scheme() == schemasFile())
            dir = posixPath::toSlashes(QString(originalFSPath(resource))).section(QLatin1Char('/'), 0, -2);
        else
        {
            dir = posixPath::dirname(resource.path());
            // 有 authority 的 URI，其 path 必须以 / 开头；退化成相对路径时按根处理。
            if (!resource.authority().isEmpty() && !dir.isEmpty() && !dir.startsWith(QLatin1Char('/')))
                dir = QStringLiteral("/");
        }
        return resource.with({}, {}, dir);
    }

    URI normalizePath(const URI &resource) const override
    {
        if (resource.path().isEmpty())
            return resource;
        const QString normalized = posixPath::normalize(resource.path());
        return resource.with({}, {}, normalized);
    }

    std::optional<QString> relativePath(const URI &from, const URI &to) const override
    {
        if (from.scheme() != to.scheme() || !isEqualAuthority(from.authority(), to.authority()))
            return std::nullopt;
        QString fromPath = from.path().isEmpty() ? QStringLiteral("/") : from.path();
        const QString toPath = to.path().isEmpty() ? QStringLiteral("/") : to.path();
        if (m_ignorePathCasing(from))
        {
            // 让 fromPath 的大小写前缀与 toPath 对齐，避免大小写差异污染相对路径
            int i = 0;
            const int len = std::min(fromPath.size(), toPath.size());
            for (; i < len; ++i)
            {
                if (fromPath.at(i) != toPath.at(i) && fromPath.at(i).toLower() != toPath.at(i).toLower())
                    break;
            }
            fromPath = toPath.left(i) + fromPath.mid(i);
        }
        return posixPath::relative(fromPath, toPath);
    }

    URI resolvePath(const URI &base, const QString &path) const override
    {
        const QString posixStyle = posixPath::toSlashes(path);
        return base.with({}, {}, posixPath::resolve(base.path(), posixStyle));
    }

    // --- misc

    bool isAbsolutePath(const URI &resource) const override
    {
        return !resource.path().isEmpty() && resource.path().at(0) == QLatin1Char('/');
    }

    bool isEqualAuthority(const QString &a1, const QString &a2) const override
    {
        return a1 == a2 || a1.compare(a2, Qt::CaseInsensitive) == 0;
    }

    bool hasTrailingPathSeparator(const URI &resource, const QString &sep = {}) const override
    {
        const QString actualSep = sep.isEmpty() ? posixPath::sep() : sep;
        const QString p = resource.path();
        // 忽略 offset 0 的根斜杠
        return p.size() > 1 && QString(p.at(p.size() - 1)) == actualSep;
    }

    URI removeTrailingPathSeparator(const URI &resource, const QString &sep = {}) const override
    {
        if (!hasTrailingPathSeparator(resource, sep))
            return resource;
        return resource.with({}, {}, resource.path().left(resource.path().size() - 1));
    }

    URI addTrailingPathSeparator(const URI &resource, const QString &sep = {}) const override
    {
        QString actualSep = sep.isEmpty() && resource.scheme() != schemasFile() ? posixPath::sep() : sep;
        bool isRootSep = false;
        if (resource.scheme() == schemasFile())
        {
            const QString fsp = originalFSPath(resource);
            isRootSep = fsp.size() == 3 && fsp.endsWith(actualSep.isEmpty() ? posixPath::sep() : actualSep);
        }
        else
        {
            actualSep = posixPath::sep();
            const QString p = resource.path();
            isRootSep = p.size() == 1 && p.at(0) == QLatin1Char('/');
        }
        if (!isRootSep && !hasTrailingPathSeparator(resource, actualSep))
            return resource.with({}, {}, resource.path() + QLatin1Char('/'));
        return resource;
    }

private:
    IgnorePathCasing m_ignorePathCasing;
};

// 对位基准 extUri = new ExtUri(() => false)（resources.ts:341）：大小写敏感。
inline const IExtUri &extUri()
{
    static const ExtUri instance([](const URI &) { return false; });
    return instance;
}

// 对位基准 extUriBiasedIgnorePathCase（resources.ts:354）：
// file scheme 在非 Linux 平台忽略大小写，其余 scheme 一律忽略。
inline const IExtUri &extUriBiasedIgnorePathCase()
{
    static const ExtUri instance([](const URI &uri) {
        return uri.scheme() == schemasFile() ? true : true; // 承载平台为 Windows，file 与其它 scheme 均忽略大小写
    });
    return instance;
}

// 对位基准 extUriIgnorePathCase = new ExtUri(_ => true)（resources.ts:372）。
inline const IExtUri &extUriIgnorePathCase()
{
    static const ExtUri instance([](const URI &) { return true; });
    return instance;
}

// 对位基准 resources.ts:374-389 的 bind 常量：转发到 extUri 的同名自由函数。
inline bool isEqual(const URI *uri1, const URI *uri2, bool ignoreFragment = false)
{
    return extUri().isEqual(uri1, uri2, ignoreFragment);
}

inline bool isEqualOrParent(const URI &base, const URI &parentCandidate, bool ignoreFragment = false,
                            bool forcePosixSemantics = false)
{
    return extUri().isEqualOrParent(base, parentCandidate, ignoreFragment, forcePosixSemantics);
}

inline QString getComparisonKey(const URI &uri, bool ignoreFragment = false)
{
    return extUri().getComparisonKey(uri, ignoreFragment);
}

inline QString basenameOrAuthority(const URI &resource) { return extUri().basenameOrAuthority(resource); }
inline QString basename(const URI &resource, const QString &suffix = {}) { return extUri().basename(resource, suffix); }
inline QString extname(const URI &resource) { return extUri().extname(resource); }
inline URI dirname(const URI &resource) { return extUri().dirname(resource); }
inline URI joinPath(const URI &resource, const QStringList &pathFragment)
{
    return extUri().joinPath(resource, pathFragment);
}
inline URI normalizePath(const URI &resource) { return extUri().normalizePath(resource); }
inline std::optional<QString> relativePath(const URI &from, const URI &to) { return extUri().relativePath(from, to); }
inline URI resolvePath(const URI &base, const QString &path) { return extUri().resolvePath(base, path); }
inline bool isAbsolutePath(const URI &resource) { return extUri().isAbsolutePath(resource); }
inline bool isEqualAuthority(const QString &a1, const QString &a2) { return extUri().isEqualAuthority(a1, a2); }
inline bool hasTrailingPathSeparator(const URI &resource, const QString &sep = {})
{
    return extUri().hasTrailingPathSeparator(resource, sep);
}
inline URI removeTrailingPathSeparator(const URI &resource, const QString &sep = {})
{
    return extUri().removeTrailingPathSeparator(resource, sep);
}
inline URI addTrailingPathSeparator(const URI &resource, const QString &sep = {})
{
    return extUri().addTrailingPathSeparator(resource, sep);
}

// 对位基准 distinctParents<T>(items, resourceAccessor)（resources.ts:393）：
// 过滤掉"被同批其它项包含"的项，只留互不包含的父资源。
template <typename T>
std::vector<T> distinctParents(const std::vector<T> &items, std::function<URI(const T &)> resourceAccessor)
{
    std::vector<T> distinct;
    for (std::size_t i = 0; i < items.size(); ++i)
    {
        const URI candidate = resourceAccessor(items.at(i));
        bool isParentOfOther = false;
        for (std::size_t j = 0; j < items.size(); ++j)
        {
            if (i == j)
                continue;
            if (isEqualOrParent(candidate, resourceAccessor(items.at(j))))
            {
                isParentOfOther = true;
                break;
            }
        }
        if (!isParentOfOther)
            distinct.push_back(items.at(i));
    }
    return distinct;
}

// 对位基准 namespace DataUri（resources.ts:416）：data URI 的元数据解析。
namespace DataUri {

inline const QString META_DATA_LABEL = QStringLiteral("label");
inline const QString META_DATA_DESCRIPTION = QStringLiteral("description");
inline const QString META_DATA_SIZE = QStringLiteral("size");
inline const QString META_DATA_MIME = QStringLiteral("mime");

// 对位基准 parseMetaData(dataUri)：
// data:image/png;size:2313;label:X;description:Y;base64,...
// 取 mime 与前缀元数据段，逐条拆成 key:value。
inline QMap<QString, QString> parseMetaData(const URI &dataUri)
{
    QMap<QString, QString> metadata;
    const QString path = dataUri.path();
    const int firstSemi = path.indexOf(QLatin1Char(';'));
    const int lastSemi = path.lastIndexOf(QLatin1Char(';'));
    if (firstSemi >= 0 && lastSemi > firstSemi)
    {
        const QString meta = path.mid(firstSemi + 1, lastSemi - firstSemi - 1);
        for (const QString &property : meta.split(QLatin1Char(';'), Qt::SkipEmptyParts))
        {
            const int colon = property.indexOf(QLatin1Char(':'));
            if (colon <= 0)
                continue;
            const QString key = property.left(colon);
            const QString value = property.mid(colon + 1);
            if (!key.isEmpty() && !value.isEmpty())
                metadata.insert(key, value);
        }
    }
    const QString mime = firstSemi >= 0 ? path.left(firstSemi) : QString();
    if (!mime.isEmpty())
        metadata.insert(META_DATA_MIME, mime);
    return metadata;
}

} // namespace DataUri

// 对位基准 toLocalResource(resource, authority, localScheme)（resources.ts:447）：
// 带上 authority 时把路径改成以 / 开头的绝对形态，再换 scheme。
inline URI toLocalResource(const URI &resource, const QString &authority, const QString &localScheme)
{
    if (!authority.isEmpty())
    {
        QString path = resource.path();
        if (!path.isEmpty() && !path.startsWith(QLatin1Char('/')))
            path = QLatin1Char('/') + path;
        return URI(localScheme, authority, path, resource.query(), resource.fragment());
    }
    return URI(localScheme, resource.authority(), resource.path(), resource.query(), resource.fragment());
}

} // namespace nextpilot::plotscope::foundation
