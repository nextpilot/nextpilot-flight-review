// 对位基准 1.148.0 src/vs/editor/common/core/text/positionToOffsetImpl.ts（逐字移植）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "base/common/arraysFind.h"

#include "editor/common/core/position.h"
#include "editor/common/core/range.h"
#include "editor/common/core/ranges/offsetRange.h"
#include "editor/common/core/text/textLength.h"

#include <QString>

#include <optional>
#include <vector>

namespace nextpilot::plotscope::editor::core {

// 载体差异（基准的循环模块依赖打破机制）：TS 用 Deps 运行时依赖注入
//（positionToOffsetImpl.ts:52-73 的 IDeps/_setPositionOffsetTransformerDependencies）→
// C++ 无循环 include 问题，直接前置声明 + 在 edits/textEdit.h 完整类型后定义转换方法，
// 不承载 Deps 注入；positionToOffset.h 的 ensureDependenciesAreSet 保留 no-op 对位。
class TextEdit;
class TextReplacement;
class StringEdit;
class StringReplacement;

// 对位 positionToOffsetImpl.ts :52 IDeps：打破循环依赖的类型集契约（具名承载）。
// 基准字段为 typeof 构造器引用；本仓类型直接可见、无需注入（载体差异），以 void* 占位。
struct IDeps
{
    void *StringEditType = nullptr;
    void *StringReplacementType = nullptr;
    void *TextReplacementType = nullptr;
    void *TextEditType = nullptr;
    void *TextLengthType = nullptr;
};

// 对位 positionToOffsetImpl.ts :60 Deps：IDeps 的静态持有者。
class Deps
{
public:
    // 对位 static get deps()：基准未设置时抛错；本仓不注入，返回默认（载体差异）。
    static const IDeps &deps()
    {
        static const IDeps d;
        return d;
    }
};

// 对位 PositionOffsetTransformerBase（positionToOffsetImpl.ts:14）：位置↔偏移变换器基类。
class PositionOffsetTransformerBase
{
public:
    virtual ~PositionOffsetTransformerBase() = default;

    // 对位 abstract getOffset(position)（positionToOffsetImpl.ts:15）。
    virtual int getOffset(const Position &position) const = 0;

    // 对位 getOffsetRange(range)（positionToOffsetImpl.ts:17）。
    OffsetRange getOffsetRange(const Range &range) const
    {
        return OffsetRange(getOffset(range.getStartPosition()), getOffset(range.getEndPosition()));
    }

    // 对位 abstract getPosition(offset)（positionToOffsetImpl.ts:24）。
    virtual Position getPosition(int offset) const = 0;

    // 对位 getRange(offsetRange)（positionToOffsetImpl.ts:26）。
    Range getRange(const OffsetRange &offsetRange) const
    {
        return Range::fromPositions(getPosition(offsetRange.start), getPosition(offsetRange.endExclusive));
    }

    // 对位 getStringEdit(edit)（positionToOffsetImpl.ts:33）。
    StringEdit getStringEdit(const TextEdit &edit) const;

    // 对位 getStringReplacement(edit)（positionToOffsetImpl.ts:38）。
    StringReplacement getStringReplacement(const TextReplacement &edit) const;

    // 对位 getTextReplacement(edit)（positionToOffsetImpl.ts:42）。
    TextReplacement getTextReplacement(const StringReplacement &edit) const;

    // 对位 getTextEdit(edit)（positionToOffsetImpl.ts:46）。
    TextEdit getTextEdit(const StringEdit &edit) const;
};

// 对位 PositionOffsetTransformer（positionToOffsetImpl.ts:75）。
class PositionOffsetTransformer : public PositionOffsetTransformerBase
{
public:
    // 对位 constructor(text)（positionToOffsetImpl.ts:79）。
    explicit PositionOffsetTransformer(const QString &text) : text(text) {}

    const QString text;

    // 对位 getOffset(position)（positionToOffsetImpl.ts:115）。
    int getOffset(const Position &position) const override
    {
        const Position valPos = _validatePosition(position);
        return lineStartOffsetByLineIdx()[static_cast<size_t>(valPos.lineNumber - 1)] + valPos.column - 1;
    }

    // 对位 getPosition(offset)（positionToOffsetImpl.ts:139）。
    Position getPosition(int offset) const override
    {
        const std::vector<int> &starts = lineStartOffsetByLineIdx();
        const int idx = foundation::findLastIdxMonotonous(starts, [offset](const int &v) { return v <= offset; });
        const int lineNumber = idx + 1;
        const int column = offset - starts[static_cast<size_t>(idx)] + 1;
        return Position{lineNumber, column};
    }

    // 对位 getTextLength(offsetRange)（positionToOffsetImpl.ts:146）。
    TextLength getTextLength(const OffsetRange &offsetRange) const
    {
        return TextLength::ofRange(getRange(offsetRange));
    }

    // 对位 get textLength（positionToOffsetImpl.ts:150）。
    TextLength textLength() const
    {
        const int lineIdx = static_cast<int>(lineStartOffsetByLineIdx().size()) - 1;
        return TextLength(lineIdx,
                          static_cast<int>(text.size()) - lineStartOffsetByLineIdx()[static_cast<size_t>(lineIdx)]);
    }

    // 对位 getLineLength(lineNumber)（positionToOffsetImpl.ts:155）。
    int getLineLength(int lineNumber) const
    {
        return lineEndOffsetByLineIdx()[static_cast<size_t>(lineNumber - 1)] -
               lineStartOffsetByLineIdx()[static_cast<size_t>(lineNumber - 1)];
    }

private:
    // 对位 private get lineStartOffsetByLineIdx（positionToOffsetImpl.ts:83）：惰性计算。
    const std::vector<int> &lineStartOffsetByLineIdx() const
    {
        if (!_lineStartOffsetByLineIdx)
        {
            _computeLineOffsets();
        }
        return *_lineStartOffsetByLineIdx;
    }

    // 对位 private get lineEndOffsetByLineIdx（positionToOffsetImpl.ts:90）：惰性计算。
    const std::vector<int> &lineEndOffsetByLineIdx() const
    {
        if (!_lineEndOffsetByLineIdx)
        {
            _computeLineOffsets();
        }
        return *_lineEndOffsetByLineIdx;
    }

    // 对位 private _computeLineOffsets（positionToOffsetImpl.ts:97）。
    void _computeLineOffsets() const
    {
        _lineStartOffsetByLineIdx.emplace();
        _lineEndOffsetByLineIdx.emplace();

        _lineStartOffsetByLineIdx->push_back(0);
        for (int i = 0; i < text.size(); i++)
        {
            if (text[i] == u'\n')
            {
                _lineStartOffsetByLineIdx->push_back(i + 1);
                if (i > 0 && text[i - 1] == u'\r')
                {
                    _lineEndOffsetByLineIdx->push_back(i - 1);
                }
                else
                {
                    _lineEndOffsetByLineIdx->push_back(i);
                }
            }
        }
        _lineEndOffsetByLineIdx->push_back(static_cast<int>(text.size()));
    }

    // 对位 private _validatePosition(position)（positionToOffsetImpl.ts:120）。
    Position _validatePosition(const Position &position) const
    {
        if (position.lineNumber < 1)
        {
            return Position{1, 1};
        }
        const int lineCount = textLength().lineCount + 1;
        if (position.lineNumber > lineCount)
        {
            const int lineLength = getLineLength(lineCount);
            return Position{lineCount, lineLength + 1};
        }
        if (position.column < 1)
        {
            return Position{position.lineNumber, 1};
        }
        const int lineLength = getLineLength(position.lineNumber);
        if (position.column - 1 > lineLength)
        {
            return Position{position.lineNumber, lineLength + 1};
        }
        return position;
    }

    mutable std::optional<std::vector<int>> _lineStartOffsetByLineIdx;
    mutable std::optional<std::vector<int>> _lineEndOffsetByLineIdx;
};

} // namespace nextpilot::plotscope::editor::core
