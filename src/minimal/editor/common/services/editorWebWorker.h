// 本文件对位 VSCode 1.148.0 src/vs/editor/common/services/editorWebWorker.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::editorWebWorker {

struct IMirrorModel;
struct IWorkerContext;
struct IWordRange;
class EditorWorker;

// 对位 editorWebWorker.ts :38 interface IMirrorModel
struct IMirrorModel
{
    std::any uri;
    double version;
};

// 对位 editorWebWorker.ts :44 interface IWorkerContext
struct IWorkerContext
{
    // 类型别名式/标记接口
};

// 对位 editorWebWorker.ts :59 interface IWordRange
struct IWordRange
{
    double start;
    double end;
};

// 对位 editorWebWorker.ts :73 class EditorWorker
class EditorWorker
{
public:
    std::any requestHandlerBrand;
    std::any foreignModule;
    std::any quitEarly;
    std::any changes;
    std::any moves;
    std::any shouldComputeCharChanges;
    std::any shouldPostProcessCharChanges;
    std::any shouldIgnoreTrimWhitespace;
    std::any shouldMakePrettyDiff;
    std::any maxComputationTime;
    std::any text;
    std::any range;
    std::any outer;
    std::any startLineNumber;
    std::any startColumn;
    std::any endLineNumber;
    std::any endColumn;
};

} // namespace nextpilot::plotscope::editor::editorWebWorker
