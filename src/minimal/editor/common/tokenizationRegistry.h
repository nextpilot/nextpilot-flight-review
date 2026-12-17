// 本文件对位 VSCode 1.148.0 src/vs/editor/common/tokenizationRegistry.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::tokenizationRegistry {

template <typename TSupport> class TokenizationRegistry;
template <typename TSupport> class TokenizationSupportFactoryData;

// 对位 tokenizationRegistry.ts :12 class TokenizationRegistry
template <typename TSupport> class TokenizationRegistry
{
public:
    std::any onDidChange;
    std::any colorMap;
    std::any changedLanguages;
    std::any changedColorMap;
    std::any isDisposed;
    std::any resolvePromise;
    std::any isResolved;
    std::any registry;
    std::any languageId;
    std::any factory;
};

// 对位 tokenizationRegistry.ts :115 class TokenizationSupportFactoryData
template <typename TSupport> class TokenizationSupportFactoryData
{
public:
    std::any isDisposed;
    std::any resolvePromise;
    std::any isResolved;
    std::any registry;
    std::any languageId;
    std::any factory;
};

} // namespace nextpilot::plotscope::editor::tokenizationRegistry
