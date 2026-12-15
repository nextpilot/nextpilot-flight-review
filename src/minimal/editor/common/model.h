#pragma once

// 对位 VSCode editor/common/model.ts：ITextModel / ITextSnapshot 契约。
// C++ 承载：纯接口。行号基准 1-based（对位基准 getLineContent(lineNumber:number)）。
// 本仓 dataset 通道经 ChannelTextModel 实现此接口：逻辑行=t,value；snapshot 为视口
// LOD 投影（x,min,max）。minimal 侧只认文本行语义，不认识 dataset——保持零业务壳纯净。
// 方法名逐字对齐基准。

#include "base/common/event.h"
#include "base/common/lifecycle.h"
#include "base/common/uri.h"
#include "editor/common/core/position.h"
#include "editor/common/core/range.h"

#include <QString>

namespace nextpilot::plotscope::editor {

// 对位基准 ITextSnapshot（model.ts:698）：内容快照，read() 返回文本。
class ITextSnapshot
{
public:
    virtual ~ITextSnapshot() = default;
    // 对位基准 read(): string | null。
    virtual QString read() const = 0;
};

// 对位基准 ITextModel（model.ts 接口子集）。
// 事件用 foundation::Event<void>（C++ 零参数特化）；onDidChangeContent 对位基准
// ITextModel.onDidChangeContent（model.ts:1329），此处简化为 void（无变更事件载荷）。
class ITextModel
{
public:
    virtual ~ITextModel() = default;

    // 对位基准 readonly uri: URI。
    virtual const foundation::URI &uri() const = 0;

    // 对位基准 getVersionId(): number。数据代际版本号。
    virtual int getVersionId() const = 0;

    // 对位基准 getValue(eol?, preserveBOM?): string。C++ 省略 eol/BOM 参数。
    virtual QString getValue() const = 0;

    // 对位基准 ITextModel.getEncoding(): string | undefined（model.ts，editorStatus 的
    // encoding 状态栏项数据源）。默认 UTF-8：本仓多数实现（ChannelTextModel/SyntheticTextModel）
    // 不携带编码元数据，按基准"未指定"的兜底显示；编辑器实现（ScintillaEditorWidget）覆写为真实编码。
    virtual QString getEncoding() const { return QStringLiteral("UTF-8"); }

    // 对位基准 ITextModel.getEOL(): string（model.ts，editorStatus 的 EOL 状态栏项数据源）。
    // 返回 "\r\n" 或 "\n"；默认 "\n"（本仓文本行以 \n 归一）。
    virtual QString getEOL() const { return QStringLiteral("\n"); }

    // 对位基准 ITextModel.getOptions().tabSize + insertSpaces（model.ts，editorStatus 的
    // indentation 项数据源）。本仓简化为一对取值，默认 4 空格。
    virtual int tabSize() const { return 4; }
    virtual bool insertSpaces() const { return true; }

    // 对位基准 ITextModel.getLanguageId(): string（editorStatus 的 mode 项数据源）。
    // 默认空串（未标记语言）；SimpleTextEditorModel / SyntheticTextModel 覆写为真实值。
    virtual QString getLanguageId() const { return {}; }

    // 对位基准 createSnapshot(preserveBOM?): ITextSnapshot。
    virtual std::unique_ptr<ITextSnapshot> createSnapshot() const = 0;

    // 对位基准 getLineCount(): number。
    virtual int getLineCount() const = 0;

    // 对位基准 getLineContent(lineNumber): string（1-based）。
    virtual QString getLineContent(int lineNumber) const = 0;

    // 对位基准 isReadonly(): boolean（本仓只需 bool，不需要 IMarkdownString）。
    virtual bool isReadonly() const = 0;

    // 对位基准 onDidChangeContent: Event。
    virtual foundation::Event<void> onDidChangeContent() const = 0;

    // 对位基准 onWillDispose: Event<void>。
    virtual foundation::Event<void> onWillDispose() const = 0;

    // 对位基准 dispose(): void。
    virtual void dispose() = 0;

    // ---- 编辑区标准命令消费面（对位 model.ts 的撤销栈与区间取文）----
    // 默认实现给只读模型（ChannelTextModel / SyntheticTextModel）：它们没有撤销栈，
    // 文本不可变，undo/redo/pushStackElement 静默无操作；getLineMaxColumn 按行内容长度
    // 推出（基准 getLineMaxColumn = 行字符数 + 1），getValueInRange 按行拼。
    //   ITextModel.getLineMaxColumn(lineNumber)   → model.ts（列上限，1 基）
    //   ITextModel.pushStackElement()             → model.ts:1242
    //   ITextModel.undo()                         → model.ts:1307
    //   ITextModel.redo()                         → model.ts:1318
    //   ITextModel.getValueInRange(range)         → model.ts:836
    //   ITextModel.getFullModelRange()            → model.ts:967
    virtual int getLineMaxColumn(int lineNumber) const { return getLineContent(lineNumber).size() + 1; }
    virtual void pushStackElement() {}
    virtual void undo() {}
    virtual void redo() {}
    virtual core::Range getFullModelRange() const
    {
        const int lineCount = getLineCount();
        return core::Range(1, 1, lineCount, getLineMaxColumn(lineCount));
    }
    virtual QString getValueInRange(const core::Range &range) const
    {
        const core::Range r = range; // 构造已归一（start <= end）
        if (r.startLineNumber == r.endLineNumber)
            return getLineContent(r.startLineNumber).mid(r.startColumn - 1, r.endColumn - r.startColumn);
        QString value = getLineContent(r.startLineNumber).mid(r.startColumn - 1);
        for (int line = r.startLineNumber + 1; line < r.endLineNumber; ++line)
        {
            value += QLatin1Char('\n');
            value += getLineContent(line);
        }
        value += QLatin1Char('\n');
        value += getLineContent(r.endLineNumber).left(r.endColumn - 1);
        return value;
    }

    // ---- 位置↔偏移（对位基准 model.ts ITextModel.getOffsetAt/getPositionAt）----
    // 载体差异：基准由文本模型 O(1) 索引实现（getPositionAt 二分 piece tree）；
    // 本仓契约子集以默认实现按行遍历 O(n) 推导，接口名与语义对位基准。
    // 本仓文本行以 \n 归一（每行 EOL 计 1 字符），与 getEOL() 默认 "\n" 一致。
    //
    //   ITextModel.getOffsetAt(position)  → model.ts（1-based 行列 → 0-based 偏移）
    //   ITextModel.getPositionAt(offset)  → model.ts（0-based 偏移 → 1-based 行列）
    virtual int getOffsetAt(const core::Position &position) const
    {
        int offset = 0;
        for (int line = 1; line < position.lineNumber; ++line)
        {
            offset += getLineContent(line).size() + 1; // +1 为 EOL
        }
        offset += position.column - 1;
        return offset;
    }

    virtual core::Position getPositionAt(int offset) const
    {
        if (offset <= 0)
        {
            return core::Position{1, 1};
        }
        const int lineCount = getLineCount();
        int remaining = offset;
        for (int line = 1; line <= lineCount; ++line)
        {
            const int len = getLineContent(line).size();
            if (remaining <= len)
            {
                return core::Position{line, remaining + 1};
            }
            remaining -= len + 1; // +1 为 EOL
        }
        // 越过末尾：钳到末行末列（对位基准 getPositionAt 溢出行为）。
        return core::Position{lineCount, getLineMaxColumn(lineCount)};
    }
};

} // namespace nextpilot::plotscope::editor
