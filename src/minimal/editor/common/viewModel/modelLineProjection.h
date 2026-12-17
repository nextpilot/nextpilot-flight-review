// 本文件对位 VSCode 1.148.0 src/vs/editor/common/viewModel/modelLineProjection.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewModel_modelLineProjection {

struct IModelLineProjection;
struct ISimpleModel;
class ModelLineProjection;
class IdentityModelLineProjection;
class HiddenModelLineProjection;

// 对位 viewModel/modelLineProjection.ts :16 interface IModelLineProjection
struct IModelLineProjection
{
};

// 对位 viewModel/modelLineProjection.ts :42 interface ISimpleModel
struct ISimpleModel
{
    std::any tokenization;
};

// 对位 viewModel/modelLineProjection.ts :53 function createModelLineProjection
inline std::any createModelLineProjection() { return {}; }

// 对位 viewModel/modelLineProjection.ts :70 class ModelLineProjection
class ModelLineProjection
{
public:
    std::any projectionData;
    bool isVisible;
    std::any startLineNumber;
    std::any startColumn;
    std::any endLineNumber;
    std::any endColumn;
    std::function<void()> getInjectionOptions;
    std::function<void()> getInjectionOffsets;
    std::function<void()> getBreakOffsets;
    std::function<void()> getWrappedTextIndentLength;
    std::function<void()> getBaseViewLineNumber;
};

// 对位 viewModel/modelLineProjection.ts :263 class IdentityModelLineProjection
class IdentityModelLineProjection
{
public:
    // 行为由对位基准承载
};

// 对位 viewModel/modelLineProjection.ts :353 class HiddenModelLineProjection
class HiddenModelLineProjection
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::viewModel_modelLineProjection
