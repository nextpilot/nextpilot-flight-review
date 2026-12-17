// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/comment/browser/lineCommentCommand.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::comment_browser_lineCommentCommand {

// 对位 comment/browser/lineCommentCommand.ts :44 const enum Type
enum class Type
{
    Toggle = 0,
    ForceAdd = 1,
    ForceRemove = 2,
};

struct IInsertionPoint;
struct ILinePreflightData;
struct IPreflightDataSupported;
struct IPreflightDataUnsupported;
struct ISimpleModel;
class LineCommentCommand;

// 对位 comment/browser/lineCommentCommand.ts :18 interface IInsertionPoint
struct IInsertionPoint
{
    bool ignore;
    double commentStrOffset;
};

// 对位 comment/browser/lineCommentCommand.ts :23 interface ILinePreflightData
struct ILinePreflightData
{
    bool ignore;
    QString commentStr;
    double commentStrOffset;
    double commentStrLength;
};

// 对位 comment/browser/lineCommentCommand.ts :30 interface IPreflightDataSupported
struct IPreflightDataSupported
{
    std::any supported;
    bool shouldRemoveComments;
    std::vector<std::any> lines;
};

// 对位 comment/browser/lineCommentCommand.ts :35 interface IPreflightDataUnsupported
struct IPreflightDataUnsupported
{
    std::any supported;
};

// 对位 comment/browser/lineCommentCommand.ts :38 type IPreflightData
using IPreflightData = std::any;

// 对位 comment/browser/lineCommentCommand.ts :40 interface ISimpleModel
struct ISimpleModel
{
};

// 对位 comment/browser/lineCommentCommand.ts :50 class LineCommentCommand
class LineCommentCommand
{
public:
    std::any selection;
    double indentSize;
    std::any type;
    bool insertSpace;
    bool ignoreEmptyLines;
    std::any selectionId;
    double deltaColumn;
    bool moveEndPositionDown;
    bool ignoreFirstLine;
    std::any languageConfigurationService;
    std::any ignore;
    std::any commentStr;
    std::any commentStrOffset;
    std::any commentStrLength;
    std::any supported;
    std::any shouldRemoveComments;
    std::any lines;
};

} // namespace nextpilot::plotscope::editor::comment_browser_lineCommentCommand
