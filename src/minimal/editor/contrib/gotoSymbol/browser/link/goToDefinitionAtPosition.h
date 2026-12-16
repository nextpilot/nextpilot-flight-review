#pragma once

// goToDefinitionAtPosition.h —— 对位 VSCode
// `editor/contrib/gotoSymbol/browser/link/goToDefinitionAtPosition.ts`（1.148.0）。
//
// 基准出处：goToDefinitionAtPosition.ts :35 GotoDefinitionAtPositionEditorContribution
// （:36 ID = 'editor.contrib.gotodefinitionatposition'、:37 MAX_SOURCE_PREVIEW_LINES = 8、
// :59 onMouseMoveOrRelevantKeyDown → startFindDefinitionFromMouse、:66 onExecute →
// gotoDefinition（hasSideBySideModifier 面）→ removeLinkDecorations、:75 onCancel →
// removeLinkDecorations、:149 findDefinition（getDefinitionsAtPosition + 词形装饰）、
// :323 registerEditorContribution(BeforeFirstInteraction)）。
//
// 载体差异（登记）：
//   1. 定义预览悬浮面（contentHover 嵌入 definition preview，:89-95）不承载——
//      装饰承载定义命中（SCI indicator 下划线 + 主题色），预览随 hover widget 面收敛
//      （同 hover 差异 1）。
//   2. 跨文档跳转（editorService.openEditor）→ 单编辑器光标跳转（同 goToCommands
//      差异 2 口径）；openToSide 变体同语义（单编辑器）。
//   3. ITextModelService 解析面 → 载体（同目标 uri 不跳转，登记）。

#include <QObject>

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/common/editorCommon.h"

namespace nextpilot::plotscope::editor {

// 对位 :35 GotoDefinitionAtPositionEditorContribution。
class GotoDefinitionAtPositionEditorContribution : public QObject, public IEditorContribution
{
    Q_OBJECT
public:
    static constexpr const char *ID = "editor.contrib.gotodefinitionatposition"; // 对位 :36 逐字
    static constexpr int MAX_SOURCE_PREVIEW_LINES = 8;                           // 对位 :37 逐字

    explicit GotoDefinitionAtPositionEditorContribution(scintillaeditor::ScintillaEditorWidget *editor,
                                                        QObject *parent = nullptr);
    ~GotoDefinitionAtPositionEditorContribution() override;

    static GotoDefinitionAtPositionEditorContribution *get(scintillaeditor::ScintillaEditorWidget *editor);

    // 对位 :82 startFindDefinitionFromCursor：光标位置装饰刷新（键盘路径 :82-88）。
    void startFindDefinitionFromCursor(int line1, int column1);

    void dispose() override;

private:
    // 对位 :59-64 onMouseMoveOrRelevantKeyDown → startFindDefinitionFromMouse。
    void startFindDefinitionFromMouse(int position);
    // 对位 :149-230 findDefinitionFromMouse：词形命中 → 装饰（indicator 下划线）。
    bool findDefinition(int line1, int column1);
    void removeLinkDecorations(); // 对位 removeLinkDecorations（:230-240）
    // 对位 :66-74 onExecute → gotoDefinition（sideBySide 面 → 载体差异 2 同跳转）。
    void gotoDefinition(int position, bool openToSide);

    scintillaeditor::ScintillaEditorWidget *m_editor = nullptr;
    bool m_hasDecorations = false;
    int m_decoratedStart = -1; // 装饰区间（Scintilla indicator 承载）
    int m_decoratedEnd = -1;
    int m_currentWordAtPositionStart = -1; // 对位 currentWordAtPosition 记账
    int m_currentWordAtPositionEnd = -1;
};

} // namespace nextpilot::plotscope::editor
