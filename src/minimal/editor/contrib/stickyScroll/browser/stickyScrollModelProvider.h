// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/stickyScroll/browser/stickyScrollModelProvider.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::stickyScroll_browser_stickyScrollModelProvider {

// 对位 stickyScroll/browser/stickyScrollModelProvider.ts :23 enum ModelProvider
enum class ModelProvider
{
};

// 对位 stickyScroll/browser/stickyScrollModelProvider.ts :29 enum Status
enum class Status
{
    VALID = 0,
    INVALID = 1,
    CANCELED = 2,
};

struct IStickyModelProvider;
class StickyModelProvider;
struct IStickyModelCandidateProvider;
template <typename T> class StickyModelCandidateProvider;
class StickyModelFromCandidateOutlineProvider;
class StickyModelFromCandidateFoldingProvider;
class StickyModelFromCandidateIndentationFoldingProvider;
class StickyModelFromCandidateSyntaxFoldingProvider;

// 对位 stickyScroll/browser/stickyScrollModelProvider.ts :35 interface IStickyModelProvider
struct IStickyModelProvider
{
};

// 对位 stickyScroll/browser/stickyScrollModelProvider.ts :45 class StickyModelProvider
class StickyModelProvider
{
public:
    std::vector<std::any> modelProviders;
    std::any modelPromise;
    std::any updateScheduler;
    std::any updateOperation;
    std::any editor;
    std::function<void()> onProviderUpdate;
    std::function<void()> dispose;
    std::any stickyModel;
    std::any statusPromise;
    std::any stickyOutlineElement;
    std::any providerID;
    std::any foldingLimitReporter;
    std::any provider;
};

// 对位 stickyScroll/browser/stickyScrollModelProvider.ts :123 interface IStickyModelCandidateProvider
struct IStickyModelCandidateProvider
{
};

// 对位 stickyScroll/browser/stickyScrollModelProvider.ts :134 class StickyModelCandidateProvider
template <typename T> class StickyModelCandidateProvider
{
public:
    std::any stickyModel;
    std::any statusPromise;
    std::any modelPromise;
};

// 对位 stickyScroll/browser/stickyScrollModelProvider.ts :211 class StickyModelFromCandidateOutlineProvider
class StickyModelFromCandidateOutlineProvider
{
public:
    std::any stickyOutlineElement;
    std::any providerID;
    std::any foldingLimitReporter;
    std::any provider;
    std::any editor;
    std::function<void()> onProviderUpdate;
};

// 对位 stickyScroll/browser/stickyScrollModelProvider.ts :313 class StickyModelFromCandidateFoldingProvider
class StickyModelFromCandidateFoldingProvider
{
public:
    std::any foldingLimitReporter;
    std::any provider;
    std::any editor;
    std::function<void()> onProviderUpdate;
};

// 对位 stickyScroll/browser/stickyScrollModelProvider.ts :369 class StickyModelFromCandidateIndentationFoldingProvider
class StickyModelFromCandidateIndentationFoldingProvider
{
public:
    std::any provider;
    std::any editor;
};

// 对位 stickyScroll/browser/stickyScrollModelProvider.ts :386 class StickyModelFromCandidateSyntaxFoldingProvider
class StickyModelFromCandidateSyntaxFoldingProvider
{
public:
    std::any provider;
    std::any editor;
    std::function<void()> onProviderUpdate;
};

} // namespace nextpilot::plotscope::editor::stickyScroll_browser_stickyScrollModelProvider
