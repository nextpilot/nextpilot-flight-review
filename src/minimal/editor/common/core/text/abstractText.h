// 对位基准 1.148.0 src/vs/editor/common/core/text/abstractText.ts（逐字移植）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "base/common/assert.h"
#include "base/common/strings.h"

#include "editor/common/core/position.h"
#include "editor/common/core/range.h"
#include "editor/common/core/ranges/lineRange.h"
#include "editor/common/core/ranges/offsetRange.h"
#include "editor/common/core/text/positionToOffsetImpl.h"
#include "editor/common/core/text/textLength.h"

#include <QString>

#include <functional>
#include <limits>
#include <optional>
#include <vector>

namespace nextpilot::plotscope::editor::core {

// 对位 AbstractText（abstractText.ts:15）：文本抽象基类。
class AbstractText
{
public:
    virtual ~AbstractText() = default;

    // 对位 abstract getValueOfRange(range)（abstractText.ts:16）。
    virtual QString getValueOfRange(const Range &range) const = 0;

    // 对位 abstract readonly length（abstractText.ts:17）。
    virtual TextLength length() const = 0;

    // 对位 get endPositionExclusive（abstractText.ts:19）。
    Position endPositionExclusive() const { return length().addToPosition(Position(1, 1)); }

    // 对位 get lineRange（abstractText.ts:23）。
    LineRange lineRange() const { return length().toLineRange(); }

    // 对位 getValue()（abstractText.ts:27）。
    QString getValue() const { return getValueOfRange(length().toRange()); }

    // 对位 getValueOfOffsetRange(range)（abstractText.ts:31）。
    QString getValueOfOffsetRange(const OffsetRange &range) const
    {
        return getValueOfRange(getTransformer().getRange(range));
    }

    // 对位 getLineLength(lineNumber)（abstractText.ts:35）。virtual：基准 LineBasedText 覆盖它。
    // 载体差异：Number.MAX_SAFE_INTEGER 列 → int 上限（本仓「到行尾」语义既有惯例）。
    virtual int getLineLength(int lineNumber) const
    {
        return static_cast<int>(getValueOfRange(Range(lineNumber, 1, lineNumber, std::numeric_limits<int>::max())).size());
    }

    // 对位 getTransformer()（abstractText.ts:41）：惰性构造变换器。
    PositionOffsetTransformer getTransformer() const
    {
        if (!_transformer)
        {
            _transformer.emplace(getValue());
        }
        return *_transformer;
    }

    // 对位 getLineAt(lineNumber)（abstractText.ts:48）。
    QString getLineAt(int lineNumber) const
    {
        return getValueOfRange(Range(lineNumber, 1, lineNumber, std::numeric_limits<int>::max()));
    }

    // 对位 getLines()（abstractText.ts:52）。
    std::vector<QString> getLines() const
    {
        const QString value = getValue();
        return foundation::strings::splitLines(value);
    }

    // 对位 getLinesOfRange(range)（abstractText.ts:57）。
    std::vector<QString> getLinesOfRange(const LineRange &range) const
    {
        std::vector<QString> result;
        for (const int lineNumber : range.mapToLineArray([](int n) { return n; }))
        {
            result.push_back(getLineAt(lineNumber));
        }
        return result;
    }

    // 对位 equals(other)（abstractText.ts:61）。
    bool equals(const AbstractText &other) const
    {
        if (this == &other)
        {
            return true;
        }
        return getValue() == other.getValue();
    }

private:
    mutable std::optional<PositionOffsetTransformer> _transformer;
};

// 对位 LineBasedText（abstractText.ts:69）：按行访问的文本。
class LineBasedText : public AbstractText
{
public:
    // 对位 constructor(_getLineContent, _lineCount)（abstractText.ts:70）。
    LineBasedText(const std::function<QString(int lineNumber)> &_getLineContent, int _lineCount)
        : _getLineContent(_getLineContent), _lineCount(_lineCount)
    {
        (foundation::assert)(_lineCount >= 1);
    }

    // 对位 getValueOfRange(range)（abstractText.ts:79）。
    QString getValueOfRange(const Range &range) const override
    {
        if (range.startLineNumber == range.endLineNumber)
        {
            return _getLineContent(range.startLineNumber).mid(range.startColumn - 1, range.endColumn - 1 - (range.startColumn - 1));
        }
        QString result = _getLineContent(range.startLineNumber).mid(range.startColumn - 1);
        for (int i = range.startLineNumber + 1; i < range.endLineNumber; i++)
        {
            result += QLatin1Char('\n') + _getLineContent(i);
        }
        result += QLatin1Char('\n') + _getLineContent(range.endLineNumber).left(range.endColumn - 1);
        return result;
    }

    // 对位 getLineLength(lineNumber)（abstractText.ts:91）。
    int getLineLength(int lineNumber) const override
    {
        return static_cast<int>(_getLineContent(lineNumber).size());
    }

    // 对位 get length（abstractText.ts:95）。
    TextLength length() const override
    {
        const QString lastLine = _getLineContent(_lineCount);
        return TextLength(_lineCount - 1, static_cast<int>(lastLine.size()));
    }

private:
    const std::function<QString(int lineNumber)> _getLineContent;
    const int _lineCount;
};

// 对位 ArrayText（abstractText.ts:101）。
class ArrayText : public LineBasedText
{
public:
    explicit ArrayText(const std::vector<QString> &lines)
        // 载体差异：基准 TS 传数组引用且对象持有引用即可存活；C++ 传入临时 vector 时
        // 引用捕获会悬空（全表达式结束即析构），故 lambda 按值捕获副本。
        : LineBasedText([lines](int lineNumber) { return lines[static_cast<size_t>(lineNumber - 1)]; },
                        static_cast<int>(lines.size()))
    {
    }
};

// 对位 StringText（abstractText.ts:110）。
class StringText : public AbstractText
{
public:
    // 对位 constructor(value)（abstractText.ts:113）。
    explicit StringText(const QString &value) : _value(value), _t(_value) {}

    const QString &value() const { return _value; }

    // 对位 getValueOfRange(range)（abstractText.ts:118）。
    QString getValueOfRange(const Range &range) const override
    {
        return _t.getOffsetRange(range).substring(_value);
    }

    // 对位 get length（abstractText.ts:122）。
    TextLength length() const override { return _t.textLength(); }

    // 对位 override getTransformer()（abstractText.ts:127）：返回缓存变换器。
    PositionOffsetTransformer getTransformer() const { return _t; }

private:
    const QString _value;
    const PositionOffsetTransformer _t;
};

} // namespace nextpilot::plotscope::editor::core
