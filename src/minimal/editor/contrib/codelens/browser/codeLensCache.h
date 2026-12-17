// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/codelens/browser/codeLensCache.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::codelens_browser_codeLensCache {

struct ICodeLensCache;
struct ISerializedCacheData;
class CacheItem;
class CodeLensCache;

// 对位 codelens/browser/codeLensCache.ts :18 const ICodeLensCache
inline const std::any ICodeLensCache{};

// 对位 codelens/browser/codeLensCache.ts :27 interface ISerializedCacheData
struct ISerializedCacheData
{
    double lineCount;
    std::vector<double> lines;
};

// 对位 codelens/browser/codeLensCache.ts :32 class CacheItem
class CacheItem
{
public:
    std::any lineCount;
    std::any data;
};

// 对位 codelens/browser/codeLensCache.ts :40 class CodeLensCache
class CodeLensCache
{
public:
    std::any range;
    std::any command;
    std::any lineCount;
    std::any lines;
};

} // namespace nextpilot::plotscope::editor::codelens_browser_codeLensCache
