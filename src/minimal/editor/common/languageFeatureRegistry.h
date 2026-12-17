// 本文件对位 VSCode 1.148.0 src/vs/editor/common/languageFeatureRegistry.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::languageFeatureRegistry {

struct Entry;
struct NotebookInfo;
struct NotebookInfoResolver;
class MatchCandidate;
template <typename T> class LanguageFeatureRegistry;

// 对位 languageFeatureRegistry.ts :12 interface Entry
struct Entry
{
    std::any selector;
    std::any provider;
    double score;
    double time;
};

// 对位 languageFeatureRegistry.ts :29 interface NotebookInfo
struct NotebookInfo
{
    std::any uri;
    QString type;
};

// 对位 languageFeatureRegistry.ts :34 interface NotebookInfoResolver
struct NotebookInfoResolver
{
    // 类型别名式/标记接口
};

// 对位 languageFeatureRegistry.ts :38 class MatchCandidate
class MatchCandidate
{
public:
    std::any uri;
    std::any languageId;
    std::any notebookUri;
    std::any notebookType;
    std::any recursive;
};

// 对位 languageFeatureRegistry.ts :56 class LanguageFeatureRegistry
template <typename T> class LanguageFeatureRegistry
{
public:
    std::any clock;
    std::vector<std::any> entries;
    std::any score;
    std::any time;
    std::any lastCandidate;
};

} // namespace nextpilot::plotscope::editor::languageFeatureRegistry
