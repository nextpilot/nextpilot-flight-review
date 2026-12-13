#pragma once

#include "editor/common/documentSymbols.h"

#include <QStringList>

namespace nextpilot::plotscope::scintillaeditor {

// 面包屑符号路径逻辑层：对位 VSCode `breadcrumbsModel.ts` / `outlineModel.ts` 的
// 符号路径构造——从文档符号树中找出覆盖当前光标行的嵌套符号链（从外到内）。
// 纯函数，不依赖 UI；文件段由 widget 层加（本仓单文件编辑器场景，对应基准 filePath 段）。

struct BreadcrumbSymbol
{
    QString name;
    ::nextpilot::plotscope::editor::SymbolKind kind = ::nextpilot::plotscope::editor::SymbolKind::Variable;
    int line = 1; // selectionRange 起始行（1 基），点击 reveal 用。
};

// 在符号树中深度优先找覆盖 line 的最深符号链。range.startLineNumber..endLineNumber 含端点。
// 返回从最外层到最内层的符号；无覆盖时返回空（面包屑只显示文件段）。
inline QList<BreadcrumbSymbol> findBreadcrumbPath(const QList<::nextpilot::plotscope::editor::DocumentSymbol> &symbols,
                                                  int line)
{
    for (const auto &symbol : symbols)
    {
        if (line < symbol.range.startLineNumber || line > symbol.range.endLineNumber)
            continue;
        QList<BreadcrumbSymbol> path;
        path.append(BreadcrumbSymbol{symbol.name, symbol.kind, symbol.selectionRange.startLineNumber});
        const QList<BreadcrumbSymbol> childPath = findBreadcrumbPath(symbol.children, line);
        for (const BreadcrumbSymbol &child : childPath)
            path.append(child);
        return path;
    }
    return {};
}

} // namespace nextpilot::plotscope::scintillaeditor
