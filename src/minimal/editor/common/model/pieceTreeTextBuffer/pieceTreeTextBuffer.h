// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/pieceTreeTextBuffer/pieceTreeTextBuffer.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::pieceTreeTextBuffer_pieceTreeTextBuffer {

struct IValidatedEditOperation;
struct IReverseSingleEditOperation;
class PieceTreeTextBuffer;

// 对位 pieceTreeTextBuffer/pieceTreeTextBuffer.ts :16 interface IValidatedEditOperation
struct IValidatedEditOperation
{
    double sortIndex;
    std::any identifier;
    std::any range;
    double rangeOffset;
    double rangeLength;
    QString text;
    double eolCount;
    double firstLineLength;
    double lastLineLength;
    bool forceMoveMarkers;
    bool isAutoWhitespaceEdit;
};

// 对位 pieceTreeTextBuffer/pieceTreeTextBuffer.ts :30 interface IReverseSingleEditOperation
struct IReverseSingleEditOperation
{
    double sortIndex;
};

// 对位 pieceTreeTextBuffer/pieceTreeTextBuffer.ts :34 class PieceTreeTextBuffer
class PieceTreeTextBuffer
{
public:
    std::any pieceTree;
    QString BOM;
    bool mightContainRTL;
    bool mightContainUnusualLineTerminators;
    bool mightContainNonBasicASCII;
    std::any onDidChangeContent;
    std::any sortIndex;
    std::any identifier;
    std::any range;
    std::any rangeOffset;
    std::any rangeLength;
    std::any text;
    std::any eolCount;
    std::any firstLineLength;
    std::any lastLineLength;
    std::any forceMoveMarkers;
    std::any isAutoWhitespaceEdit;
    std::any textChange;
};

} // namespace nextpilot::plotscope::editor::pieceTreeTextBuffer_pieceTreeTextBuffer
