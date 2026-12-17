// 本文件对位 VSCode 1.148.0 src/vs/editor/common/services/languageFeatureDebounce.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::languageFeatureDebounce {

struct ILanguageFeatureDebounceService;
struct IFeatureDebounceInformation;
class NullDebounceInformation;
class FeatureDebounceInformation;
class LanguageFeatureDebounceService;

// 对位 languageFeatureDebounce.ts :18 const ILanguageFeatureDebounceService
inline const std::any ILanguageFeatureDebounceService{};

// 对位 languageFeatureDebounce.ts :27 interface IFeatureDebounceInformation
struct IFeatureDebounceInformation
{
};

// 对位 languageFeatureDebounce.ts :46 class NullDebounceInformation
class NullDebounceInformation
{
public:
    // 行为由对位基准承载
};

// 对位 languageFeatureDebounce.ts :61 class FeatureDebounceInformation
class FeatureDebounceInformation
{
public:
    std::any logService;
    std::any name;
    std::any registry;
    std::any default_;
    std::any min;
    std::any max;
};

// 对位 languageFeatureDebounce.ts :115 class LanguageFeatureDebounceService
class LanguageFeatureDebounceService
{
public:
    bool isDev;
};

} // namespace nextpilot::plotscope::editor::languageFeatureDebounce
