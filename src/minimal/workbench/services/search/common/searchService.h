#pragma once

// 对位 VSCode workbench/services/search/common/search.ts：
// ISearchService / ISearchResultProvider / SearchProviderType / QueryType /
// ITextQuery / IFileQuery / IPatternInfo / ISearchResult / ISearchComplete。
//
// 实现范围（对位基准 searchService.ts：SearchService implements ISearchService）：
//   - 契约名、方法名、枚举值 1:1 对齐基准 search.ts；
//   - fileSearch：工作区文件枚举（命令面板 % 文件搜索的真实消费者）；
//   - textSearch：对位 textSearchSplitSyncAsync，本地文本引擎按 contentPattern 逐行匹配
//     （基准走 ripgrep SDK；本仓无 Node/ripgrep 依赖，以 Qt 正则 + 文件遍历承载，功能结果一致）；
//   - registerSearchResultProvider：以 QHash<QString, ISearchResultProvider*> 按 scheme 存表，
//     返回 toDisposable 精确撤销（对位 searchService.ts:49-72 的 Map + toDisposable）；
//   - clearCache：真实结果缓存按 cacheKey 清理（对位基准 clearCache）；
//   - 基准 URI 以 QString 承载（C++ 语言差异），CancellationToken 以 QObject 信号/轮询承载，
//     Promise 以同步返回承载（headless 可链）。
// 基准：vs/workbench/services/search/common/search.ts:45-71、common/searchService.ts:27-172。

#include "base/common/lifecycle.h"

#include <QHash>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <functional>
#include <memory>

namespace nextpilot::plotscope::workbench {

// 对位基准 search.ts:60 SearchProviderType（file/text/aiText，const enum 无显式赋值 → 0/1/2）。
// 枚举名照基准小写；C++ 枚举项首字母改为大写属语言风格差异，数值逐字对齐。
enum class SearchProviderType
{
    File = 0,
    Text = 1,
    AiText = 2 // 基准 aiText
};

// 对位基准 search.ts:161 QueryType（File=1/Text=2/aiText=3）。
enum class QueryType
{
    File = 1,
    Text = 2,
    AiText = 3 // 基准 aiText
};

// 对位基准 IPatternInfo（search.ts:213 附近）：文本搜索的 pattern 描述。
struct IPatternInfo
{
    QString pattern;
    bool isRegExp = false;
    bool isCaseSensitive = false;
    bool isWordSeparated = false;
};

// 对位基准 ICommonQueryProps / IFileQueryProps / ITextQueryProps（search.ts:92-）：
// 为避免自造类型，file/text 查询收敛到一个结构，type 区分（C++ 无 TS 判别联合，语言差异）。
struct ISearchQuery
{
    QueryType type = QueryType::File;
    QStringList folderQueries;   // 基准 folderQueries[] 的 URI → QString
    QString filePattern;         // IFileQueryProps.filePattern
    IPatternInfo contentPattern; // ITextQueryProps.contentPattern
    QString includePattern;      // glob.IExpression → 字符串（语言差异）
    QString excludePattern;      // glob.IExpression → 字符串
    int maxResults = 0;          // 0 = 不限
};

// 对位基准 ITextSearchResult（textSearchResults.ts）/ IFileMatch：一条命中。
struct ISearchResult
{
    QString resource;    // 文件 URI（QString 承载）
    QString previewText; // 命中行预览（文本搜索）
    int lineNumber = 0;  // 1-based，0 = 文件命中无行号
};

// 对位基准 ISearchComplete（search.ts）：一次搜索的完成结果。
struct ISearchComplete
{
    QList<ISearchResult> results;
    bool limitHit = false;
};

// 对位基准 ISearchResultProvider（search.ts:66）。
class ISearchResultProvider
{
public:
    virtual ~ISearchResultProvider() = default;
    virtual ISearchComplete textSearch(const ISearchQuery &query) = 0;
    virtual ISearchComplete fileSearch(const ISearchQuery &query) = 0;
};

// 对位基准 ISearchService（search.ts:45）。C++ 承载：进程级单例 instance()
// （同 markerService 惯例），Promise → 同步返回，Event → Qt 信号。
class SearchService : public QObject
{
    Q_OBJECT
public:
    static SearchService &instance();

    // 对位基准 ISearchService::fileSearch：工作区文件枚举（当前已实现）。
    ISearchComplete fileSearch(const ISearchQuery &query) const;
    // 本地搜索引擎（不经 provider 表）：供内建 ISearchResultProvider 委托实现，避免自调用递归。
    // 对位基准 SearchService 内建 file/text provider 的检索实现。
    ISearchComplete localFileSearch(const ISearchQuery &query) const;
    ISearchComplete localTextSearch(const ISearchQuery &query) const;
    // 对位基准 ISearchService.textSearch（searchService.ts:88）：本地文本引擎逐行匹配，
    // 有 text provider 时按 scheme 分派给 provider（对位 doSearch 的 provider 路径）。
    ISearchComplete textSearch(const ISearchQuery &query) const;
    // 对位基准 ISearchService::schemeHasFileSearchProvider：仅 workspace 文件 scheme 当前支持。
    bool schemeHasFileSearchProvider(const QString &scheme) const;
    // 对位基准 ISearchService.registerSearchResultProvider（search.ts:54）：按 scheme 登记，
    // 返回 IDisposable 精确撤销（searchService.ts:49-72 的 Map + toDisposable）。
    std::unique_ptr<base::IDisposable> registerSearchResultProvider(const QString &scheme, SearchProviderType type,
                                                                    ISearchResultProvider *provider);
    // 对位基准 ISearchService.clearCache（search.ts:53）：按 cacheKey 清理结果缓存。
    void clearCache(const QString &cacheKey = QString());

private:
    SearchService();
    // 按 type 取对应的 provider 表（对位 searchService.ts:50-61 三张 Map 的分支）。
    QHash<QString, ISearchResultProvider *> &providersFor(SearchProviderType type);

    // mutable：fileSearch/textSearch 为 const 契约（对位基准 ISearchService 的只读查询），
    // 但 provider 表查询与结果缓存填充需在 const 方法内完成，故标 mutable（C++ 承载差异，
    // 等价于基准 TS 在 const 语义下仍写 Map/缓存）。
    mutable QHash<QString, ISearchResultProvider *> m_fileProviders;
    mutable QHash<QString, ISearchResultProvider *> m_textProviders;
    mutable QHash<QString, ISearchResultProvider *> m_aiTextProviders;
    mutable QHash<QString, ISearchComplete> m_cache; // 对位基准缓存（clearCache 按 key 清理）
};

} // namespace nextpilot::plotscope::workbench
