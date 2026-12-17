// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/pieceTreeTextBuffer/pieceTreeTextBufferBuilder.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::pieceTreeTextBuffer_pieceTreeTextBufferBuilder {

class PieceTreeTextBufferFactory;
class PieceTreeTextBufferBuilder;

// 对位 pieceTreeTextBuffer/pieceTreeTextBufferBuilder.ts :13 class PieceTreeTextBufferFactory
class PieceTreeTextBufferFactory
{
public:
    std::any chunks;
    std::any bom;
    std::any cr;
    std::any lf;
    std::any crlf;
    std::any containsRTL;
    std::any containsUnusualLineTerminators;
    std::any isBasicASCII;
    bool normalizeEOL;
    QString BOM;
    bool hasPreviousChar;
    double previousChar;
    std::vector<double> tmpLineStarts;
};

// 对位 pieceTreeTextBuffer/pieceTreeTextBufferBuilder.ts :67 class PieceTreeTextBufferBuilder
class PieceTreeTextBufferBuilder
{
public:
    std::vector<std::any> chunks;
    QString BOM;
    bool hasPreviousChar;
    double previousChar;
    std::vector<double> tmpLineStarts;
    double cr;
    double lf;
    double crlf;
    bool containsRTL;
    bool containsUnusualLineTerminators;
    bool isBasicASCII;
};

} // namespace nextpilot::plotscope::editor::pieceTreeTextBuffer_pieceTreeTextBufferBuilder
