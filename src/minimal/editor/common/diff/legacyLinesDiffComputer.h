// 本文件对位 VSCode 1.148.0 src/vs/editor/common/diff/legacyLinesDiffComputer.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::legacyLinesDiffComputer {

class LegacyLinesDiffComputer;
struct IDiffComputationResult;
struct IChange;
struct ICharChange;
struct ILineChange;
struct IDiffComputerResult;
class LineSequence;
class CharSequence;
class CharChange;
class LineChange;
struct IDiffComputerOpts;
class DiffComputer;

// 对位 legacyLinesDiffComputer.ts :17 class LegacyLinesDiffComputer
class LegacyLinesDiffComputer
{
public:
    std::any maxComputationTime;
    std::any shouldIgnoreTrimWhitespace;
    std::any shouldComputeCharChanges;
    std::any shouldMakePrettyDiff;
    std::any shouldPostProcessCharChanges;
    bool quitEarly;
    bool identical;
    std::vector<std::any> changes;
    std::vector<std::any> changes2;
    double originalStartLineNumber;
    double originalEndLineNumber;
    double modifiedStartLineNumber;
    double modifiedEndLineNumber;
    double originalStartColumn;
    double originalEndColumn;
    double modifiedStartColumn;
    double modifiedEndColumn;
    std::any charChanges;
    std::vector<QString> lines;
    std::vector<double> startColumns;
    std::vector<double> endColumns;
    std::vector<double> charCodes;
    std::vector<double> lineNumbers;
    std::vector<double> columns;
    std::vector<QString> originalLines;
    std::vector<QString> modifiedLines;
    std::any original;
    std::any modified;
    std::function<void()> continueLineDiff;
    std::function<void()> continueCharDiff;
    std::any result;
    std::any originalLineNumber;
    std::any modifiedLineNumber;
};

// 对位 legacyLinesDiffComputer.ts :83 interface IDiffComputationResult
struct IDiffComputationResult
{
    bool quitEarly;
    bool identical;
    std::vector<std::any> changes;
    std::vector<std::any> changes2;
};

// 对位 legacyLinesDiffComputer.ts :102 interface IChange
struct IChange
{
    double originalStartLineNumber;
    double originalEndLineNumber;
    double modifiedStartLineNumber;
    double modifiedEndLineNumber;
};

// 对位 legacyLinesDiffComputer.ts :112 interface ICharChange
struct ICharChange
{
    double originalStartColumn;
    double originalEndColumn;
    double modifiedStartColumn;
    double modifiedEndColumn;
};

// 对位 legacyLinesDiffComputer.ts :122 interface ILineChange
struct ILineChange
{
    std::any charChanges;
};

// 对位 legacyLinesDiffComputer.ts :126 interface IDiffComputerResult
struct IDiffComputerResult
{
    bool quitEarly;
    std::vector<std::any> changes;
};

// 对位 legacyLinesDiffComputer.ts :136 class LineSequence
class LineSequence
{
public:
    std::vector<QString> lines;
    std::vector<double> startColumns;
    std::vector<double> endColumns;
    std::vector<double> charCodes;
    std::vector<double> lineNumbers;
    std::vector<double> columns;
    double originalStartLineNumber;
    double originalStartColumn;
    double originalEndLineNumber;
    double originalEndColumn;
    double modifiedStartLineNumber;
    double modifiedStartColumn;
    double modifiedEndLineNumber;
    double modifiedEndColumn;
    std::any charChanges;
    bool shouldComputeCharChanges;
    bool shouldPostProcessCharChanges;
    bool shouldIgnoreTrimWhitespace;
    bool shouldMakePrettyDiff;
    double maxComputationTime;
    std::vector<QString> originalLines;
    std::vector<QString> modifiedLines;
    std::any original;
    std::any modified;
    std::function<void()> continueLineDiff;
    std::function<void()> continueCharDiff;
    std::any quitEarly;
    std::vector<std::any> changes;
    std::any result;
    std::any originalLineNumber;
    std::any modifiedLineNumber;
};

// 对位 legacyLinesDiffComputer.ts :201 class CharSequence
class CharSequence
{
public:
    std::vector<double> charCodes;
    std::vector<double> lineNumbers;
    std::vector<double> columns;
    double originalStartLineNumber;
    double originalStartColumn;
    double originalEndLineNumber;
    double originalEndColumn;
    double modifiedStartLineNumber;
    double modifiedStartColumn;
    double modifiedEndLineNumber;
    double modifiedEndColumn;
    std::any charChanges;
    bool shouldComputeCharChanges;
    bool shouldPostProcessCharChanges;
    bool shouldIgnoreTrimWhitespace;
    bool shouldMakePrettyDiff;
    double maxComputationTime;
    std::vector<QString> originalLines;
    std::vector<QString> modifiedLines;
    std::any original;
    std::any modified;
    std::function<void()> continueLineDiff;
    std::function<void()> continueCharDiff;
    std::any quitEarly;
    std::vector<std::any> changes;
    std::any result;
    std::any originalLineNumber;
    std::any modifiedLineNumber;
};

// 对位 legacyLinesDiffComputer.ts :279 class CharChange
class CharChange
{
public:
    double originalStartLineNumber;
    double originalStartColumn;
    double originalEndLineNumber;
    double originalEndColumn;
    double modifiedStartLineNumber;
    double modifiedStartColumn;
    double modifiedEndLineNumber;
    double modifiedEndColumn;
};

// 对位 legacyLinesDiffComputer.ts :359 class LineChange
class LineChange
{
public:
    double originalStartLineNumber;
    double originalEndLineNumber;
    double modifiedStartLineNumber;
    double modifiedEndLineNumber;
    std::any charChanges;
    bool shouldComputeCharChanges;
    bool shouldPostProcessCharChanges;
    bool shouldIgnoreTrimWhitespace;
    bool shouldMakePrettyDiff;
    double maxComputationTime;
    std::vector<QString> originalLines;
    std::vector<QString> modifiedLines;
    std::any original;
    std::any modified;
    std::function<void()> continueLineDiff;
    std::function<void()> continueCharDiff;
    std::any quitEarly;
    std::vector<std::any> changes;
    std::any result;
    std::any originalLineNumber;
    std::any modifiedLineNumber;
};

// 对位 legacyLinesDiffComputer.ts :426 interface IDiffComputerOpts
struct IDiffComputerOpts
{
    bool shouldComputeCharChanges;
    bool shouldPostProcessCharChanges;
    bool shouldIgnoreTrimWhitespace;
    bool shouldMakePrettyDiff;
    double maxComputationTime;
};

// 对位 legacyLinesDiffComputer.ts :434 class DiffComputer
class DiffComputer
{
public:
    bool shouldComputeCharChanges;
    bool shouldPostProcessCharChanges;
    bool shouldIgnoreTrimWhitespace;
    bool shouldMakePrettyDiff;
    std::vector<QString> originalLines;
    std::vector<QString> modifiedLines;
    std::any original;
    std::any modified;
    std::function<void()> continueLineDiff;
    std::function<void()> continueCharDiff;
    std::any quitEarly;
    std::vector<std::any> changes;
    std::any originalStartLineNumber;
    std::any originalEndLineNumber;
    std::any modifiedStartLineNumber;
    std::any modifiedEndLineNumber;
    std::any charChanges;
    std::any result;
    std::any originalLineNumber;
    std::any modifiedLineNumber;
};

} // namespace nextpilot::plotscope::editor::legacyLinesDiffComputer
