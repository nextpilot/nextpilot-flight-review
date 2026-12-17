// 对位基准 1.148.0 src/vs/base/common/glob.ts（commit 661626d0）。成员对位清单与承载差异
// 见 glob.h 文件头；本文件只承载基准里的非导出实现与导出函数体。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#include "base/common/glob.h"

#include "base/common/map.h"

#include <QRegularExpression>
#include <QStringList>

#include <algorithm>
#include <future>
#include <memory>
#include <string>

namespace nextpilot::plotscope::base {

namespace {

// 对位 glob.ts:47 PATH_REGEX / :48 NO_PATH_REGEX。
const QString PATH_REGEX = QStringLiteral("[/\\\\]");     // 任意斜杠或反斜杠
const QString NO_PATH_REGEX = QStringLiteral("[^/\\\\]"); // 任意非斜杠非反斜杠

// 对位 glob.ts:260-:265 T1 到 T5：只做 String#endsWith / 等值判定的平凡模式。
// 承载差异：JS 无 m 标志的 `^...$` 落 \A...\z（QRegularExpression 的 ^/$ 在 PCRE 下可匹配串内换行边界）。
const QRegularExpression T1(QStringLiteral("\\A\\*\\*/\\*\\.[\\w.-]+\\z")); // **/*.something
const QRegularExpression T2(QStringLiteral("\\A\\*\\*/([\\w.-]+)/?\\z"));   // **/something
const QRegularExpression T3(QStringLiteral("\\A\\{\\*\\*/\\*?[\\w.-]+/?(,\\*\\*/\\*?[\\w.-]+/?)*\\}\\z"));
const QRegularExpression T3_2(QStringLiteral(
    "\\A\\{\\*\\*/\\*?[\\w.-]+(/(\\*\\*)?)?(,\\*\\*/\\*?[\\w.-]+(/(\\*\\*)?)?)*\\}\\z")); // T3 加可选 /** 尾
const QRegularExpression T4(QStringLiteral("\\A\\*\\*((/[\\w.-]+)+)/?\\z"));              // **/something/else
const QRegularExpression T5(QStringLiteral("\\A([\\w.-]+(/[\\w.-]+)*)/?\\z"));            // something/else

// 对位 async.ts:190 `isThenable(obj)`：对象非空且有可调用的 `then` 即 thenable。
// 承载差异：C++ 的值类型不挂方法，「有 then」只能由类型本身表达；本仓以 std::shared_future<T>
// 承载基准 `Promise<T>`（与 base/common/cache.h 同一映射），于是判定落成「future 有效」。
// glob 的异步来源只有 hasSibling，其 C++ 落同步 std::function，匹配路径上不产生 Promise，
// 故本判定在 glob 内部走不到；按基准保留分支结构，供 future settle 后重入的调用方使用。
template <typename T> bool isThenable(const std::shared_future<T> &thenable) { return thenable.valid(); }

// 对位 JS `String.prototype.trimStart()`：只去开头空白，尾部原样保留。
QString trimStart(const QString &value)
{
    int index = 0;
    while (index < value.size() && value.at(index).isSpace())
        ++index;
    return value.mid(index);
}

// 对位 glob.ts:309 `const CACHE = new LRUCache<string, ParsedStringPattern>(10000)`。
LRUCache<QString, std::shared_ptr<ParsedStringPattern>> &CACHE()
{
    static LRUCache<QString, std::shared_ptr<ParsedStringPattern>> cache(10000); // 上限 10000 条
    return cache;
}

// 解析产物在内部以 shared_ptr 流转：ParsedExpressionPattern 派生自 ParsedStringPattern，
// 按值存放会切掉 sibling 入口。
using ParsedPatterns = std::vector<std::shared_ptr<ParsedStringPattern>>;

std::vector<QString> expandBraces(const QString &pattern); // :701

// 前向声明：基准是模块级提升的函数，C++ 需显式前置。
QString starsToRegExp(int starCount, bool isLastPattern = false);
QString parseRegExp(const QString &pattern);
QString trimForExclusions(const QString &pattern, const IGlobOptions &options);
ParsedStringPattern parsePattern(const std::variant<QString, IRelativePattern> &arg1, const IGlobOptions &options,
                                 const std::optional<QString> &cacheKey = std::nullopt);
ParsedStringPattern wrapRelativePattern(const std::shared_ptr<ParsedStringPattern> &parsedPattern,
                                        const std::variant<QString, IRelativePattern> &arg2,
                                        const IGlobOptionsInternal &options);
ParsedStringPattern toRegExp(const QString &pattern, const IGlobOptionsInternal &options);
ParsedStringPattern trivia1(const QString &base, const QString &pattern, const IGlobOptionsInternal &options);
ParsedStringPattern trivia2(const QString &base, const QString &pattern, const IGlobOptionsInternal &options);
ParsedStringPattern trivia3(const QString &pattern, const IGlobOptionsInternal &options);
ParsedStringPattern trivia4and5(const QString &targetPath, const QString &pattern, bool matchPathEnds,
                                const IGlobOptionsInternal &options);
ParsedPatterns aggregateBasenameMatches(const ParsedPatterns &parsedPatterns, const std::optional<QString> &result,
                                        const std::optional<bool> &ignoreCase);
std::shared_ptr<ParsedStringPattern> parseExpressionPattern(const QString &pattern,
                                                            const std::variant<bool, SiblingClause> &value,
                                                            const IGlobOptions &options);
ParsedExpression parsedExpression(const IExpression &expression, const IGlobOptions &options);

// 对位 glob.ts:51 starsToRegExp：按星号个数生成正则片段。
QString starsToRegExp(int starCount, bool isLastPattern)
{
    switch (starCount)
    {
        case 0: return QString();
        case 1:
            // 1 个星号匹配除路径分隔符外的任意多字符，非贪婪
            return NO_PATH_REGEX + QStringLiteral("*?");
        default:
            // 匹配 (路径分隔符 或 非分隔符后接路径分隔符) 零到多次；作为最后一个模式时还匹配
            // 「路径分隔符后接非分隔符」。分组不捕获，整体非贪婪。
            return QStringLiteral("(?:") + PATH_REGEX + QLatin1Char('|') + NO_PATH_REGEX + QLatin1Char('+') +
                   PATH_REGEX +
                   (isLastPattern ? QLatin1Char('|') + PATH_REGEX + NO_PATH_REGEX + QLatin1Char('+') : QString()) +
                   QStringLiteral(")*?");
    }
}

// 对位 glob.ts:112 parseRegExp：把 glob 模式段编译成正则源串。
QString parseRegExp(const QString &pattern)
{
    if (pattern.isEmpty())
        return QString();

    QString regEx;

    // 按斜杠切段
    const std::vector<QString> segments = splitGlobAware(pattern, GLOB_SPLIT);
    const int segmentCount = static_cast<int>(segments.size());

    // 特例：整串只有 globstar
    bool onlyGlobStars = true;
    for (const QString &segment : segments)
    {
        if (segment != GLOBSTAR)
        {
            onlyGlobStars = false;
            break;
        }
    }

    if (onlyGlobStars)
    {
        regEx = QStringLiteral(".*");
    }
    // 逐段构造正则
    else
    {
        bool previousSegmentWasGlobStar = false;
        for (int index = 0; index < segmentCount; ++index)
        {
            const QString &segment = segments[static_cast<size_t>(index)];

            // globstar 单独处理
            if (segment == GLOBSTAR)
            {
                // 连续多个 globstar 只按第一个算
                if (!previousSegmentWasGlobStar)
                    regEx += starsToRegExp(2, index == segmentCount - 1);
            }
            // 其它段
            else
            {
                bool inBraces = false;
                QString braceVal;

                bool inBrackets = false;
                QString bracketVal;

                for (const QChar ch : segment)
                {
                    // 支持花括号展开
                    if (ch != QLatin1Char('}') && inBraces)
                    {
                        braceVal += ch;
                        continue;
                    }

                    // 支持字符区间。`]` 只允许作为区间首位出现，用来匹配字面 `]`
                    if (inBrackets && (ch != QLatin1Char(']') || bracketVal.isEmpty()))
                    {
                        QString res;
                        if (ch == QLatin1Char('-'))
                            res = QString(ch); // range operator
                        else if ((ch == QLatin1Char('^') || ch == QLatin1Char('!')) && bracketVal.isEmpty())
                            res = QStringLiteral("^"); // negation operator，仅区间首位有效
                        else if (QString(ch) == GLOB_SPLIT)
                            res = QString(); // 字符区间内不允许路径分隔符
                        else
                            res = foundation::strings::escapeRegExpCharacters(QString(ch)); // 其它一律转义

                        bracketVal += res;
                        continue;
                    }

                    if (ch == QLatin1Char('{'))
                    {
                        inBraces = true;
                        continue;
                    }

                    if (ch == QLatin1Char('['))
                    {
                        inBrackets = true;
                        continue;
                    }

                    if (ch == QLatin1Char('}'))
                    {
                        const std::vector<QString> choices = splitGlobAware(braceVal, QStringLiteral(","));

                        // {foo,bar} => (?:foo|bar)
                        QString braceRegExp = QStringLiteral("(?:");
                        for (size_t choiceIndex = 0; choiceIndex < choices.size(); ++choiceIndex)
                        {
                            if (choiceIndex > 0)
                                braceRegExp += QLatin1Char('|');
                            braceRegExp += parseRegExp(choices[choiceIndex]);
                        }
                        braceRegExp += QLatin1Char(')');

                        regEx += braceRegExp;

                        inBraces = false;
                        braceVal.clear();
                        continue;
                    }

                    if (ch == QLatin1Char(']'))
                    {
                        regEx += QLatin1Char('[') + bracketVal + QLatin1Char(']');

                        inBrackets = false;
                        bracketVal.clear();
                        continue;
                    }

                    if (ch == QLatin1Char('?'))
                    {
                        regEx += NO_PATH_REGEX; // 1 个 ? 匹配除路径分隔符外的单字符
                        continue;
                    }

                    if (ch == QLatin1Char('*'))
                    {
                        regEx += starsToRegExp(1);
                        continue;
                    }

                    regEx += foundation::strings::escapeRegExpCharacters(QString(ch));
                }

                // 段尾：把切分用的 `/` 补进正则，但下一段是「唯一的 globstar」时不补。
                // 例如 some/**/*.js 要让 some 后的 `/` 参与匹配，否则叫 something 的目录也会命中。
                if (index < segmentCount - 1 &&                              // 后面还有段
                    (segments[static_cast<size_t>(index) + 1] != GLOBSTAR || // 下一段不是 **，或
                     index + 2 < segmentCount))                              // 下一段是 ** 但后面还有段
                {
                    regEx += PATH_REGEX;
                }
            }

            previousSegmentWasGlobStar = (segment == GLOBSTAR);
        }
    }

    return regEx;
}

// 对位 glob.ts:424 trimForExclusions：为遍历期排除去掉 `/**` 尾（尾部 `/` 随后由匹配逻辑丢掉）。
QString trimForExclusions(const QString &pattern, const IGlobOptions &options)
{
    return options.trimForExclusions && pattern.endsWith(QStringLiteral("/**")) ? pattern.left(pattern.size() - 2)
                                                                                : pattern;
}

// 对位 glob.ts:429 trivia1：常见模式 **/*.txt 只需 endsWith 判定。
ParsedStringPattern trivia1(const QString &base, const QString &pattern, const IGlobOptionsInternal &options)
{
    ParsedStringPattern parsedPattern;
    parsedPattern.match = [base, pattern, endsWith = options.endsWith](const QString &path,
                                                                       const std::optional<QString> &) {
        return endsWith(path, base) ? std::optional<QString>(pattern) : std::nullopt;
    };
    return parsedPattern;
}

// 对位 glob.ts:436 trivia2：常见模式 **/some.txt 只需基名判定。
ParsedStringPattern trivia2(const QString &base, const QString &pattern, const IGlobOptionsInternal &options)
{
    const QString slashBase = QStringLiteral("/") + base;
    const QString backslashBase = QStringLiteral("\\") + base;

    ParsedStringPattern parsedPattern;
    parsedPattern.match = [base, pattern, slashBase, backslashBase, options](const QString &path,
                                                                             const std::optional<QString> &basename) {
        if (basename && !basename->isEmpty())
            return options.equals(*basename, base) ? std::optional<QString>(pattern) : std::nullopt;

        return options.equals(path, base) || options.endsWith(path, slashBase) || options.endsWith(path, backslashBase)
                   ? std::optional<QString>(pattern)
                   : std::nullopt;
    };

    const std::vector<QString> basenames = {base};
    parsedPattern.basenames = basenames;
    parsedPattern.patterns = {pattern};
    parsedPattern.allBasenames = basenames;

    return parsedPattern;
}

// 对位 glob.ts:461 trivia3：常见模式的重复 {**/*.txt,**/*.png}。
ParsedStringPattern trivia3(const QString &pattern, const IGlobOptionsInternal &options)
{
    ParsedPatterns collected;
    const QString braceInner = pattern.mid(1, pattern.size() - 2);
    for (const QString &part : braceInner.split(QLatin1Char(',')))
    {
        ParsedStringPattern parsed = parsePattern(std::variant<QString, IRelativePattern>(part), options);
        if (!parsed.isEmpty())
            collected.push_back(std::make_shared<ParsedStringPattern>(std::move(parsed)));
    }

    const ParsedPatterns parsedPatterns =
        aggregateBasenameMatches(collected, std::optional<QString>(pattern), options.ignoreCase);

    const size_t patternsLength = parsedPatterns.size();
    if (patternsLength == 0)
        return ParsedStringPattern{};

    if (patternsLength == 1)
        return *parsedPatterns[0];

    ParsedStringPattern parsedPattern;
    parsedPattern.match = [parsedPatterns, pattern](const QString &path, const std::optional<QString> &basename) {
        for (const std::shared_ptr<ParsedStringPattern> &candidate : parsedPatterns)
        {
            if (candidate->match(path, basename))
                return std::optional<QString>(pattern);
        }

        return std::optional<QString>();
    };

    for (const std::shared_ptr<ParsedStringPattern> &candidate : parsedPatterns)
    {
        if (!candidate->allBasenames.empty())
        {
            parsedPattern.allBasenames = candidate->allBasenames;
            break;
        }
    }

    std::vector<QString> allPaths;
    for (const std::shared_ptr<ParsedStringPattern> &candidate : parsedPatterns)
        allPaths.insert(allPaths.end(), candidate->allPaths.begin(), candidate->allPaths.end());
    if (!allPaths.empty())
        parsedPattern.allPaths = allPaths;

    return parsedPattern;
}

// 对位 glob.ts:500 trivia4and5：**/something/else 只需 endsWith，something/else 只需等值。
ParsedStringPattern trivia4and5(const QString &targetPath, const QString &pattern, bool matchPathEnds,
                                const IGlobOptionsInternal &options)
{
    const bool usingPosixSep = (foundation::path::sep == foundation::path::posix.sep);
    // 基准 targetPath.replace(ALL_FORWARD_SLASHES, sep)：全部正斜杠换成平台分隔符。
    const QString nativePath =
        usingPosixSep ? targetPath : QString(targetPath).replace(QLatin1Char('/'), foundation::path::sep);
    const QString nativePathEnd = foundation::path::sep + nativePath;
    const QString targetPathEnd = foundation::path::posix.sep + targetPath;

    ParsedStringPattern parsedPattern;
    if (matchPathEnds)
    {
        parsedPattern.match = [pattern, nativePath, nativePathEnd, targetPath, targetPathEnd, usingPosixSep,
                               options](const QString &path, const std::optional<QString> &) {
            const bool nativeHit = options.equals(path, nativePath) || options.endsWith(path, nativePathEnd);
            const bool posixHit =
                !usingPosixSep && (options.equals(path, targetPath) || options.endsWith(path, targetPathEnd));
            return nativeHit || posixHit ? std::optional<QString>(pattern) : std::nullopt;
        };
    }
    else
    {
        parsedPattern.match = [pattern, nativePath, targetPath, usingPosixSep,
                               options](const QString &path, const std::optional<QString> &) {
            return options.equals(path, nativePath) || (!usingPosixSep && options.equals(path, targetPath))
                       ? std::optional<QString>(pattern)
                       : std::nullopt;
        };
    }

    parsedPattern.allPaths = {(matchPathEnds ? QStringLiteral("*/") : QStringLiteral("./")) + targetPath};

    return parsedPattern;
}

// 对位 glob.ts:525 toRegExp：整串锚定匹配。
ParsedStringPattern toRegExp(const QString &pattern, const IGlobOptionsInternal &options)
{
    // 基准 `new RegExp('^' + parseRegExp(pattern) + '$', ignoreCase ? 'i' : undefined)`。
    const QRegularExpression regExp(QStringLiteral("\\A(?:") + parseRegExp(pattern) + QStringLiteral(")\\z"),
                                    options.ignoreCase.value_or(false) ? QRegularExpression::CaseInsensitiveOption
                                                                       : QRegularExpression::NoPatternOption);

    // 基准 catch 分支：正则非法等价于永不匹配
    if (!regExp.isValid())
        return ParsedStringPattern{};

    ParsedStringPattern parsedPattern;
    parsedPattern.match = [regExp, pattern](const QString &path, const std::optional<QString> &) {
        return regExp.match(path).hasMatch() ? std::optional<QString>(pattern) : std::nullopt;
    };
    return parsedPattern;
}

// 对位 glob.ts:337 parsePattern：平凡模式先行，其余编译成正则；结果进 CACHE。
ParsedStringPattern parsePattern(const std::variant<QString, IRelativePattern> &arg1, const IGlobOptions &options,
                                 const std::optional<QString> &cacheKey)
{
    const bool isString = std::holds_alternative<QString>(arg1);
    if (isString && std::get<QString>(arg1).isEmpty())
        return ParsedStringPattern{}; // 基准 NULL 哨兵

    // 处理相对模式
    QString pattern = isString ? std::get<QString>(arg1) : std::get<IRelativePattern>(arg1).pattern;

    // 去首尾空白
    pattern = pattern.trimmed();

    const bool ignoreCase = options.ignoreCase.value_or(false);
    IGlobOptionsInternal internalOptions;
    internalOptions.trimForExclusions = options.trimForExclusions;
    internalOptions.ignoreCase = options.ignoreCase;
    internalOptions.equals =
        ignoreCase ? std::function<bool(const QString &, const QString &)>(foundation::strings::equalsIgnoreCase)
                   : std::function<bool(const QString &, const QString &)>(
                         [](const QString &a, const QString &b) { return a == b; });
    internalOptions.endsWith =
        ignoreCase ? std::function<bool(const QString &, const QString &)>(foundation::strings::endsWithIgnoreCase)
                   : std::function<bool(const QString &, const QString &)>(
                         [](const QString &str, const QString &candidate) { return str.endsWith(candidate); });
    // 基准 `options.ignoreCase ?? !isLinux`：未给 ignoreCase 时非 Linux 上按大小写不敏感。
    internalOptions.isEqualOrParent = [equalsIgnoreCase = ignoreCase || !foundation::platform::isLinux](
                                          const QString &base, const QString &candidate) {
        return foundation::isEqualOrParent(base, candidate, equalsIgnoreCase);
    };

    // 查缓存
    const QString patternKey = (cacheKey ? QStringLiteral("custom:") + *cacheKey
                                         : QStringLiteral("default:") + (ignoreCase ? pattern.toLower() : pattern)) +
                               QLatin1Char('_') +
                               (options.trimForExclusions ? QStringLiteral("true") : QStringLiteral("false")) +
                               QLatin1Char('_') + (ignoreCase ? QStringLiteral("true") : QStringLiteral("false"));

    if (std::optional<std::shared_ptr<ParsedStringPattern>> cached = CACHE().get(patternKey); cached)
        return wrapRelativePattern(*cached, arg1, internalOptions);

    const QString trimmed = trimForExclusions(pattern, options);
    ParsedStringPattern parsedPattern;

    if (T1.match(pattern).hasMatch())
    {
        // 常见模式 **/*.txt 只需 endsWith
        parsedPattern = trivia1(pattern.mid(4), pattern, internalOptions);
    }
    else if (const QRegularExpressionMatch t2 = T2.match(trimmed); t2.hasMatch())
    {
        // 常见模式 **/some.txt 只需基名判定
        parsedPattern = trivia2(t2.captured(1), pattern, internalOptions);
    }
    else if ((options.trimForExclusions ? T3_2 : T3).match(pattern).hasMatch())
    {
        // 常见模式的重复
        parsedPattern = trivia3(pattern, internalOptions);
    }
    else if (const QRegularExpressionMatch t4 = T4.match(trimmed); t4.hasMatch())
    {
        // 常见模式 **/something/else 只需 endsWith
        parsedPattern = trivia4and5(t4.captured(1).mid(1), pattern, true, internalOptions);
    }
    else if (const QRegularExpressionMatch t5 = T5.match(trimmed); t5.hasMatch())
    {
        // 常见模式 something/else 只需等值
        parsedPattern = trivia4and5(t5.captured(1), pattern, false, internalOptions);
    }
    else
    {
        parsedPattern = toRegExp(pattern, internalOptions);
    }

    // 写缓存
    const std::shared_ptr<ParsedStringPattern> stored = std::make_shared<ParsedStringPattern>(std::move(parsedPattern));
    CACHE().set(patternKey, stored);

    return wrapRelativePattern(stored, arg1, internalOptions);
}

// 对位 glob.ts:393 wrapRelativePattern：相对模式先判 base 是否为 path 的父目录，再在剩余路径上匹配。
ParsedStringPattern wrapRelativePattern(const std::shared_ptr<ParsedStringPattern> &parsedPattern,
                                        const std::variant<QString, IRelativePattern> &arg2,
                                        const IGlobOptionsInternal &options)
{
    if (std::holds_alternative<QString>(arg2))
        return *parsedPattern;

    const IRelativePattern relativePattern = std::get<IRelativePattern>(arg2);

    ParsedStringPattern wrappedPattern;
    wrappedPattern.match = [parsedPattern, relativePattern, options](const QString &path,
                                                                     const std::optional<QString> &basename) {
        if (!options.isEqualOrParent(path, relativePattern.base))
            return std::optional<QString>(); // base 不是 path 的父目录，跳过 glob 匹配

        // 已确认 base 是 path 的父目录，去掉 base 前缀只在剩余路径上匹配。
        // base 可能以路径分隔符结尾（基准 :408 的 issue 引用），故 ltrim 掉多余分隔符。
        return parsedPattern->match(
            foundation::strings::ltrim(path.mid(relativePattern.base.size()), foundation::path::sep), basename);
    };

    // 保留关联元数据
    wrappedPattern.allBasenames = parsedPattern->allBasenames;
    wrappedPattern.allPaths = parsedPattern->allPaths;
    wrappedPattern.basenames = parsedPattern->basenames;
    wrappedPattern.patterns = parsedPattern->patterns;

    return wrappedPattern;
}

// 对位 glob.ts:701 expandBraces：花括号组展开成各分支，花括号不嵌套。
std::vector<QString> expandBraces(const QString &pattern)
{
    const int start = pattern.indexOf(QLatin1Char('{'));
    const int end = start == -1 ? -1 : pattern.indexOf(QLatin1Char('}'), start);
    if (end == -1)
        return {pattern};

    const QString prefix = pattern.left(start);
    const std::vector<QString> alternatives =
        splitGlobAware(pattern.mid(start + 1, end - start - 1), QStringLiteral(","));
    const std::vector<QString> suffixes = expandBraces(pattern.mid(end + 1));

    const std::vector<QString> branches = alternatives.empty() ? std::vector<QString>{QString()} : alternatives;

    std::vector<QString> result;
    for (const QString &alternative : branches)
    {
        for (const QString &suffix : suffixes)
            result.push_back(prefix + alternative + suffix);
    }
    return result;
}

// 对位 glob.ts:1082 aggregateBasenameMatches：把多个基名模式合成一次基名查表。
ParsedPatterns aggregateBasenameMatches(const ParsedPatterns &parsedPatterns, const std::optional<QString> &result,
                                        const std::optional<bool> &ignoreCase)
{
    ParsedPatterns basenamePatterns;
    for (const std::shared_ptr<ParsedStringPattern> &parsedPattern : parsedPatterns)
    {
        if (!parsedPattern->basenames.empty())
            basenamePatterns.push_back(parsedPattern);
    }

    if (basenamePatterns.size() < 2)
        return parsedPatterns;

    std::vector<QString> basenames;
    for (const std::shared_ptr<ParsedStringPattern> &parsedPattern : basenamePatterns)
        basenames.insert(basenames.end(), parsedPattern->basenames.begin(), parsedPattern->basenames.end());

    std::vector<QString> patterns;
    if (result)
    {
        patterns.assign(basenames.size(), *result);
    }
    else
    {
        for (const std::shared_ptr<ParsedStringPattern> &parsedPattern : basenamePatterns)
            patterns.insert(patterns.end(), parsedPattern->patterns.begin(), parsedPattern->patterns.end());
    }

    const bool isIgnoreCase = ignoreCase.value_or(false);

    std::shared_ptr<ParsedStringPattern> aggregate = std::make_shared<ParsedStringPattern>();
    aggregate->match = [basenames, patterns, isIgnoreCase](const QString &path,
                                                           const std::optional<QString> &basename) {
        QString name = basename.value_or(QString());
        if (name.isEmpty())
        {
            int index = path.size();
            for (; index > 0; --index)
            {
                const auto ch = static_cast<foundation::CharCode>(path.at(index - 1).unicode());
                if (ch == foundation::CharCode::Slash || ch == foundation::CharCode::Backslash)
                    break;
            }

            name = path.mid(index);
        }

        int found = -1;
        for (size_t index = 0; index < basenames.size(); ++index)
        {
            const bool hit =
                isIgnoreCase ? foundation::strings::equalsIgnoreCase(basenames[index], name) : basenames[index] == name;
            if (hit)
            {
                found = static_cast<int>(index);
                break;
            }
        }

        return found != -1 ? std::optional<QString>(patterns[static_cast<size_t>(found)]) : std::optional<QString>();
    };

    aggregate->basenames = basenames;
    aggregate->patterns = patterns;
    aggregate->allBasenames = basenames;

    ParsedPatterns aggregatedPatterns;
    for (const std::shared_ptr<ParsedStringPattern> &parsedPattern : parsedPatterns)
    {
        if (parsedPattern->basenames.empty())
            aggregatedPatterns.push_back(parsedPattern);
    }
    aggregatedPatterns.push_back(aggregate);

    return aggregatedPatterns;
}

// 对位 glob.ts:1041 parseExpressionPattern：把表达式的一项编译成模式，sibling 子句多一条 sibling 入口。
std::shared_ptr<ParsedStringPattern> parseExpressionPattern(const QString &pattern,
                                                            const std::variant<bool, SiblingClause> &value,
                                                            const IGlobOptions &options)
{
    // value === false：该项被禁用
    if (std::holds_alternative<bool>(value) && !std::get<bool>(value))
        return nullptr;

    ParsedStringPattern parsedPattern =
        parsePattern(std::variant<QString, IRelativePattern>(pattern), options, pattern);
    if (parsedPattern.isEmpty())
        return nullptr;

    // 表达式项的取值是 boolean
    if (std::holds_alternative<bool>(value))
        return std::make_shared<ParsedStringPattern>(std::move(parsedPattern));

    // 表达式项的取值是 SiblingClause
    const QString when = std::get<SiblingClause>(value).when;

    std::shared_ptr<ParsedExpressionPattern> result = std::make_shared<ParsedExpressionPattern>();
    result->match = parsedPattern.match;
    result->basenames = parsedPattern.basenames;
    result->patterns = parsedPattern.patterns;
    result->allBasenames = parsedPattern.allBasenames;
    result->allPaths = parsedPattern.allPaths;
    result->matchWithSiblings = [parsedPattern, pattern,
                                 when](const QString &path, const std::optional<QString> &basename,
                                       const std::optional<QString> &name,
                                       const std::function<bool(const QString &name)> &hasSibling) {
        if (!hasSibling || !parsedPattern.match(path, basename))
            return std::optional<QString>();

        // 基准 `when.replace('$(basename)', () => name)`：函数式替换在 JS 里按字面插入且只换第一处。
        const QString placeholder = QStringLiteral("$(basename)");
        const int at = when.indexOf(placeholder);
        const QString clausePattern =
            at == -1 ? when : when.left(at) + name.value_or(QString()) + when.mid(at + placeholder.size());

        return hasSibling(clausePattern) ? std::optional<QString>(pattern) : std::optional<QString>();
    };
    result->requiresSiblings = true;

    return result;
}

// 对位 glob.ts:910 parsedExpression：表达式整体编译；有 sibling 子句时走四参数调用面。
ParsedExpression parsedExpression(const IExpression &expression, const IGlobOptions &options)
{
    ParsedPatterns collected;
    for (const auto &[pattern, value] : expression)
    {
        std::shared_ptr<ParsedStringPattern> parsedPattern = parseExpressionPattern(pattern, value, options);
        if (parsedPattern)
            collected.push_back(std::move(parsedPattern));
    }

    const ParsedPatterns parsedPatterns = aggregateBasenameMatches(collected, std::nullopt, options.ignoreCase);

    if (parsedPatterns.empty())
        return ParsedExpression{}; // 基准 NULL 哨兵

    bool anyRequiresSiblings = false;
    for (const std::shared_ptr<ParsedStringPattern> &parsedPattern : parsedPatterns)
    {
        const auto *expressionPattern = dynamic_cast<const ParsedExpressionPattern *>(parsedPattern.get());
        if (expressionPattern && expressionPattern->requiresSiblings)
        {
            anyRequiresSiblings = true;
            break;
        }
    }

    ParsedExpression resultExpression;
    if (!anyRequiresSiblings)
    {
        resultExpression.matches = [parsedPatterns](const QString &path, const std::optional<QString> &basename,
                                                    const std::function<bool(const QString &)> &) {
            for (const std::shared_ptr<ParsedStringPattern> &parsedPattern : parsedPatterns)
            {
                if (const std::optional<QString> result = parsedPattern->match(path, basename); result)
                    return result; // 首个命中的表达式即返回
            }

            return std::optional<QString>();
        };
    }
    else
    {
        resultExpression.matches = [parsedPatterns](const QString &path, const std::optional<QString> &basename,
                                                    const std::function<bool(const QString &)> &hasSibling) {
            std::optional<QString> base = basename;
            std::optional<QString> name;

            for (const std::shared_ptr<ParsedStringPattern> &parsedPattern : parsedPatterns)
            {
                const auto *expressionPattern = dynamic_cast<const ParsedExpressionPattern *>(parsedPattern.get());
                const bool requiresSiblings = expressionPattern && expressionPattern->requiresSiblings;
                if (requiresSiblings && hasSibling)
                {
                    if (!base || base->isEmpty())
                        base = foundation::path::basename(path);

                    if (!name || name->isEmpty())
                    {
                        // 基名去掉扩展名
                        name = base->left(base->size() - foundation::path::extname(path).size());
                    }
                }

                const std::optional<QString> result =
                    requiresSiblings ? expressionPattern->matchWithSiblings(path, base, name, hasSibling)
                                     : parsedPattern->match(path, base);
                if (result)
                    return result; // 首个命中的表达式即返回
            }

            return std::optional<QString>();
        };
    }

    for (const std::shared_ptr<ParsedStringPattern> &parsedPattern : parsedPatterns)
    {
        if (!parsedPattern->allBasenames.empty())
        {
            resultExpression.allBasenames = parsedPattern->allBasenames;
            break;
        }
    }

    std::vector<QString> allPaths;
    for (const std::shared_ptr<ParsedStringPattern> &parsedPattern : parsedPatterns)
        allPaths.insert(allPaths.end(), parsedPattern->allPaths.begin(), parsedPattern->allPaths.end());
    if (!allPaths.empty())
        resultExpression.allPaths = allPaths;

    return resultExpression;
}

} // namespace

// 对位 glob.ts:66 splitGlobAware。
std::vector<QString> splitGlobAware(const QString &pattern, const QString &splitChar)
{
    if (pattern.isEmpty())
        return {};

    std::vector<QString> segments;

    bool inBraces = false;
    bool inBrackets = false;

    QString curVal;
    for (const QChar ch : pattern)
    {
        if (!splitChar.isEmpty() && ch == splitChar.at(0))
        {
            if (!inBraces && !inBrackets)
            {
                segments.push_back(curVal);
                curVal.clear();

                continue;
            }
        }
        else if (ch == QLatin1Char('{'))
        {
            inBraces = true;
        }
        else if (ch == QLatin1Char('}'))
        {
            inBraces = false;
        }
        else if (ch == QLatin1Char('['))
        {
            inBrackets = true;
        }
        else if (ch == QLatin1Char(']'))
        {
            inBrackets = false;
        }

        curVal += ch;
    }

    // 尾巴
    if (!curVal.isEmpty())
        segments.push_back(curVal);

    return segments;
}

// 对位 glob.ts:325 isEmptyPattern。
bool isEmptyPattern(const ParsedPattern &pattern) { return pattern.isEmpty(); }

bool isEmptyPattern(const ParsedExpression &expression) { return expression.isEmpty(); }

// 对位 glob.ts:547 match。
bool match(const QString &pattern, const QString &path, const IGlobOptions &options)
{
    if (pattern.isEmpty())
        return false;

    const ParsedPattern parsedPattern = parse(pattern, options);
    if (parsedPattern.isEmpty())
        return false;

    return parsedPattern.matches(path, std::nullopt);
}

bool match(const IRelativePattern &pattern, const QString &path, const IGlobOptions &options)
{
    const ParsedPattern parsedPattern = parse(pattern, options);
    if (parsedPattern.isEmpty())
        return false;

    return parsedPattern.matches(path, std::nullopt);
}

bool match(const IExpression &expression, const QString &path, const IGlobOptions &options)
{
    // 基准 `!arg1` 对对象字面量恒为假（`{}` 也是真值），故无空判。
    const ParsedExpression parsedExpression = parse(expression, options);
    if (parsedExpression.isEmpty())
        return false;

    return parsedExpression.matches(path, std::nullopt, std::function<bool(const QString &)>()).has_value();
}

// 对位 glob.ts:566 parse。
ParsedPattern parse(const QString &pattern, const IGlobOptions &options)
{
    if (pattern.isEmpty())
        return ParsedPattern{};

    const ParsedStringPattern parsedPattern = parsePattern(std::variant<QString, IRelativePattern>(pattern), options);
    if (parsedPattern.isEmpty())
        return ParsedPattern{};

    ParsedPattern resultPattern;
    resultPattern.matches = [parsedPattern](const QString &path, const std::optional<QString> &basename) {
        return parsedPattern.match(path, basename).has_value();
    };

    if (!parsedPattern.allBasenames.empty())
        resultPattern.allBasenames = parsedPattern.allBasenames;

    if (!parsedPattern.allPaths.empty())
        resultPattern.allPaths = parsedPattern.allPaths;

    return resultPattern;
}

ParsedPattern parse(const IRelativePattern &pattern, const IGlobOptions &options)
{
    const ParsedStringPattern parsedPattern = parsePattern(std::variant<QString, IRelativePattern>(pattern), options);
    if (parsedPattern.isEmpty())
        return ParsedPattern{};

    ParsedPattern resultPattern;
    resultPattern.matches = [parsedPattern](const QString &path, const std::optional<QString> &basename) {
        return parsedPattern.match(path, basename).has_value();
    };

    if (!parsedPattern.allBasenames.empty())
        resultPattern.allBasenames = parsedPattern.allBasenames;

    if (!parsedPattern.allPaths.empty())
        resultPattern.allPaths = parsedPattern.allPaths;

    return resultPattern;
}

ParsedExpression parse(const IExpression &expression, const IGlobOptions &options)
{
    return parsedExpression(expression, options);
}

// 对位 glob.ts:648 isExcludeException。
bool isExcludeException(const QString &pattern) { return trimStart(pattern).startsWith(EXCLUDE_EXCEPTION_PREFIX); }

// 对位 glob.ts:656 escapeExcludeException。
QString escapeExcludeException(const QString &pattern)
{
    const QString trimmed = trimStart(pattern);

    return trimmed.startsWith(EXCLUDE_EXCEPTION_PREFIX)
               ? QStringLiteral("{!}") + trimmed.mid(EXCLUDE_EXCEPTION_PREFIX.size())
               : pattern;
}

// 对位 glob.ts:667 getExcludeExceptions。
std::vector<QString> getExcludeExceptions(const std::optional<IExpression> &expression)
{
    std::vector<QString> exceptions;
    if (!expression)
        return exceptions;

    for (const auto &[key, value] : *expression)
    {
        if (!std::holds_alternative<bool>(value) || !std::get<bool>(value) || !isExcludeException(key))
            continue;

        const QString pattern =
            foundation::strings::rtrim(trimStart(key).mid(EXCLUDE_EXCEPTION_PREFIX.size()).trimmed(), GLOB_SPLIT);
        if (!pattern.isEmpty() && !foundation::path::isAbsolute(pattern))
            exceptions.push_back(pattern);
    }

    return exceptions;
}

// 对位 glob.ts:691 getFoldersSkippedByExcludeExceptions。
std::vector<QString> getFoldersSkippedByExcludeExceptions(const std::vector<QString> &exceptions)
{
    std::set<QString> namedSegments;
    for (const QString &exception : exceptions)
    {
        for (const QString &expansion : expandBraces(exception))
        {
            for (const QString &segment : splitGlobAware(expansion, GLOB_SPLIT))
                namedSegments.insert(segment);
        }
    }

    std::vector<QString> result;
    for (const QString &folder : VERSION_CONTROL_FOLDERS)
    {
        if (namedSegments.find(folder) == namedSegments.end())
            result.push_back(folder);
    }

    return result;
}

// 对位 glob.ts:719 withoutExcludeExceptions。
IExpression withoutExcludeExceptions(const IExpression &expression)
{
    IExpression result;
    for (const auto &[key, value] : expression)
    {
        if (!isExcludeException(key))
            result[key] = value;
    }

    return result;
}

// 对位 glob.ts:735 parseExcludeExpression。
IParsedExcludeExpression parseExcludeExpression(const IExpression &expression, const IGlobOptions &options)
{
    const std::vector<QString> exceptions = getExcludeExceptions(expression);

    bool hasExceptionKeys = false;
    for (const auto &[key, value] : expression)
    {
        if (isExcludeException(key))
        {
            hasExceptionKeys = true;
            break;
        }
    }

    IParsedExcludeExpression result;
    result.matchesExclude = parse(hasExceptionKeys ? withoutExcludeExceptions(expression) : expression, options);
    result.exceptions = exceptions;

    if (exceptions.empty())
    {
        result.matches = result.matchesExclude;
        result.isExcepted = [](const QString &, const std::optional<QString> &) { return false; };
        result.couldExceptionMatchBeneath = [](const QString &) { return false; };

        return result;
    }

    IExpression exceptionExpression;
    for (const QString &exception : exceptions)
    {
        exceptionExpression[exception] = true;
        exceptionExpression[exception + GLOB_SPLIT + GLOBSTAR] = true;
    }

    IGlobOptions exceptionOptions = options;
    exceptionOptions.trimForExclusions = false;
    const ParsedExpression matchesException = parse(exceptionExpression, exceptionOptions);

    std::vector<std::vector<SegmentMatcher>> exceptionSegments;
    for (const QString &exception : exceptions)
        exceptionSegments.push_back(parseSegmentMatchers(exception, options.ignoreCase.value_or(false)));

    std::set<QString> skippedFolders;
    for (const QString &folder : getFoldersSkippedByExcludeExceptions(exceptions))
        skippedFolders.insert(folder);

    const auto toSegments = [](const QString &path) {
        const QString trimmed =
            foundation::strings::rtrim(foundation::strings::rtrim(path, GLOB_SPLIT), QStringLiteral("\\"));
        std::vector<QString> segments;
        if (trimmed.isEmpty())
            return segments;

        for (const QString &segment : trimmed.split(QRegularExpression(QStringLiteral("[/\\\\]"))))
            segments.push_back(segment);

        return segments;
    };

    const auto isInSkippedFolder = [skippedFolders](const std::vector<QString> &segments) {
        for (const QString &segment : segments)
        {
            if (skippedFolders.find(segment) != skippedFolders.end())
                return true;
        }

        return false;
    };

    const auto isExcepted = [matchesException, toSegments, isInSkippedFolder](const QString &path,
                                                                              const std::optional<QString> &basename) {
        return !matchesException.isEmpty() &&
               matchesException.matches(path, basename, std::function<bool(const QString &)>()).has_value() &&
               !isInSkippedFolder(toSegments(path));
    };

    result.isExcepted = isExcepted;

    result.matches.matches = [matchesExclude = result.matchesExclude,
                              isExcepted](const QString &path, const std::optional<QString> &basename,
                                          const std::function<bool(const QString &)> &hasSibling) {
        const std::optional<QString> matched =
            matchesExclude.isEmpty() ? std::optional<QString>() : matchesExclude.matches(path, basename, hasSibling);

        // 基准 `isThenable(result) ? result.then(...)` 的等待链未实现（承载差异见 glob.h），
        // 同步两态在这里一次结算完。
        return (matched && !isExcepted(path, basename)) ? matched : std::optional<QString>();
    };

    result.couldExceptionMatchBeneath = [exceptionSegments, toSegments, isInSkippedFolder](const QString &folderPath) {
        const std::vector<QString> segments = toSegments(folderPath);

        if (isInSkippedFolder(segments))
            return false;

        for (const std::vector<SegmentMatcher> &matchers : exceptionSegments)
        {
            if (couldMatchBeneath(matchers, segments))
                return true;
        }

        return false;
    };

    return result;
}

// 对位 glob.ts:817 evaluateExcludeTreeEntry。
std::pair<bool, bool> evaluateExcludeTreeEntry(const IExcludeTreeEvaluator &evaluator, const IExcludeTreeEntry &entry)
{
    const bool isMatched = entry.isParentExcluded ||
                           (evaluator.matchesExclude &&
                            evaluator.matchesExclude(entry.path, entry.basename, entry.hasSibling).has_value()) ||
                           (entry.isHidden && entry.isHidden());

    const bool isExcluded = isMatched && !(evaluator.isExcepted && evaluator.isExcepted(entry.path, entry.basename));

    const bool isVisited = !isExcluded || (entry.isDirectory && evaluator.couldExceptionMatchBeneath &&
                                           evaluator.couldExceptionMatchBeneath(entry.path));

    return {isExcluded, isVisited};
}

// 对位 glob.ts:826 parseSegmentMatchers。
std::vector<SegmentMatcher> parseSegmentMatchers(const QString &pattern, bool ignoreCase)
{
    std::vector<SegmentMatcher> matchers;
    for (const QString &segment : splitGlobAware(pattern, GLOB_SPLIT))
    {
        if (segment == GLOBSTAR)
        {
            matchers.push_back(std::monostate{});
            continue;
        }

        if (segment.contains(GLOB_SPLIT) || hasGlobstarAlternative(segment))
        {
            // 含路径分隔符或 globstar 的花括号展开（如 {a/b,c} 或 {**,c}）可跨任意多段
            matchers.push_back(std::monostate{});
            continue;
        }

        const QRegularExpression regExp(QStringLiteral("\\A(?:") + parseRegExp(segment) + QStringLiteral(")\\z"),
                                        ignoreCase ? QRegularExpression::CaseInsensitiveOption
                                                   : QRegularExpression::NoPatternOption);
        if (!regExp.isValid())
        {
            matchers.push_back(std::function<bool(const QString &)>([](const QString &) { return false; }));
            continue;
        }

        matchers.push_back(std::function<bool(const QString &)>(
            [regExp](const QString &value) { return regExp.match(value).hasMatch(); }));
    }

    return matchers;
}

// 对位 glob.ts:850 hasGlobstarAlternative。
bool hasGlobstarAlternative(const QString &segment)
{
    const QRegularExpression braces(QStringLiteral("\\{(?<alternatives>[^}]*)\\}"));
    QRegularExpressionMatchIterator iterator = braces.globalMatch(segment);
    while (iterator.hasNext())
    {
        const QRegularExpressionMatch match = iterator.next();
        const std::vector<QString> alternatives =
            splitGlobAware(match.captured(QStringLiteral("alternatives")), QStringLiteral(","));
        if (std::find(alternatives.begin(), alternatives.end(), GLOBSTAR) != alternatives.end())
            return true;
    }

    return false;
}

// 对位 glob.ts:863 couldMatchBeneath：该模式是否可能命中以给定目录段开头的路径。
bool couldMatchBeneath(const std::vector<SegmentMatcher> &matchers, const std::vector<QString> &folderSegments)
{
    std::set<int> visited;
    std::function<bool(int, int)> visit = [&](int matcherIndex, int folderIndex) -> bool {
        if (folderIndex == static_cast<int>(folderSegments.size()))
            return true;

        if (matcherIndex == static_cast<int>(matchers.size()))
            return false;

        const int key = matcherIndex * (static_cast<int>(folderSegments.size()) + 1) + folderIndex;
        if (visited.find(key) != visited.end())
            return false;
        visited.insert(key);

        const SegmentMatcher &matcher = matchers[static_cast<size_t>(matcherIndex)];
        if (std::holds_alternative<std::monostate>(matcher))
        {
            return visit(matcherIndex + 1, folderIndex) || visit(matcherIndex, folderIndex + 1);
        }

        return std::get<std::function<bool(const QString &)>>(matcher)(
                   folderSegments[static_cast<size_t>(folderIndex)]) &&
               visit(matcherIndex + 1, folderIndex + 1);
    };

    return visit(0, 0);
}

// 对位 glob.ts:902 getBasenameTerms / :906 getPathTerms。
std::vector<QString> getBasenameTerms(const ParsedPattern &patternOrExpression)
{
    return patternOrExpression.allBasenames;
}

std::vector<QString> getBasenameTerms(const ParsedExpression &patternOrExpression)
{
    return patternOrExpression.allBasenames;
}

std::vector<QString> getPathTerms(const ParsedPattern &patternOrExpression) { return patternOrExpression.allPaths; }

std::vector<QString> getPathTerms(const ParsedExpression &patternOrExpression) { return patternOrExpression.allPaths; }

// 对位 glob.ts:1142 patternsEquals。
bool patternsEquals(const std::optional<std::vector<std::variant<QString, IRelativePattern>>> &patternsA,
                    const std::optional<std::vector<std::variant<QString, IRelativePattern>>> &patternsB)
{
    return foundation::equals(
        patternsA ? &*patternsA : nullptr, patternsB ? &*patternsB : nullptr,
        [](const std::variant<QString, IRelativePattern> &a, const std::variant<QString, IRelativePattern> &b) {
            const bool aIsString = std::holds_alternative<QString>(a);
            const bool bIsString = std::holds_alternative<QString>(b);

            if (aIsString && bIsString)
                return std::get<QString>(a) == std::get<QString>(b);

            if (!aIsString && !bIsString)
            {
                const IRelativePattern &patternA = std::get<IRelativePattern>(a);
                const IRelativePattern &patternB = std::get<IRelativePattern>(b);

                return patternA.base == patternB.base && patternA.pattern == patternB.pattern;
            }

            return false;
        });
}

} // namespace nextpilot::plotscope::base
