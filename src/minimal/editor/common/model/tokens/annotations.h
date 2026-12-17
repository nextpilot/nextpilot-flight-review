// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/tokens/annotations.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::tokens_annotations {

struct IAnnotation;
struct IAnnotatedString;
template <typename T> class AnnotatedString;
struct IAnnotationUpdate;
template <typename T> class AnnotationsUpdate;

// 对位 tokens/annotations.ts :10 interface IAnnotation
struct IAnnotation
{
    std::any range;
    std::any annotation;
};

// 对位 tokens/annotations.ts :15 interface IAnnotatedString
struct IAnnotatedString
{
};

// 对位 tokens/annotations.ts :40 class AnnotatedString
template <typename T> class AnnotatedString
{
public:
    std::vector<std::any> annotations;
    std::any range;
    std::any annotation;
};

// 对位 tokens/annotations.ts :237 interface IAnnotationUpdate
struct IAnnotationUpdate
{
    std::any range;
    std::any annotation;
};

// 对位 tokens/annotations.ts :244 type ISerializedAnnotation
using ISerializedAnnotation = std::any;

// 对位 tokens/annotations.ts :249 class AnnotationsUpdate
template <typename T> class AnnotationsUpdate
{
public:
    std::vector<std::any> annotations;
};

} // namespace nextpilot::plotscope::editor::tokens_annotations
