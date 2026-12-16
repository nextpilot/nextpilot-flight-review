#pragma once

// gotoLineQuickAccess.h —— 对位 VSCode
// `editor/contrib/quickAccess/browser/gotoLineQuickAccess.ts`（1.148.0）。
//
// 基准出处：AbstractGotoLineQuickAccessProvider（:23 GO_TO_LINE_PREFIX ':'/
// GO_TO_OFFSET_PREFIX '::'/:118 parsePosition —— ::<offset> 记法、1/0 基偏移切换、
// 负偏移反向、行列 ':l,c' 语法）、toRange（:170）。
//
// 载体差异（登记）：
//   1. picker 呈现/0 基偏移切换按钮（IQuickInputButton + storageService 记忆）不承载
//      ——useZeroBasedOffset 以构造参数承载；装配面由 workbench ':' provider 同构承载
//      （E1-C2 gap 清理收敛，同 editorNavigationQuickAccess）。
//   2. ScrollType.Smooth reveal 与相对行号临切（:160-165）不承载——revealPosition 承载。

#include <QString>

#include "editor/contrib/quickAccess/browser/editorNavigationQuickAccess.h"

namespace nextpilot::plotscope::editor {

// 对位 :23 AbstractGotoLineQuickAccessProvider。
class AbstractGotoLineQuickAccessProvider : public AbstractEditorNavigationQuickAccessProvider
{
public:
    static constexpr const char *GO_TO_LINE_PREFIX = ":";    // 对位 :24
    static constexpr const char *GO_TO_OFFSET_PREFIX = "::"; // 对位 :25

    explicit AbstractGotoLineQuickAccessProvider(bool useZeroBasedOffset = false)
        : AbstractEditorNavigationQuickAccessProvider(EditorNavigationQuickAccessOptions{true}),
          m_useZeroBasedOffset(useZeroBasedOffset)
    {
    }

    // 对位 :118-170 parsePosition(editor, value)：返回 {lineNumber, column, inOffsetMode,
    // label}。解析规则逐字：':' 前缀；'::' 进入偏移模式；NaN → 提示语；负偏移反向计数；
    // 'l:c' 行列语法；超界收敛到文档末行。
    struct ParsedPosition
    {
        int lineNumber = 0; // 0 = 无效（基准 partial<IPosition> 无值）
        int column = 0;
        bool inOffsetMode = false;
        QString label;
    };
    ParsedPosition parsePosition(scintillaeditor::ScintillaEditorWidget *editor, const QString &value) const;

    // 对位 :96-110 provideWithTextEditor：query 去前缀 → parsePosition → reveal。
    bool provideWithTextEditor(const QuickAccessTextEditorContext &context, const QString &query,
                               QString &error) override;

    // 对位 :170 toRange。
    static void toRange(int lineNumber, int column, core::Range &out);

private:
    bool m_useZeroBasedOffset; // 载体差异 1：useZeroBasedOffset 存储面 → 构造参数
};

} // namespace nextpilot::plotscope::editor
