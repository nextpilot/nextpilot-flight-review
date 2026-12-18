#pragma once

// 对位 VSCode src/vs/editor/contrib/quickAccess/browser/gotoSymbolQuickAccess.ts（1.148.0）。
//   AbstractGotoSymbolQuickAccessProvider → :48（PREFIX '@' :49、SCOPE_PREFIX '@:' :50、
//   provideWithoutTextEditor :60、provideWithTextEditor :73、doProvideWithEditorSymbols :141、
//   filterBySymbolKind :247）

#include <QList>
#include <QString>

#include <functional>
#include <memory>

#include "base/common/cancellation.h"
#include "editor/common/languages.h"
#include "editor/contrib/quickAccess/browser/editorNavigationQuickAccess.h"

namespace nextpilot::plotscope::editor {
class ICodeEditor; // 前置声明：本头仅以指针持有编辑器契约面

// 对位 :28 IGotoSymbolQuickPickItem：符号、容器路径与定位区间。
// 基准项自带 location，由 picker 的 selectedItems 取回；本仓项非泛型，跳转行为挂在项自身的
// accept 上（同 platform/quickinput/browser/pickerQuickAccess.ts 的 IGotoSymbolQuickPickItem
// 承载方式）。基准字段对齐：kind/index/score?/uri?/symbolName?/range?/attach?。
struct IGotoSymbolQuickPickItem
{
    QString name; // 对位 symbolName?
    QString containerLabel;
    SymbolKind kind = SymbolKind::Variable; // 对位 kind
    int index = 0;                          // 对位 index
    core::IRange range;                     // 对位 range.decoration
    core::IRange selectionRange;            // 对位 range.selection
    int score = 0;                          // 对位 score? / fuzzyScorer 打分（基准 itemMatches 命中面）
    std::function<void()> attach;           // 对位 attach?(keyMods, event)：本仓无 keyMods/event 面，
                                            // 收敛为无参回调
};

// 对位 :38 IGotoSymbolQuickAccessProviderOptions extends IEditorNavigationQuickAccessOptions。
struct IGotoSymbolQuickAccessProviderOptions : IEditorNavigationQuickAccessOptions
{
    // 对位 openSideBySideDirection?: () => undefined | 'right' | 'down'。
    std::function<QString()> openSideBySideDirection;
    // 对位 handleAccept?: (item: IQuickPickItem) => void。
    std::function<void(const quickinput::IQuickPickItem &)> handleAccept;
};

// 对位 :48 AbstractGotoSymbolQuickAccessProvider。
class AbstractGotoSymbolQuickAccessProvider : public AbstractEditorNavigationQuickAccessProvider
{
public:
    static constexpr const char *PREFIX = "@";        // 对位 :49
    static constexpr const char *SCOPE_PREFIX = "@:"; // 对位 :50

    AbstractGotoSymbolQuickAccessProvider();

protected:
    // 对位 :60 provideWithoutTextEditor(picker)。
    std::unique_ptr<base::IDisposable> provideWithoutTextEditor(quickinput::IQuickPick *picker,
                                                                const foundation::CancellationToken &token) override;

    // 对位 :73 provideWithTextEditor(context, picker, token, runOptions)。
    std::unique_ptr<base::IDisposable>
    provideWithTextEditor(const IQuickAccessTextEditorContext &context, quickinput::IQuickPick *picker,
                          const foundation::CancellationToken &token,
                          const quickinput::IQuickAccessProviderRunOptions &runOptions) override;

    // 对位 :141 doProvideWithEditorSymbols：符号全量拉取 + query 打分过滤（'@:' 前缀 =
    // 按符号类别过滤，基准 :247 filterBySymbolKind）。
    QList<IGotoSymbolQuickPickItem> provideSymbols(editor::ICodeEditor *editor, const QString &query) const;

private:
    // 对位 :247 filterBySymbolKind：'@:' 后缀为符号类别子串（大小写不敏感）。
    static bool filterBySymbolKind(const QString &query, QString &kindFilter);
};

} // namespace nextpilot::plotscope::editor
