#pragma once

// 对位 VSCode src/vs/editor/contrib/quickAccess/browser/gotoLineQuickAccess.ts（1.148.0）。
//   AbstractGotoLineQuickAccessProvider → :23（GO_TO_LINE_PREFIX ':' :24、
//   GO_TO_OFFSET_PREFIX '::' :25、provideWithoutTextEditor :55、provideWithTextEditor :63、
//   toRange :154、parsePosition :161）

#include <QString>

#include <memory>

#include "base/common/cancellation.h"
#include "editor/contrib/quickAccess/browser/editorNavigationQuickAccess.h"

namespace nextpilot::plotscope::editor {
class ICodeEditor; // 前置声明：本头仅以指针持有编辑器契约面

// 对位 gotoLineQuickAccess.ts :21 IGotoLineQuickPickItem extends IQuickPickItem, Partial<IPosition>。
// 基准的 Partial<IPosition>（lineNumber/column）本仓上提到基础项 quickinput::IQuickPickItem
// 承载（语言差异已登记），此处以公有继承表达 extends，接口体与基准一致为空。
struct IGotoLineQuickPickItem : quickinput::IQuickPickItem
{
};

// 对位 :23 AbstractGotoLineQuickAccessProvider。
// 前缀、活动编辑器来源与 0 基偏移记忆由工作台的 provider 子类给出。
class AbstractGotoLineQuickAccessProvider : public AbstractEditorNavigationQuickAccessProvider
{
public:
    static constexpr const char *GO_TO_LINE_PREFIX = ":";    // 对位 :24
    static constexpr const char *GO_TO_OFFSET_PREFIX = "::"; // 对位 :25

    AbstractGotoLineQuickAccessProvider();

    // 对位 :154 toRange(lineNumber, column)：单点区间。
    static core::Range toRange(int lineNumber = 1, int column = 1);

    // 对位 :161 parsePosition(editor, value)：'::<offset>' 偏移记法、'line,col' / 'line:col' /
    // 'line#col' 行列语法、负值倒推、列按可见列解析到末列。lineNumber 为 0 表示无有效位置。
    struct ParsedPosition
    {
        int lineNumber = 0;
        int column = 0;
        bool inOffsetMode = false;
        QString label;
    };
    ParsedPosition parsePosition(editor::ICodeEditor *editor, const QString &value) const;

protected:
    // 对位 :55 provideWithoutTextEditor(picker)。
    std::unique_ptr<base::IDisposable> provideWithoutTextEditor(quickinput::IQuickPick *picker,
                                                                const foundation::CancellationToken &token) override;

    // 对位 :63 provideWithTextEditor(context, picker, token)。
    std::unique_ptr<base::IDisposable>
    provideWithTextEditor(const IQuickAccessTextEditorContext &context, quickinput::IQuickPick *picker,
                          const foundation::CancellationToken &token,
                          const quickinput::IQuickAccessProviderRunOptions &runOptions) override;

private:
    // 对位 :29 useZeroBasedOffset：基准由 storageService 承载，本仓由子类记忆。
    virtual bool useZeroBasedOffset() const = 0;
    virtual void setUseZeroBasedOffset(bool value) = 0;
};

} // namespace nextpilot::plotscope::editor
