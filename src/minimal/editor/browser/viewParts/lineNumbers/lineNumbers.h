// 对位 VSCode 1.148.0 src/vs/editor/browser/viewParts/lineNumbers/lineNumbers.ts。
// 本文件只承载与渲染文本有关的纯逻辑（_getLineRenderLineNumber）；viewParts 的
// ViewPart/overlay 装配在承载层（Scintilla margin）完成，不在此处虚构 overlay 类型。
#pragma once

#include <QString>

#include "editor/common/config/editorOptions.h"

namespace nextpilot::plotscope::editor {

// 对位 lineNumbers.ts:111 `_getLineRenderLineNumber(viewLineNumber)` 中与模型行号相关的部分：
// 基准入参是 view 行号并先经 coordinatesConverter 转模型行（:112-116，折叠/折行时首列不整的真实行
// 返回空串）；本仓 Scintilla margin 逐模型行渲染、无 view/model 两套行号，故直接吃模型行号，
// 折叠/折行的空串分支不适用（已登记为载体差异）。
// lastCursorModelLineNumber 对位 this._lastCursorModelPosition.lineNumber。
inline QString getLineRenderLineNumber(const config::InternalEditorRenderLineNumbersOptions &renderLineNumbers,
                                       int modelLineNumber, int lastCursorModelLineNumber, int lineCount)
{
    // :118 Custom 档：renderFn 直出。
    if (renderLineNumbers.renderType == config::RenderLineNumbersType::Custom && renderLineNumbers.renderFn)
        return renderLineNumbers.renderFn(modelLineNumber);

    // :122-128 Relative：当前行显示绝对行号（基准包 <span class="relative-current-line-number">，
    // 本仓无 DOM，类名面由 margin 样式承担，已登记），其余显示与光标的行距。
    if (renderLineNumbers.renderType == config::RenderLineNumbersType::Relative)
    {
        const int diff = modelLineNumber > lastCursorModelLineNumber ? modelLineNumber - lastCursorModelLineNumber
                                                                     : lastCursorModelLineNumber - modelLineNumber;
        return diff == 0 ? QString::number(modelLineNumber) : QString::number(diff);
    }

    // :130-142 Interval：当前行、10 的倍数行、末行显示；其余空。
    if (renderLineNumbers.renderType == config::RenderLineNumbersType::Interval)
    {
        if (lastCursorModelLineNumber == modelLineNumber)
            return QString::number(modelLineNumber);
        if (modelLineNumber % 10 == 0)
            return QString::number(modelLineNumber);
        if (modelLineNumber == lineCount)
            return QString::number(modelLineNumber);
        return QString();
    }

    // :144 其余（On）：绝对行号。
    return QString::number(modelLineNumber);
}

} // namespace nextpilot::plotscope::editor
