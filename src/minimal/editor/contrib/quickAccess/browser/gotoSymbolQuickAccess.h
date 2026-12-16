#pragma once

// gotoSymbolQuickAccess.h —— 对位 VSCode
// `editor/contrib/quickAccess/browser/gotoSymbolQuickAccess.ts`（1.148.0）。
//
// 基准出处：AbstractGotoSymbolQuickAccessProvider（:48 PREFIX '@'、SCOPE_PREFIX '@:'、
// :73 provideWithTextEditor、:141 doProvideWithEditorSymbols —— DocumentSymbolProvider
// 全量拉取 + prepareQuery（@: 范围过滤）+ fuzzyScorer 打分排序）、
// IGotoSymbolQuickPickItem（:28）。
//
// 载体差异（登记）：
//   1. picker 呈现/ariaLabel/gotoToSymbol 的 peek 分支（:300 accept → Peek/GoToLocation）
//      候选产出 + 命中跳转语义承载；装配面由 workbench '@' provider 同构承载
//      （E1-C2 gap 清理收敛，同 editorNavigationQuickAccess）。
//   2. 拉取源：DocumentSymbolProviderRegistry（documentSymbols.h 先例）——基准
//      ILanguageFeaturesService.documentSymbolProvider 同构。

#include <QString>

#include "editor/common/languages.h"
#include "editor/contrib/quickAccess/browser/editorNavigationQuickAccess.h"

namespace nextpilot::plotscope::editor {

// 对位 :28 IGotoSymbolQuickPickItem（候选承载：符号 + 容器路径）。
struct GotoSymbolQuickPickItem
{
    QString name;
    QString containerLabel;
    SymbolKind kind = SymbolKind::Variable;
    Range range;
    Range selectionRange;
    int score = 0; // fuzzyScorer 打分（基准 itemMatches 命中面）
};

// 对位 :48 AbstractGotoSymbolQuickAccessProvider。
class AbstractGotoSymbolQuickAccessProvider : public AbstractEditorNavigationQuickAccessProvider
{
public:
    static constexpr const char *PREFIX = "@";        // 对位 :49
    static constexpr const char *SCOPE_PREFIX = "@:"; // 对位 :50

    AbstractGotoSymbolQuickAccessProvider()
        : AbstractEditorNavigationQuickAccessProvider(EditorNavigationQuickAccessOptions{true})
    {
    }

    // 对位 :141 doProvideWithEditorSymbols：符号全量拉取 + query 打分过滤（'@:' 前缀 =
    // 按符号类别过滤，基准 :247 filterBySymbolKind）。
    QList<GotoSymbolQuickPickItem> provideSymbols(scintillaeditor::ScintillaEditorWidget *editor,
                                                  const QString &query) const;

    bool provideWithTextEditor(const QuickAccessTextEditorContext &context, const QString &query,
                               QString &error) override;

private:
    // 对位 :247 filterBySymbolKind：'@:' 后缀为符号类别子串（大小写不敏感）。
    static bool filterBySymbolKind(const QString &query, QString &kindFilter);
};

} // namespace nextpilot::plotscope::editor
