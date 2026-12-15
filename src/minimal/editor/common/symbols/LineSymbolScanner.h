#pragma once

// LineSymbolScanner.h —— 逐行正则扫描的公共工具（本仓内置 DocumentSymbolProvider 共用）。
//
// 基准对照：VSCode 的符号来自各语言扩展的 DocumentSymbolProvider（多数基于 tree-sitter/
// LSP）。本仓没有语言服务器，内置 provider 用"声明行正则"产顶层符号，属承载裁剪：
// 契约（DocumentSymbol/Provider/Registry）与基准 1:1，取数手段是轻量替代。
//
// 规则表在调用期构造（不用静态对象），避免静态初始化抛异常触发 clang-tidy
// bugprone-throwing-static-initialization。

#include "editor/contrib/documentSymbols/browser/documentSymbols.h"

#include <QByteArray>
#include <QList>
#include <QRegularExpression>

namespace nextpilot::plotscope::editor {

// 符号作用域风格：声明符号 range.endLineNumber 与 children 层级如何确定。
// 对位基准：VSCode 的 DocumentSymbolProvider 返回带完整 range/children 的符号树
// （多数由 tree-sitter/LSP 提供）；本仓用轻量扫描器模拟，需显式知道语言的分隔风格。
enum class SymbolScopeStyle
{
    None,       // 无作用域（如变量），range 仅声明行
    Braces,     // 花括号定界（C/C++/JS/TS）：从声明行的首个 '{' 配对到匹配的 '}'
    Indentation // 缩进定界（Python）：从声明行到下一个缩进不更深的非空行之前
};

// 一条声明规则：匹配到的第 1 个捕获组是符号名。
struct LineSymbolRule
{
    QRegularExpression pattern;
    SymbolKind kind;
    SymbolScopeStyle scope = SymbolScopeStyle::Braces;
};

// 对位基准 provider 的 provideDocumentSymbols：扫全文产顶层符号（最多 maxSymbols 条，
// 防止超大文件把面板拖垮；基准由 token 取消机制兜底，本仓用条数上限）。
QList<DocumentSymbol> scanLineSymbols(const QByteArray &source, const QList<LineSymbolRule> &rules,
                                      int maxSymbols = 500);

} // namespace nextpilot::plotscope::editor
