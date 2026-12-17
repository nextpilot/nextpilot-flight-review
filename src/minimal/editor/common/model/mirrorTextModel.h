// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/mirrorTextModel.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::mirrorTextModel {

struct IModelContentChange;
struct IModelChangedEvent;
struct IMirrorTextModel;
class MirrorTextModel;

// 对位 mirrorTextModel.ts :12 interface IModelContentChange
struct IModelContentChange
{
    std::any range;
    double rangeOffset;
    double rangeLength;
    QString text;
};

// 对位 mirrorTextModel.ts :31 interface IModelChangedEvent
struct IModelChangedEvent
{
    std::vector<std::any> changes;
    QString eol;
    double versionId;
    bool isUndoing;
    bool isRedoing;
};

// 对位 mirrorTextModel.ts :54 interface IMirrorTextModel
struct IMirrorTextModel
{
    double version;
};

// 对位 mirrorTextModel.ts :58 class MirrorTextModel
class MirrorTextModel
{
public:
    std::any uri;
    std::vector<QString> lines;
    QString eol;
    double versionId;
    std::any lineStarts;
    std::any cachedTextValue;
};

} // namespace nextpilot::plotscope::editor::mirrorTextModel
