// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/gpu/objectCollectionBuffer.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::gpu_objectCollectionBuffer {

struct ObjectCollectionBufferPropertySpec;
struct IObjectCollectionBuffer;
struct IObjectCollectionBufferEntry;
template <typename T> class ObjectCollectionBuffer;
template <typename T> class ObjectCollectionBufferEntry;

// 对位 gpu/objectCollectionBuffer.ts :11 interface ObjectCollectionBufferPropertySpec
struct ObjectCollectionBufferPropertySpec
{
    QString name;
};

// 对位 gpu/objectCollectionBuffer.ts :15 type ObjectCollectionPropertyValues
using ObjectCollectionPropertyValues = std::any;

// 对位 gpu/objectCollectionBuffer.ts :19 interface IObjectCollectionBuffer
struct IObjectCollectionBuffer
{
    std::any buffer;
    std::any view;
    double bufferUsedSize;
    double viewUsedSize;
    double entryCount;
    std::any dirtyTracker;
    std::any onDidChange;
    std::any onDidChangeBuffer;
};

// 对位 gpu/objectCollectionBuffer.ts :68 interface IObjectCollectionBufferEntry
struct IObjectCollectionBufferEntry
{
};

// 对位 gpu/objectCollectionBuffer.ts :74 function createObjectCollectionBuffer
inline std::any createObjectCollectionBuffer() { return {}; }

// 对位 gpu/objectCollectionBuffer.ts :81 class ObjectCollectionBuffer
template <typename T> class ObjectCollectionBuffer
{
public:
    std::any buffer;
    std::any view;
    std::any propertySpecsMap;
    double entrySize;
    std::any entries;
    std::any propertySpecs;
    double capacity;
    std::any offset;
    std::any dirtyTracker;
    std::any i;
    std::any data;
};

// 对位 gpu/objectCollectionBuffer.ts :164 class ObjectCollectionBufferEntry
template <typename T> class ObjectCollectionBufferEntry
{
public:
    std::any view;
    std::any propertySpecsMap;
    std::any dirtyTracker;
    std::any i;
    std::any data;
};

} // namespace nextpilot::plotscope::editor::gpu_objectCollectionBuffer
