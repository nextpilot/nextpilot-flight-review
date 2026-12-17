// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/config/charWidthReader.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::config_charWidthReader {

// 对位 config/charWidthReader.ts :9 const enum CharWidthRequestType
enum class CharWidthRequestType
{
    Regular = 0,
    Italic = 1,
    Bold = 2,
};

class CharWidthRequest;
class DomCharWidthReader;

// 对位 config/charWidthReader.ts :15 class CharWidthRequest
class CharWidthRequest
{
public:
    QString chr;
    std::any type;
    double width;
};

// 对位 config/charWidthReader.ts :32 class DomCharWidthReader
class DomCharWidthReader
{
public:
    std::any bareFontInfo;
    std::vector<std::any> requests;
    std::any container;
    std::any testElements;
};

// 对位 config/charWidthReader.ts :140 function readCharWidths
inline std::any readCharWidths() { return {}; }

} // namespace nextpilot::plotscope::editor::config_charWidthReader
