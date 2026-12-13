#include "searchService.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSet>
#include <QTextStream>

#include <algorithm>

namespace nextpilot::plotscope::workbench {

namespace {

// 对位基准 search.ts 的排除规则最小态：隐藏项 + 常见构建产物目录。
const QSet<QString> &ignoredDirs()
{
    static const QSet<QString> kIgnoredDirs = {QStringLiteral("build"),       QStringLiteral("build-fast"),
                                               QStringLiteral("build-debug"), QStringLiteral("node_modules"),
                                               QStringLiteral("__pycache__"), QStringLiteral("venv"),
                                               QStringLiteral(".venv"),       QStringLiteral(".git")};
    return kIgnoredDirs;
}

bool isIgnoredPath(const QString &relative)
{
    for (const QString &segment : relative.split(QLatin1Char('/')))
    {
        if (segment.startsWith(QLatin1Char('.')) || ignoredDirs().contains(segment))
            return true;
    }
    return false;
}

// 对位基准 ISearchQuery → 缓存键（同一查询复用结果，clearCache 按此键清理）。
// 缓存键必须覆盖所有影响结果的查询字段，否则大小写/正则开关/正则类型/通配符变化会命中
// 上一次的结果而返回错误命中。缓存键覆盖 isRegExp/isCaseSensitive/isWordSeparated/
// includePattern/excludePattern 全部开关。
QString cacheKeyFor(const ISearchQuery &query)
{
    const IPatternInfo &p = query.contentPattern;
    // 注意：QString::arg 的占位符只认 %1~%9（%10 会被解析成 %1 后跟字符 '0'），
    // 字段超过 9 个时改用 QStringList::join，避免占位符错配。
    return QStringList{QString::number(int(query.type)),
                       query.folderQueries.join(QLatin1Char(';')),
                       query.filePattern,
                       p.pattern,
                       query.includePattern,
                       query.excludePattern,
                       QString::number(int(p.isRegExp)),
                       QString::number(int(p.isCaseSensitive)),
                       QString::number(int(p.isWordSeparated)),
                       QString::number(query.maxResults)}
        .join(QLatin1Char('|'));
}

// 对位基准 glob.IExpression：本仓以分号分隔的简单通配串承载（语言差异，无 glob 库）。
// 每个片段支持 '*' 通配；空表达式视为不过滤。基准 glob 的 include/exclude 语义同此：
// include 命中任一即保留，exclude 命中任一即剔除。
bool matchesAnyGlob(const QString &path, const QString &expression)
{
    if (expression.isEmpty())
        return false;
    const QStringList patterns = expression.split(QLatin1Char(';'), Qt::SkipEmptyParts);
    for (const QString &raw : patterns)
    {
        const QString pattern = raw.trimmed();
        if (pattern.isEmpty())
            continue;
        QRegularExpression re(QRegularExpression::wildcardToRegularExpression(pattern),
                              QRegularExpression::CaseInsensitiveOption);
        if (re.isValid() && re.match(path).hasMatch())
            return true;
    }
    return false;
}

// 对位基准 folderQueries → 本地文件枚举，供 fileSearch / textSearch 共用。
QStringList collectFiles(const ISearchQuery &query, int limit)
{
    // 收集全部候选后再按「路径深度升序 → 字典序」排序取前 limit，而不是在遍历中途按
    // limit 截断：QDirIterator 的深度优先顺序会让 build-* 等子目录先塞满配额，导致工作区
    // 根目录的 CMakeLists.txt/README.md 等浅层文件进不了候选——实机对比 A7：Ctrl+P 搜
    // "CMakeLists" 只见 build 下的 CMakeCache.txt/cmake_install.cmake，根目录 CMakeLists.txt 缺失。
    // 浅层优先对位 VSCode 快速打开的直觉（根文件比深层构建产物更可能是目标），且不改搜索排除规则。
    struct Candidate
    {
        QString path;
        QString relative;
        int depth = 0;
    };
    QList<Candidate> candidates;
    for (const QString &root : query.folderQueries)
    {
        if (root.isEmpty() || !QDir(root).exists())
            continue;
        QDirIterator it(root, QDirIterator::Subdirectories);
        while (it.hasNext())
        {
            const QString path = it.next();
            const QFileInfo info(path);
            if (!info.isFile())
                continue;
            const QString relative = QDir(root).relativeFilePath(path);
            if (isIgnoredPath(relative))
                continue;
            // 对位基准 filePattern / includePattern / excludePattern：统一走 glob 通配。
            // filePattern 走 glob 通配（含 '*' 开头写法），
            // includePattern/excludePattern 一并参与过滤。
            if (!query.filePattern.isEmpty() && !matchesAnyGlob(relative, query.filePattern) &&
                !relative.endsWith(query.filePattern, Qt::CaseInsensitive))
                continue;
            if (!query.includePattern.isEmpty() && !matchesAnyGlob(relative, query.includePattern))
                continue;
            if (!query.excludePattern.isEmpty() && matchesAnyGlob(relative, query.excludePattern))
                continue;
            Candidate c;
            c.path = path;
            c.relative = relative;
            c.depth = relative.count(QLatin1Char('/'));
            candidates.append(c);
        }
    }
    std::stable_sort(candidates.begin(), candidates.end(), [](const Candidate &a, const Candidate &b) {
        if (a.depth != b.depth)
            return a.depth < b.depth;
        return a.relative < b.relative;
    });
    QStringList files;
    files.reserve(qMin(candidates.size(), limit));
    for (int i = 0; i < candidates.size() && i < limit; ++i)
        files.append(candidates.at(i).path);
    return files;
}

// 对位基准 IPatternInfo（isRegExp / isCaseSensitive / isWordSeparated）→ QRegularExpression。
QRegularExpression buildPattern(const IPatternInfo &pattern)
{
    QString source = pattern.isRegExp ? pattern.pattern : QRegularExpression::escape(pattern.pattern);
    if (pattern.isWordSeparated)
        source = QStringLiteral("\\b") + source + QStringLiteral("\\b");
    QRegularExpression::PatternOptions options = QRegularExpression::NoPatternOption;
    if (!pattern.isCaseSensitive)
        options |= QRegularExpression::CaseInsensitiveOption;
    return QRegularExpression(source, options);
}

} // namespace

SearchService::SearchService() = default;

SearchService &SearchService::instance()
{
    static SearchService self;
    return self;
}

QHash<QString, ISearchResultProvider *> &SearchService::providersFor(SearchProviderType type)
{
    // 对位 searchService.ts:50-61：按 type 选三张 Map 之一。
    switch (type)
    {
        case SearchProviderType::File: return m_fileProviders;
        case SearchProviderType::Text: return m_textProviders;
        case SearchProviderType::AiText: return m_aiTextProviders;
    }
    return m_fileProviders;
}

ISearchComplete SearchService::fileSearch(const ISearchQuery &query) const
{
    // 对位基准 doSearch 的 getSchemesInQuery：从 folderQueries 的 URI 提取 scheme。
    QString scheme = QStringLiteral("file");
    if (!query.folderQueries.isEmpty())
    {
        const QString &first = query.folderQueries.first();
        const int colon = first.indexOf(QLatin1Char(':'));
        if (colon > 0)
            scheme = first.left(colon);
    }
    if (auto *provider = m_fileProviders.value(scheme, nullptr))
        return provider->fileSearch(query);

    return localFileSearch(query);
}

ISearchComplete SearchService::localFileSearch(const ISearchQuery &query) const
{
    // 对位基准 SearchService 的结果缓存（clearCache 有真实清理对象）。
    const QString key = cacheKeyFor(query);
    if (m_cache.contains(key))
        return m_cache.value(key);

    ISearchComplete complete;
    const int limit = query.maxResults > 0 ? query.maxResults : 500;
    const QStringList files = collectFiles(query, limit);
    for (const QString &path : files)
    {
        ISearchResult result;
        result.resource = path;
        result.previewText = path;
        complete.results.append(result);
    }
    complete.limitHit = complete.results.size() >= limit;
    m_cache.insert(key, complete);
    return complete;
}

ISearchComplete SearchService::textSearch(const ISearchQuery &query) const
{
    // 对位基准 doSearch 的 getSchemesInQuery：从 folderQueries 的 URI 提取 scheme，
    // 按 scheme 找已注册的 text provider；本仓路径无 scheme 时按 "file" 处理。
    QString scheme = QStringLiteral("file");
    if (!query.folderQueries.isEmpty())
    {
        const QString &first = query.folderQueries.first();
        const int colon = first.indexOf(QLatin1Char(':'));
        if (colon > 0)
            scheme = first.left(colon);
    }
    if (auto *provider = m_textProviders.value(scheme, nullptr))
        return provider->textSearch(query);

    return localTextSearch(query);
}

ISearchComplete SearchService::localTextSearch(const ISearchQuery &query) const
{
    const QString key = cacheKeyFor(query);
    if (m_cache.contains(key))
        return m_cache.value(key);

    ISearchComplete complete;
    // 本地文本引擎：对位基准 TextSearchManager + ripgrep 的逐行匹配结果形态。
    // 本仓无 Node/ripgrep，以 Qt 正则 + 文件遍历承载（语言差异，功能结果一致）。
    if (query.contentPattern.pattern.isEmpty())
        return complete;

    const QRegularExpression regex = buildPattern(query.contentPattern);
    if (!regex.isValid())
        return complete;

    const int limit = query.maxResults > 0 ? query.maxResults : 500;
    const QStringList files = collectFiles(query, limit);
    for (const QString &path : files)
    {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
            continue;
        QTextStream stream(&file);
        int lineNo = 0;
        while (!stream.atEnd())
        {
            const QString line = stream.readLine();
            ++lineNo;
            if (!regex.match(line).hasMatch())
                continue;
            ISearchResult result;
            result.resource = path;
            result.previewText = line;
            result.lineNumber = lineNo;
            complete.results.append(result);
            if (complete.results.size() >= limit)
            {
                complete.limitHit = true;
                file.close();
                m_cache.insert(key, complete);
                return complete;
            }
        }
    }
    m_cache.insert(key, complete);
    return complete;
}

bool SearchService::schemeHasFileSearchProvider(const QString &scheme) const
{
    // 对位基准 schemeHasFileSearchProvider = fileSearchProviders.has(scheme)：
    // 本仓内置 file provider（语言差异，构造期不注册对象，内置能力直接查表 + file scheme）。
    if (scheme.isEmpty() || scheme == QStringLiteral("file") || scheme == QStringLiteral("workspace"))
        return true;
    return m_fileProviders.contains(scheme);
}

std::unique_ptr<base::IDisposable> SearchService::registerSearchResultProvider(const QString &scheme,
                                                                               SearchProviderType type,
                                                                               ISearchResultProvider *provider)
{
    // 对位 searchService.ts:49-72：按 type 选表、按 scheme 登记、返回 toDisposable 精确撤销。
    if (scheme.isEmpty() || !provider)
        return nullptr;
    auto &table = providersFor(type);
    table.insert(scheme, provider);
    return base::toDisposable([this, scheme, type]() { providersFor(type).remove(scheme); });
}

void SearchService::clearCache(const QString &cacheKey)
{
    // 对位基准 clearCache：按 key 清理，空 key 清全部。
    if (cacheKey.isEmpty())
        m_cache.clear();
    else
        m_cache.remove(cacheKey);
}

} // namespace nextpilot::plotscope::workbench
