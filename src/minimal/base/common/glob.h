// 对位基准 1.148.0 src/vs/base/common/glob.ts（commit 661626d0）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
//
// 逐成员对位清单（基准行号 → 本仓符号）：
//   :15 IRelativePattern、:32 IExpression、:36 getEmptyExpression、:40 SiblingClause、
//   :44 GLOBSTAR、:45 GLOB_SPLIT、:51 starsToRegExp、:66 splitGlobAware、:112 parseRegExp、
//   :260-:265 T1 到 T5、:267 ParsedPattern、:271 ParsedExpression、:273 IGlobOptions、
//   :288 IGlobOptionsInternal、:294 ParsedStringPattern、:302 ParsedExpressionPattern、
//   :309 CACHE、:311 FALSE、:315 NULL、:325 isEmptyPattern、:337 parsePattern、
//   :393 wrapRelativePattern、:424 trimForExclusions、:429 trivia1、:436 trivia2、:461 trivia3、
//   :500 trivia4and5、:525 toRegExp、:547 match、:566 parse、:602 EXCLUDE_EXCEPTION_PREFIX、
//   :603 VERSION_CONTROL_FOLDERS、:608 EXCLUDE_EXCEPTION_KEY_PATTERN、
//   :613 IParsedExcludeExpression、:648 isExcludeException、:656 escapeExcludeException、
//   :667 getExcludeExceptions、:691 getFoldersSkippedByExcludeExceptions、:701 expandBraces、
//   :719 withoutExcludeExceptions、:735 parseExcludeExpression、:789 IExcludeTreeEvaluator、
//   :795 IExcludeTreeEntry、:817 evaluateExcludeTreeEntry、:824 SegmentMatcher、
//   :826 parseSegmentMatchers、:850 hasGlobstarAlternative、:863 couldMatchBeneath、
//   :893 isRelativePattern、:902 getBasenameTerms、:906 getPathTerms、:910 parsedExpression、
//   :1041 parseExpressionPattern、:1082 aggregateBasenameMatches、:1142 patternsEquals。
//
// 承载差异（语言与运行期差异，非能力裁剪）：
//   1. 闭包挂元数据：基准的解析结果是「函数 + basenames/patterns/allBasenames/allPaths/
//      requiresSiblings 属性」。C++ 的函数对象不挂属性，落成同名的 ParsedStringPattern /
//      ParsedExpressionPattern 结构体：`match` 承载调用面，其余字段名照基准。
//   2. 返回类型 `string | null | Promise<string | null>`：同步两态落 std::optional<QString>
//      （命中回带匹配到的原始 pattern，nullopt 对位 null）。基准的 Promise 分支只在 hasSibling
//      返回 Promise 时出现；本仓 hasSibling 落同步 std::function<bool(const QString &)>，
//      匹配路径上不产生 Promise。未实现：基准 isThenable(result) ? result.then(...) 的等待链
//      （:767、:947、:1012、:1067），需调用方在 future settle 后重入匹配；判定本身按基准保留，
//      见 glob.cpp 的 isThenable。
//   3. isThenable（async.ts:190，本文件唯一跨文件依赖）：只为「对象非空且有可调用的 then」
//      这一个判定，不搬 async.h 整组原语。本仓 Promise 承载是 std::shared_future<T>
//      （同 base/common/cache.h 的映射），于是判定落成 future 有效。
//   4. RegExp → QRegularExpression：JS 无 m 标志的 ^...$ 整串锚定落 \A(?:...)\z；'i' 标志落
//      CaseInsensitiveOption；test() 落 match().hasMatch()。
//   5. FALSE(:311) 与 NULL(:315) 是两个函数身份哨兵，C++ 无法比较函数身份，折叠成
//      「callable 为空即永不匹配」，由 isEmptyPattern 判空。
//   6. 索引签名 IExpression 落 std::map<QString, std::variant<bool, SiblingClause>>；
//      Array<string> 落 std::vector<QString>；Set 落 std::set；evaluateExcludeTreeEntry 的
//      匿名返回对象 { isExcluded, isVisited } 落 std::pair（first = isExcluded）。
//   7. typeof path === 'string' 这类 JS 运行期类型守卫在静态类型下不存在，逐处省略。
//   8. CACHE 是文件级单例 LRUCache，与基准一样不加锁（基准单线程），跨线程调用需调用方加锁。
//   9. IGlobOptions.ignoreCase 保留基准的三态（未给 / true / false）：未给时 equals 与 endsWith
//      按大小写敏感、isEqualOrParent 按 !isLinux（基准 :353、:358）。
#pragma once

#include "base/common/arrays.h"
#include "base/common/charCode.h"
#include "base/common/extpath.h"
#include "base/common/path.h"
#include "base/common/platform.h"
#include "base/common/strings.h"

#include <QString>

#include <functional>
#include <map>
#include <optional>
#include <set>
#include <utility>
#include <variant>
#include <vector>

namespace nextpilot::plotscope::base {

// 对位 glob.ts:15 IRelativePattern。
struct IRelativePattern
{
    QString base;    // :20 相对匹配的基准文件路径
    QString pattern; // :29 相对 base 的文件 glob，例如 `*.{ts,js}`
};

// 对位 glob.ts:40 SiblingClause。
struct SiblingClause
{
    QString when; // :41
};

// 对位 glob.ts:32 IExpression：`{ [pattern: string]: boolean | SiblingClause }`。
// 承载差异：JS 索引签名落 std::map（键序不参与匹配语义，基准只做并集与逐项过滤）。
using IExpression = std::map<QString, std::variant<bool, SiblingClause>>;

// 对位 glob.ts:36 getEmptyExpression：基准 Object.create(null) 的空表达式。
inline IExpression getEmptyExpression() { return IExpression{}; }

// 对位 glob.ts:44 GLOBSTAR / :45 GLOB_SPLIT。
inline const QString GLOBSTAR = QStringLiteral("**");
inline const QString GLOB_SPLIT = QStringLiteral("/");

// 对位 glob.ts:273 IGlobOptions。
struct IGlobOptions
{
    bool trimForExclusions = false; // :280 为遍历期排除做简化，遍历外不可用
    // :285 `ignoreCase?: boolean`：未给与 false 在 isEqualOrParent 上不等价，故保留三态。
    std::optional<bool> ignoreCase;
};

// 对位 glob.ts:288 IGlobOptionsInternal：把大小写相关的三个比较原语定死。
struct IGlobOptionsInternal : IGlobOptions
{
    std::function<bool(const QString &a, const QString &b)> equals;                     // :289
    std::function<bool(const QString &str, const QString &candidate)> endsWith;         // :290
    std::function<bool(const QString &base, const QString &candidate)> isEqualOrParent; // :291
};

// 对位 glob.ts:294 ParsedStringPattern：可调用的解析结果 + 可挂元数据。
struct ParsedStringPattern
{
    // 基准是结构化类型，运行期靠属性判定类型；C++ 用派生区分 sibling 模式，
    // 聚合表里要能安全还原派生类型，故给虚析构。
    virtual ~ParsedStringPattern() = default;

    // 对位 `(path, basename?) => string | null | Promise<string | null>` 的同步两态。
    std::function<std::optional<QString>(const QString &path, const std::optional<QString> &basename)> match;

    std::vector<QString> basenames;    // :296
    std::vector<QString> patterns;     // :297
    std::vector<QString> allBasenames; // :298
    std::vector<QString> allPaths;     // :299

    // 对位 FALSE(:311) / NULL(:315) 哨兵：callable 为空即永不匹配（承载差异见文件头）。
    bool isEmpty() const { return !match; }
};

// 对位 glob.ts:302 ParsedExpressionPattern：在 ParsedStringPattern 的两参数调用面之上多一条
// sibling 判定入口，对位基准的四参数调用面。
struct ParsedExpressionPattern : ParsedStringPattern
{
    std::function<std::optional<QString>(const QString &path, const std::optional<QString> &basename,
                                         const std::optional<QString> &name,
                                         const std::function<bool(const QString &name)> &hasSibling)>
        matchWithSiblings;

    bool requiresSiblings = false; // :304
};

// 对位 glob.ts:267 `export type ParsedPattern = (path, basename?) => boolean`。
// 承载差异：基准把 allBasenames/allPaths 挂在函数上（:585、:589），C++ 用同名字段承载。
struct ParsedPattern
{
    std::function<bool(const QString &path, const std::optional<QString> &basename)> matches;

    std::vector<QString> allBasenames;
    std::vector<QString> allPaths;

    bool isEmpty() const { return !matches; }
};

// 对位 glob.ts:271 `export type ParsedExpression = (path, basename?, hasSibling?) =>
// string | null | Promise<string | null>`（命中回带匹配到的 pattern）。
struct ParsedExpression
{
    std::function<std::optional<QString>(const QString &path, const std::optional<QString> &basename,
                                         const std::function<bool(const QString &name)> &hasSibling)>
        matches;

    std::vector<QString> allBasenames;
    std::vector<QString> allPaths;

    bool isEmpty() const { return !matches; }
};

// 对位 glob.ts:66 splitGlobAware：按 splitChar 切段，但 `{}` 与 `[]` 内不切。
std::vector<QString> splitGlobAware(const QString &pattern, const QString &splitChar);

// 对位 glob.ts:325 isEmptyPattern：解析结果是否永不匹配（基准的 FALSE 与 NULL）。
bool isEmptyPattern(const ParsedPattern &pattern);
bool isEmptyPattern(const ParsedExpression &expression);

// 对位 glob.ts:547 match：简化 glob 匹配。
// 基准重载 1 `match(pattern: string | IRelativePattern, path, options?)`。
bool match(const QString &pattern, const QString &path, const IGlobOptions &options = {});
bool match(const IRelativePattern &pattern, const QString &path, const IGlobOptions &options = {});
// 基准重载 2 `match(expression: IExpression, path, options?)`。
bool match(const IExpression &expression, const QString &path, const IGlobOptions &options = {});

// 对位 glob.ts:566 parse，重载对应同上。
ParsedPattern parse(const QString &pattern, const IGlobOptions &options = {});
ParsedPattern parse(const IRelativePattern &pattern, const IGlobOptions &options = {});
ParsedExpression parse(const IExpression &expression, const IGlobOptions &options = {});

// 对位 glob.ts:602 EXCLUDE_EXCEPTION_PREFIX / :603 VERSION_CONTROL_FOLDERS /
// :608 EXCLUDE_EXCEPTION_KEY_PATTERN（基准是给 JSON schema 用的正则源串，此处同形保留）。
inline const QString EXCLUDE_EXCEPTION_PREFIX = QStringLiteral("!");
inline const std::vector<QString> VERSION_CONTROL_FOLDERS = {QStringLiteral(".git"), QStringLiteral(".svn"),
                                                             QStringLiteral(".hg"), QStringLiteral(".jj")};
inline const QString EXCLUDE_EXCEPTION_KEY_PATTERN = QStringLiteral("\\A\\s*!");

// 对位 glob.ts:613 IParsedExcludeExpression：带 `!` 前缀例外的排除表达式解析结果。
struct IParsedExcludeExpression
{
    // :619 与 parse 同义，但被例外覆盖的路径永不命中。
    ParsedExpression matches;
    // :624 只看排除模式，忽略例外。
    ParsedExpression matchesExclude;
    // :629 已启用例外的模式（去掉前导 `!`）。
    std::vector<QString> exceptions;
    // :635 路径或其父目录是否命中例外（版本控制目录内的路径不算例外）。
    std::function<bool(const QString &path, const std::optional<QString> &basename)> isExcepted;
    // :642 例外是否可能命中该目录之下，决定被排除的目录是否还要遍历。
    std::function<bool(const QString &folderPath)> couldExceptionMatchBeneath;
};

// 对位 glob.ts:648 isExcludeException。
bool isExcludeException(const QString &pattern);

// 对位 glob.ts:656 escapeExcludeException：把字面 `!` 开头的模式改写成 `{!}` 前缀。
QString escapeExcludeException(const QString &pattern);

// 对位 glob.ts:667 getExcludeExceptions。
std::vector<QString> getExcludeExceptions(const std::optional<IExpression> &expression);

// 对位 glob.ts:691 getFoldersSkippedByExcludeExceptions。
std::vector<QString> getFoldersSkippedByExcludeExceptions(const std::vector<QString> &exceptions);

// 对位 glob.ts:719 withoutExcludeExceptions。
IExpression withoutExcludeExceptions(const IExpression &expression);

// 对位 glob.ts:735 parseExcludeExpression。
IParsedExcludeExpression parseExcludeExpression(const IExpression &expression, const IGlobOptions &options = {});

// 对位 glob.ts:789 IExcludeTreeEvaluator：遍历目录树所需的排除判定面。
struct IExcludeTreeEvaluator
{
    std::function<std::optional<QString>(const QString &path, const std::optional<QString> &basename,
                                         const std::function<bool(const QString &name)> &hasSibling)>
        matchesExclude;                                                                          // :790
    std::function<bool(const QString &path, const std::optional<QString> &basename)> isExcepted; // :791
    std::function<bool(const QString &folderPath)> couldExceptionMatchBeneath;                   // :792
};

// 对位 glob.ts:795 IExcludeTreeEntry：遍历中的一条目录项。
struct IExcludeTreeEntry
{
    QString path;                                        // :797
    std::optional<QString> basename;                     // :798
    bool isDirectory = false;                            // :799
    bool isParentExcluded = false;                       // :803 父目录（按其自身求值）是否被排除
    std::function<bool()> isHidden;                      // :808 排除模式之外的原因（如 ignore 文件）是否隐藏该项
    std::function<bool(const QString &name)> hasSibling; // :810
};

// 对位 glob.ts:817 evaluateExcludeTreeEntry：返回 { isExcluded, isVisited }。
// 承载差异：C++ 无匿名返回对象，落 std::pair，first = isExcluded、second = isVisited。
std::pair<bool, bool> evaluateExcludeTreeEntry(const IExcludeTreeEvaluator &evaluator, const IExcludeTreeEntry &entry);

// 对位 glob.ts:824 `type SegmentMatcher = typeof GLOBSTAR | ((segment: string) => boolean)`。
// 承载差异：字符串字面量分支落 std::monostate（即 GLOBSTAR 分支），函数分支落 std::function。
using SegmentMatcher = std::variant<std::monostate, std::function<bool(const QString &segment)>>;

// 对位 glob.ts:826 parseSegmentMatchers。
std::vector<SegmentMatcher> parseSegmentMatchers(const QString &pattern, bool ignoreCase);

// 对位 glob.ts:850 hasGlobstarAlternative。
bool hasGlobstarAlternative(const QString &segment);

// 对位 glob.ts:863 couldMatchBeneath。
bool couldMatchBeneath(const std::vector<SegmentMatcher> &matchers, const std::vector<QString> &folderSegments);

// 对位 glob.ts:893 isRelativePattern：基准按 `base`/`pattern` 两个字符串字段做运行期判定。
// 承载差异：C++ 由重载在编译期分派（QString 与 IRelativePattern 两套 match/parse），
// 运行期判定无调用方，故不搬。
//
// 对位 glob.ts:902 getBasenameTerms / :906 getPathTerms。
std::vector<QString> getBasenameTerms(const ParsedPattern &patternOrExpression);
std::vector<QString> getBasenameTerms(const ParsedExpression &patternOrExpression);
std::vector<QString> getPathTerms(const ParsedPattern &patternOrExpression);
std::vector<QString> getPathTerms(const ParsedExpression &patternOrExpression);

// 对位 glob.ts:1142 patternsEquals：只用于 pattern 变化时重置 watcher，不做大小写不敏感比较。
bool patternsEquals(const std::optional<std::vector<std::variant<QString, IRelativePattern>>> &patternsA,
                    const std::optional<std::vector<std::variant<QString, IRelativePattern>>> &patternsB);

} // namespace nextpilot::plotscope::base
