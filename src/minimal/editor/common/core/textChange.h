// 对位基准 1.148.0 src/vs/editor/common/core/textChange.ts（逐字移植）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "editor/common/core/stringBuilder.h"

#include <QByteArray>
#include <QString>

#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::editor::core {

// 载体差异登记（textChange.ts 依赖面）：
//   - 基准 base/common/buffer.ts（582 行）不整体转译：textChange 仅消费
//     writeUInt32BE/readUInt32BE/writeUInt16LE 四个字节序原语（readUInt16LE 由
//     decodeUTF16LE 内部消化），此处按 buffer.ts 同名语义以静态函数承载。
//   - 基准 _readString 经 decodeUTF16LE(b, offset, len) 消费字节缓冲（offset 按字节）；
//     本仓 stringBuilder.decodeUTF16LE 以 char16_t 数组承载（offset 按码元），故
//     _readString 直接从字节缓冲按小端组装 QString，语义与基准 decodeUTF16LE 一致
//     （BOM 保留为 U+FEFF，不吞）。
//   - 基准 TextChange 字段为 readonly public 字段；C++ 以非 const public 字段承载
//     （TextChangeCompressor 需对局部变量重绑赋值，const 成员会删除拷贝赋值）。
//   - str.charCodeAt(i) → str[i].unicode()（QString 即 UTF-16 码元序列）。

namespace detail {

// 对位 buffer.writeUInt32BE(value, offset)（buffer.ts，大端 4 字节）。
inline void writeUInt32BE(QByteArray &b, uint32_t value, int offset)
{
    b[static_cast<qsizetype>(offset + 0)] = static_cast<char>((value >> 24) & 0xFF);
    b[static_cast<qsizetype>(offset + 1)] = static_cast<char>((value >> 16) & 0xFF);
    b[static_cast<qsizetype>(offset + 2)] = static_cast<char>((value >> 8) & 0xFF);
    b[static_cast<qsizetype>(offset + 3)] = static_cast<char>(value & 0xFF);
}

// 对位 buffer.readUInt32BE(offset)（buffer.ts，大端 4 字节）。
inline uint32_t readUInt32BE(const QByteArray &b, int offset)
{
    return (static_cast<uint32_t>(static_cast<uint8_t>(b[static_cast<qsizetype>(offset + 0)])) << 24) |
           (static_cast<uint32_t>(static_cast<uint8_t>(b[static_cast<qsizetype>(offset + 1)])) << 16) |
           (static_cast<uint32_t>(static_cast<uint8_t>(b[static_cast<qsizetype>(offset + 2)])) << 8) |
           static_cast<uint32_t>(static_cast<uint8_t>(b[static_cast<qsizetype>(offset + 3)]));
}

// 对位 buffer.writeUInt16LE(value, offset)（buffer.ts，小端 2 字节）。
inline void writeUInt16LE(QByteArray &b, uint16_t value, int offset)
{
    b[static_cast<qsizetype>(offset + 0)] = static_cast<char>(value & 0xFF);
    b[static_cast<qsizetype>(offset + 1)] = static_cast<char>((value >> 8) & 0xFF);
}

} // namespace detail

// 对位 textChange.ts:14 `function escapeNewLine(str: string): string`。
inline QString escapeNewLine(const QString &str)
{
    QString out = str;
    out.replace(QLatin1Char('\n'), QStringLiteral("\\n"));
    out.replace(QLatin1Char('\r'), QStringLiteral("\\r"));
    return out;
}

// 对位 textChange.ts:19 `export class TextChange`。
class TextChange
{
public:
    int oldPosition = 0; // 基准 readonly oldPosition
    QString oldText;     // 基准 readonly oldText
    int newPosition = 0; // 基准 readonly newPosition
    QString newText;     // 基准 readonly newText

    TextChange(int p_oldPosition, const QString &p_oldText, int p_newPosition, const QString &p_newText)
        : oldPosition(p_oldPosition), oldText(p_oldText), newPosition(p_newPosition), newText(p_newText)
    {
    }

    // 对位 :20 get oldLength()。
    int oldLength() const { return oldText.size(); }

    // 对位 :24 get oldEnd()。
    int oldEnd() const { return oldPosition + oldText.size(); }

    // 对位 :28 get newLength()。
    int newLength() const { return newText.size(); }

    // 对位 :32 get newEnd()。
    int newEnd() const { return newPosition + newText.size(); }

    // 对位 :38 toString()。
    QString toString() const
    {
        if (oldText.size() == 0)
        {
            return QStringLiteral("(insert@%1 \"%2\")").arg(oldPosition).arg(escapeNewLine(newText));
        }
        if (newText.size() == 0)
        {
            return QStringLiteral("(delete@%1 \"%2\")").arg(oldPosition).arg(escapeNewLine(oldText));
        }
        return QStringLiteral("(replace@%1 \"%2\" with \"%3\")")
            .arg(oldPosition)
            .arg(escapeNewLine(oldText))
            .arg(escapeNewLine(newText));
    }

private:
    // 对位 :46 static _writeStringSize(str: string): number。
    static int _writeStringSize(const QString &str) { return 4 + 2 * str.size(); }

    // 对位 :50 static _writeString(b: Uint8Array, str: string, offset: number): number。
    static int _writeString(QByteArray &b, const QString &str, int offset)
    {
        const int len = str.size();
        detail::writeUInt32BE(b, static_cast<uint32_t>(len), offset);
        offset += 4;
        for (int i = 0; i < len; i++)
        {
            detail::writeUInt16LE(b, str[i].unicode(), offset);
            offset += 2;
        }
        return offset;
    }

    // 对位 :59 static _readString(b: Uint8Array, offset: number): string。
    // 载体差异：基准经 decodeUTF16LE 消费字节缓冲，此处直接按小端组装码元
    //（语义一致，见文件头登记）。
    static QString _readString(const QByteArray &b, int offset)
    {
        const int len = static_cast<int>(detail::readUInt32BE(b, offset));
        offset += 4;
        QString result;
        result.reserve(len);
        for (int i = 0; i < len; i++)
        {
            const char16_t unit =
                static_cast<char16_t>(static_cast<uint8_t>(b[static_cast<qsizetype>(offset + 2 * i)])) |
                static_cast<char16_t>(static_cast<uint8_t>(b[static_cast<qsizetype>(offset + 2 * i + 1)])) << 8;
            result.append(QChar(unit));
        }
        return result;
    }

public:
    // 对位 :66 writeSize(): number。
    int writeSize() const
    {
        return 4   // oldPosition
               + 4 // newPosition
               + _writeStringSize(oldText) + _writeStringSize(newText);
    }

    // 对位 :75 write(b: Uint8Array, offset: number): number。
    int write(QByteArray &b, int offset) const
    {
        detail::writeUInt32BE(b, static_cast<uint32_t>(oldPosition), offset);
        offset += 4;
        detail::writeUInt32BE(b, static_cast<uint32_t>(newPosition), offset);
        offset += 4;
        offset = _writeString(b, oldText, offset);
        offset = _writeString(b, newText, offset);
        return offset;
    }

    // 对位 :83 static read(b: Uint8Array, offset: number, dest: TextChange[]): number。
    static int read(const QByteArray &b, int offset, std::vector<TextChange> &dest)
    {
        const int p_oldPosition = static_cast<int>(detail::readUInt32BE(b, offset));
        offset += 4;
        const int p_newPosition = static_cast<int>(detail::readUInt32BE(b, offset));
        offset += 4;
        const QString p_oldText = _readString(b, offset);
        offset += _writeStringSize(p_oldText);
        const QString p_newText = _readString(b, offset);
        offset += _writeStringSize(p_newText);
        dest.emplace_back(p_oldPosition, p_oldText, p_newPosition, p_newText);
        return offset;
    }
};

// 对位 textChange.ts:96 `export function compressConsecutiveTextChanges(prevEdits, currEdits)`。
std::vector<TextChange> compressConsecutiveTextChanges(const std::vector<TextChange> *prevEdits,
                                                       const std::vector<TextChange> &currEdits);

// 对位 textChange.ts:103 `class TextChangeCompressor`。
class TextChangeCompressor
{
public:
    // 对位 :106 constructor(prevEdits: TextChange[], currEdits: TextChange[])。
    TextChangeCompressor(const std::vector<TextChange> &prevEdits, const std::vector<TextChange> &currEdits)
        : _prevEdits(prevEdits), _currEdits(currEdits)
    {
        _prevLen = static_cast<int>(_prevEdits.size());
        _currLen = static_cast<int>(_currEdits.size());
    }

    // 对位 :119 compress(): TextChange[]。
    std::vector<TextChange> compress()
    {
        int prevIndex = 0;
        int currIndex = 0;

        std::optional<TextChange> prevEdit = _getPrev(prevIndex);
        std::optional<TextChange> currEdit = _getCurr(currIndex);

        while (prevIndex < _prevLen || currIndex < _currLen)
        {
            if (!prevEdit.has_value())
            {
                _acceptCurr(*currEdit);
                currEdit = _getCurr(++currIndex);
                continue;
            }

            if (!currEdit.has_value())
            {
                _acceptPrev(*prevEdit);
                prevEdit = _getPrev(++prevIndex);
                continue;
            }

            if (currEdit->oldEnd() <= prevEdit->newPosition)
            {
                _acceptCurr(*currEdit);
                currEdit = _getCurr(++currIndex);
                continue;
            }

            if (prevEdit->newEnd() <= currEdit->oldPosition)
            {
                _acceptPrev(*prevEdit);
                prevEdit = _getPrev(++prevIndex);
                continue;
            }

            if (currEdit->oldPosition < prevEdit->newPosition)
            {
                const std::pair<TextChange, TextChange> split =
                    _splitCurr(*currEdit, prevEdit->newPosition - currEdit->oldPosition);
                _acceptCurr(split.first);
                currEdit = split.second;
                continue;
            }

            if (prevEdit->newPosition < currEdit->oldPosition)
            {
                const std::pair<TextChange, TextChange> split =
                    _splitPrev(*prevEdit, currEdit->oldPosition - prevEdit->newPosition);
                _acceptPrev(split.first);
                prevEdit = split.second;
                continue;
            }

            // At this point, currEdit.oldPosition === prevEdit.newPosition

            TextChange mergePrev = *prevEdit;
            TextChange mergeCurr = *currEdit;

            if (currEdit->oldEnd() == prevEdit->newEnd())
            {
                mergePrev = *prevEdit;
                mergeCurr = *currEdit;
                prevEdit = _getPrev(++prevIndex);
                currEdit = _getCurr(++currIndex);
            }
            else if (currEdit->oldEnd() < prevEdit->newEnd())
            {
                const std::pair<TextChange, TextChange> split = _splitPrev(*prevEdit, currEdit->oldLength());
                mergePrev = split.first;
                mergeCurr = *currEdit;
                prevEdit = split.second;
                currEdit = _getCurr(++currIndex);
            }
            else
            {
                const std::pair<TextChange, TextChange> split = _splitCurr(*currEdit, prevEdit->newLength());
                mergePrev = *prevEdit;
                mergeCurr = split.first;
                prevEdit = _getPrev(++prevIndex);
                currEdit = split.second;
            }

            // 对位 `this._result[this._resultLen++] = new TextChange(...)`（C++ push_back 等价）。
            _result.emplace_back(mergePrev.oldPosition, mergePrev.oldText, mergeCurr.newPosition, mergeCurr.newText);
            _prevDeltaOffset += mergePrev.newLength() - mergePrev.oldLength();
            _currDeltaOffset += mergeCurr.newLength() - mergeCurr.oldLength();
        }

        const std::vector<TextChange> merged = _merge(_result);
        const std::vector<TextChange> cleaned = _removeNoOps(merged);
        return cleaned;
    }

private:
    // 对位 :207 _acceptCurr(currEdit: TextChange): void。
    void _acceptCurr(const TextChange &currEdit)
    {
        _result.push_back(_rebaseCurr(_prevDeltaOffset, currEdit));
        _currDeltaOffset += currEdit.newLength() - currEdit.oldLength();
    }

    // 对位 :212 _getCurr(currIndex: number): TextChange | null。
    std::optional<TextChange> _getCurr(int currIndex) const
    {
        return (currIndex < _currLen ? std::optional<TextChange>(_currEdits[static_cast<size_t>(currIndex)])
                                     : std::nullopt);
    }

    // 对位 :217 _acceptPrev(prevEdit: TextChange): void。
    void _acceptPrev(const TextChange &prevEdit)
    {
        _result.push_back(_rebasePrev(_currDeltaOffset, prevEdit));
        _prevDeltaOffset += prevEdit.newLength() - prevEdit.oldLength();
    }

    // 对位 :222 _getPrev(prevIndex: number): TextChange | null。
    std::optional<TextChange> _getPrev(int prevIndex) const
    {
        return (prevIndex < _prevLen ? std::optional<TextChange>(_prevEdits[static_cast<size_t>(prevIndex)])
                                     : std::nullopt);
    }

    // 对位 :227 static _rebaseCurr(prevDeltaOffset: number, currEdit: TextChange): TextChange。
    static TextChange _rebaseCurr(int prevDeltaOffset, const TextChange &currEdit)
    {
        return TextChange(currEdit.oldPosition - prevDeltaOffset, currEdit.oldText, currEdit.newPosition,
                          currEdit.newText);
    }

    // 对位 :236 static _rebasePrev(currDeltaOffset: number, prevEdit: TextChange): TextChange。
    static TextChange _rebasePrev(int currDeltaOffset, const TextChange &prevEdit)
    {
        return TextChange(prevEdit.oldPosition, prevEdit.oldText, prevEdit.newPosition + currDeltaOffset,
                          prevEdit.newText);
    }

    // 对位 :245 static _splitPrev(edit: TextChange, offset: number): [TextChange, TextChange]。
    static std::pair<TextChange, TextChange> _splitPrev(const TextChange &edit, int offset)
    {
        const QString preText = edit.newText.left(offset);
        const QString postText = edit.newText.mid(offset);

        return {TextChange(edit.oldPosition, edit.oldText, edit.newPosition, preText),
                TextChange(edit.oldEnd(), QString(), edit.newPosition + offset, postText)};
    }

    // 对位 :262 static _splitCurr(edit: TextChange, offset: number): [TextChange, TextChange]。
    static std::pair<TextChange, TextChange> _splitCurr(const TextChange &edit, int offset)
    {
        const QString preText = edit.oldText.left(offset);
        const QString postText = edit.oldText.mid(offset);

        return {TextChange(edit.oldPosition, preText, edit.newPosition, edit.newText),
                TextChange(edit.oldPosition + offset, postText, edit.newEnd(), QString())};
    }

    // 对位 :279 static _merge(edits: TextChange[]): TextChange[]。
    static std::vector<TextChange> _merge(const std::vector<TextChange> &edits)
    {
        if (edits.empty())
        {
            return edits;
        }

        std::vector<TextChange> result;
        result.reserve(edits.size());

        TextChange prev = edits[0];
        for (size_t i = 1; i < edits.size(); i++)
        {
            const TextChange &curr = edits[i];

            if (prev.oldEnd() == curr.oldPosition)
            {
                // Merge into `prev`
                prev = TextChange(prev.oldPosition, prev.oldText + curr.oldText, prev.newPosition,
                                  prev.newText + curr.newText);
            }
            else
            {
                result.push_back(prev);
                prev = curr;
            }
        }
        result.push_back(prev);

        return result;
    }

    // 对位 :304 static _removeNoOps(edits: TextChange[]): TextChange[]。
    static std::vector<TextChange> _removeNoOps(const std::vector<TextChange> &edits)
    {
        if (edits.empty())
        {
            return edits;
        }

        std::vector<TextChange> result;
        result.reserve(edits.size());

        for (const TextChange &edit : edits)
        {
            if (edit.oldText == edit.newText)
            {
                continue;
            }
            result.push_back(edit);
        }

        return result;
    }

    const std::vector<TextChange> &_prevEdits;
    const std::vector<TextChange> &_currEdits;

    std::vector<TextChange> _result;

    int _prevLen = 0;
    int _prevDeltaOffset = 0;

    int _currLen = 0;
    int _currDeltaOffset = 0;
};

// 对位 textChange.ts:96 `compressConsecutiveTextChanges(prevEdits: TextChange[] | null, currEdits: TextChange[])`。
// 载体差异：基准 null 分支以指针承载（空 vector 与 null 语义分开）。
inline std::vector<TextChange> compressConsecutiveTextChanges(const std::vector<TextChange> *prevEdits,
                                                              const std::vector<TextChange> &currEdits)
{
    if (prevEdits == nullptr || prevEdits->empty())
    {
        return currEdits;
    }
    TextChangeCompressor compressor(*prevEdits, currEdits);
    return compressor.compress();
}

} // namespace nextpilot::plotscope::editor::core
