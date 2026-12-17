#pragma once

// 对位 VSCode `vs/workbench/services/search/common/search.ts`（1.148.0）的查询/结果契约：
// SearchProviderType（:60）/ QueryType（:161）/ IPatternInfo（:213 附近）/ ISearchQuery（:92-）/
// IFileMatch / ISearchComplete / ISearchResultProvider（:66）。
// 搜索服务实现（本仓 SearchService，对位 searchService.ts）在 searchService.h；本文件只放契约。
//
// C++ 承载差异（合法例外）：
//   - URI → QString；glob.IExpression → 字符串（语言差异）。
//   - TS 判别联合（ICommonQueryProps / IFileQueryProps / ITextQueryProps）收敛为单结构 ISearchQuery，
//     以 type 判别（不为每个 props 造同名 C++ 类型）。
//   - 基准 IFileMatch 的 results（ITextSearchResult[]）在 C++ 合并为一条命中的
//     resource + previewText + lineNumber（本仓无 ITextSearchResult 文件；结果语义一致）。

#include <QList>
#include <QString>
#include <QStringList>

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

// 对位基准 IFileMatch（search.ts）：一条文件命中。
// 基准 results: ITextSearchResult[]（textSearchResults.ts）在 C++ 合并进本结构：
// previewText 为命中行预览、lineNumber 为 1 基行号（0 = 文件级命中、无行号）。
struct IFileMatch
{
    QString resource;    // 文件 URI（QString 承载）
    QString previewText; // 命中行预览（文本搜索）
    int lineNumber = 0;  // 1-based，0 = 文件命中无行号
};

// 对位基准 ISearchComplete（search.ts）：一次搜索的完成结果。
struct ISearchComplete
{
    QList<IFileMatch> results;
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

} // namespace nextpilot::plotscope::workbench
