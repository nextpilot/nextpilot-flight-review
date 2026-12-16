#pragma once

// goToSymbol.h —— 对位 VSCode `editor/contrib/gotoSymbol/browser/goToSymbol.ts`（1.148.0）。
//
// 基准出处：shouldIncludeLocationLink（:18）、getLocationLinks（:36 递归 provider 链）、
// getDefinitionsAtPosition（:63）/ getDeclarationsAtPosition（:70）/
// getImplementationsAtPosition（:77）/ getTypeDefinitionsAtPosition（:84）/
// getReferencesAtPosition（:91 —— compact 语义：结果恰两条时重取不含声明版）、
// _sortedAndDeduped（:110 ReferencesModel 去重）、_executeDefinitionProvider 等
// registerModelAndPositionCommand 六命令（:120-160）。
//
// 载体差异（登记）：
//   1. CancellationToken 参数不承载（同步 provider 契约，同 languageProviders.h 差异）。
//   2. _execute* 命令 (uri, position) 参数经 QVariantMap {uri, lineNumber, column}；
//      uri 不匹配当前聚焦编辑器时返回空（跨文档解析面 gap，同 rename 差异 4）。
//   3. shouldIncludeLocationLink 的 scheme 过滤（walkThroughSnippet 等内部 scheme）
//      不承载——本仓 uri 无多 scheme 面（登记 gap）。

#include <QVariantMap>

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/common/languages/languageProviders.h"

namespace nextpilot::plotscope::editor {

// 对位 getDefinitionsAtPosition（:63）：recursive 参数按基准 _execute*_recursive
// 变体（goToSymbol.ts :106-160）透传 true；本仓 registry 无递归提供者面 →
// 参数承载但递归链空转（语义如实登记）。
QList<LocationLink> getDefinitionsAtPosition(scintillaeditor::ScintillaEditorWidget *editor, int line1, int column1,
                                             bool recursive = false);
// 对位 getDeclarationsAtPosition（:70）。
QList<LocationLink> getDeclarationsAtPosition(scintillaeditor::ScintillaEditorWidget *editor, int line1, int column1,
                                              bool recursive = false);
// 对位 getImplementationsAtPosition（:77）。
QList<LocationLink> getImplementationsAtPosition(scintillaeditor::ScintillaEditorWidget *editor, int line1, int column1,
                                                 bool recursive = false);
// 对位 getTypeDefinitionsAtPosition（:84）。
QList<LocationLink> getTypeDefinitionsAtPosition(scintillaeditor::ScintillaEditorWidget *editor, int line1, int column1,
                                                 bool recursive = false);
// 对位 getReferencesAtPosition（:91）：compact = 结果恰两条且不含声明版只剩一条时取后者。
QList<LocationLink> getReferencesAtPosition(scintillaeditor::ScintillaEditorWidget *editor, int line1, int column1,
                                            bool compact = false, bool recursive = false);
// 对位 :110 _sortedAndDeduped：经 ReferencesModel 排序去重返回 links。
QList<LocationLink> sortedAndDeduped(const QList<LocationLink> &links);

} // namespace nextpilot::plotscope::editor
