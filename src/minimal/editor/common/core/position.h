#pragma once

// 对位 VSCode src/vs/editor/common/core/position.ts 的 Position / IPosition。
// C++ 承载：行列均为 1 基 int（lineNumber/column 语义与基准一致）；基准的
// with/toString 等派生方法按需裁剪，只留比较用的 equals/isBefore/isBeforeOrEqual。
//   IPosition.lineNumber → Position::lineNumber（position.ts:14）
//   IPosition.column     → Position::column（position.ts:19）

namespace nextpilot::plotscope::editor::core {

// 对位 position.ts :9 IPosition：位置数据接口（lineNumber/column）。
// Position implements IPosition —— 字段上提到接口，实现继承（一比一 implements 关系）。
struct IPosition
{
    int lineNumber = 1;
    int column = 1;
};

// 对位 Position implements IPosition。
struct Position : public IPosition
{
    Position() = default;
    // 保持 Position{lineNumber, column} 调用形态（对位基准构造）。
    Position(int lineNumber, int column) : IPosition{lineNumber, column} {}

    // 对位 Position.equals(other)。
    bool equals(const Position &other) const { return lineNumber == other.lineNumber && column == other.column; }
    // 对位 Position.isBefore(other)。
    bool isBefore(const Position &other) const
    {
        return lineNumber < other.lineNumber || (lineNumber == other.lineNumber && column < other.column);
    }
    // 对位 Position.isBeforeOrEqual(other)。
    bool isBeforeOrEqual(const Position &other) const { return equals(other) || isBefore(other); }
};

} // namespace nextpilot::plotscope::editor::core
