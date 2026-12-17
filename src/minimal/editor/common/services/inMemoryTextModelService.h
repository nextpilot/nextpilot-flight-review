// 本文件对位 VSCode 1.148.0 src/vs/editor/common/services/inMemoryTextModelService.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::inMemoryTextModelService {

class InMemoryTextModelService;
class InMemoryModelCollection;
class SimpleModel;

// 对位 inMemoryTextModelService.ts :17 class InMemoryTextModelService
class InMemoryTextModelService
{
public:
    std::any models;
    std::any textEditorModel;
    std::any ownsModel;
};

// 对位 inMemoryTextModelService.ts :59 class InMemoryModelCollection
class InMemoryModelCollection
{
public:
    // 行为由对位基准承载
};

// 对位 inMemoryTextModelService.ts :82 class SimpleModel
class SimpleModel
{
public:
    std::any textEditorModel;
    std::any ownsModel;
};

} // namespace nextpilot::plotscope::editor::inMemoryTextModelService
