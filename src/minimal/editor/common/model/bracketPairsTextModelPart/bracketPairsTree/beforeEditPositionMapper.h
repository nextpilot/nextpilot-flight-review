// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/bracketPairsTextModelPart/bracketPairsTree/beforeEditPositionMapper.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::bracketPairsTextModelPart_bracketPairsTree_beforeEditPositionMapper {

class TextEditInfo;
class BeforeEditPositionMapper;
class TextEditInfoCache;

// 对位 bracketPairsTextModelPart/bracketPairsTree/beforeEditPositionMapper.ts :11 class TextEditInfo
class TextEditInfo
{
public:
    std::any startOffset;
    std::any endOffset;
    std::any newLength;
    std::vector<std::any> edits;
    std::any endOffsetBeforeObj;
    std::any endOffsetAfterObj;
    std::any offsetObj;
    std::any textLength;
};

// 对位 bracketPairsTextModelPart/bracketPairsTree/beforeEditPositionMapper.ts :37 class BeforeEditPositionMapper
class BeforeEditPositionMapper
{
public:
    std::vector<std::any> edits;
    std::any endOffsetBeforeObj;
    std::any endOffsetAfterObj;
    std::any offsetObj;
    std::any startOffset;
    std::any endOffset;
    std::any textLength;
};

// 对位 bracketPairsTextModelPart/bracketPairsTree/beforeEditPositionMapper.ts :125 class TextEditInfoCache
class TextEditInfoCache
{
public:
    std::any endOffsetBeforeObj;
    std::any endOffsetAfterObj;
    std::any offsetObj;
    std::any startOffset;
    std::any endOffset;
    std::any textLength;
};

} // namespace nextpilot::plotscope::editor::bracketPairsTextModelPart_bracketPairsTree_beforeEditPositionMapper
