#pragma once

#include "bracketPairsImpl.h"

namespace nextpilot::plotscope::editor {

// 括号对彩色化装饰提供者：对位 VSCode
// `editor/common/model/bracketPairsTextModelPart/colorizedBracketPairsDecorationProvider.ts`
// 的 ColorizedBracketPairsDecorationProvider（1.148.0 :20）。
//
// 基准：模型层的 DecorationProvider，按 editor.bracketPairColorization.* 配置产出
// (position, colorLevel) 装饰序列，viewParts 取色绘制；主题色池由 registerThemingParticipant
// 注入。本仓承载：本类仍为模型层纯计算（持配置状态、产出 BracketSpan 序列），Scintilla
// indicator 绘制留在编辑器 widget（对位 registerThemingParticipant 的色池刷新），
// 属载体差异。
class ColorizedBracketPairsDecorationProvider
{
public:
    // 对位 editor.bracketPairColorization.enabled（默认 true）。
    void setEnabled(bool enabled) { m_enabled = enabled; }
    bool isEnabled() const { return m_enabled; }
    // 对位 editor.bracketPairColorization.independentColorPoolPerBracketType（默认 false）。
    void setIndependentColorPoolPerBracketType(bool independent) { m_independentPool = independent; }
    bool independentColorPoolPerBracketType() const { return m_independentPool; }

    // 产出装饰序列；关闭时返回空（基准关闭时 decorations 为空集）。
    QVector<BracketSpan> computeDecorations(const QByteArray &text) const
    {
        if (!m_enabled)
            return {};
        return computeBracketSpans(text, m_independentPool);
    }

private:
    bool m_enabled = true;
    bool m_independentPool = false;
};

} // namespace nextpilot::plotscope::editor
