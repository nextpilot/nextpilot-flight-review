// 对位基准 1.148.0 src/vs/editor/common/core/text/getPositionOffsetTransformerFromTextModel.ts（逐字移植）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "editor/common/core/position.h"
#include "editor/common/core/text/positionToOffset.h"
#include "editor/common/model.h"

#include <memory>

namespace nextpilot::plotscope::editor::core {

// 对位 :14 `class PositionOffsetTransformerWithTextModel extends PositionOffsetTransformerBase`。
class PositionOffsetTransformerWithTextModel : public PositionOffsetTransformerBase
{
public:
    // 对位 :15 constructor(private readonly _textModel: ITextModel)。
    // 载体差异：基准隐式持有引用语义，C++ 显式引用成员（调用方保证模型存活期覆盖转换器）。
    explicit PositionOffsetTransformerWithTextModel(ITextModel &textModel) : _textModel(textModel) {}

    // 对位 :19 override getOffset(position: Position): number。
    int getOffset(const Position &position) const override { return _textModel.getOffsetAt(position); }

    // 对位 :23 override getPosition(offset: number): Position。
    Position getPosition(int offset) const override { return _textModel.getPositionAt(offset); }

private:
    ITextModel &_textModel;
};

// 对位 getPositionOffsetTransformerFromTextModel(textModel: ITextModel): PositionOffsetTransformerBase
//（getPositionOffsetTransformerFromTextModel.ts:9）。载体差异：基准返回 `new ...` 类实例
//（引用语义），C++ 按 unique_ptr<PositionOffsetTransformerBase> 承载多态对象生命周期
//（按值返回会切片）；定义后置到类定义之后。
inline std::unique_ptr<PositionOffsetTransformerBase> getPositionOffsetTransformerFromTextModel(ITextModel &textModel)
{
    return std::make_unique<PositionOffsetTransformerWithTextModel>(textModel);
}

} // namespace nextpilot::plotscope::editor::core
