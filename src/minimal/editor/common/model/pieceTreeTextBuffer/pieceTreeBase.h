// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/pieceTreeTextBuffer/pieceTreeBase.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::pieceTreeTextBuffer_pieceTreeBase {

class LineStarts;
struct NodePosition;
struct BufferCursor;
class Piece;
class StringBuffer;
class PieceTreeSnapshot;
struct CacheEntry;
class PieceTreeSearchCache;
class PieceTreeBase;

// 对位 pieceTreeTextBuffer/pieceTreeBase.ts :27 class LineStarts
class LineStarts
{
public:
    std::any lineStarts;
    std::any cr;
    std::any lf;
    std::any crlf;
    bool isBasicASCII;
};

// 对位 pieceTreeTextBuffer/pieceTreeBase.ts :37 function createLineStartsFast
inline std::any createLineStartsFast() { return {}; }

// 对位 pieceTreeTextBuffer/pieceTreeBase.ts :64 function createLineStarts
inline std::any createLineStarts() { return {}; }

// 对位 pieceTreeTextBuffer/pieceTreeBase.ts :101 interface NodePosition
struct NodePosition
{
    std::any node;
    double remainder;
    double nodeStartOffset;
};

// 对位 pieceTreeTextBuffer/pieceTreeBase.ts :116 interface BufferCursor
struct BufferCursor
{
    double line;
    double column;
};

// 对位 pieceTreeTextBuffer/pieceTreeBase.ts :127 class Piece
class Piece
{
public:
    double bufferIndex;
    std::any start;
    std::any end;
    double length;
    double lineFeedCnt;
};

// 对位 pieceTreeTextBuffer/pieceTreeBase.ts :143 class StringBuffer
class StringBuffer
{
public:
    QString buffer;
    std::vector<std::any> lineStarts;
};

// 对位 pieceTreeTextBuffer/pieceTreeBase.ts :159 class PieceTreeSnapshot
class PieceTreeSnapshot
{
public:
    std::vector<std::any> pieces;
    double index;
    std::any tree;
    QString BOM;
};

// 对位 pieceTreeTextBuffer/pieceTreeBase.ts :201 interface CacheEntry
struct CacheEntry
{
    std::any node;
    double nodeStartOffset;
    std::optional<double> nodeStartLineNumber;
};

// 对位 pieceTreeTextBuffer/pieceTreeBase.ts :207 class PieceTreeSearchCache
class PieceTreeSearchCache
{
public:
    double limit;
    std::vector<std::any> cache;
};

// 对位 pieceTreeTextBuffer/pieceTreeBase.ts :268 class PieceTreeBase
class PieceTreeBase
{
public:
    std::any line;
    std::any column;
    std::any node;
    std::any nodeStartLineNumber;
    std::any nodeStartOffset;
    std::any remainder;
};

} // namespace nextpilot::plotscope::editor::pieceTreeTextBuffer_pieceTreeBase
