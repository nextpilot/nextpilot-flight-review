#pragma once

// foldingCommands.h —— 对位 VSCode `editor/contrib/folding/browser/folding.ts`
// 的 EditorAction 命令面（1.148.0 :546-1260）。
//
// 基准出处：folding.ts 折叠动作族（FoldingAction 基类 :546 + 24 个命令 id）：
//   editor.unfold(:639) editor.unfoldRecursively(:702) editor.fold(:722)
//   editor.toggleFold(:793) editor.foldRecursively(:815) editor.toggleFoldRecursively(:837)
//   editor.foldAllBlockComments(:859) editor.foldAllMarkerRegions(:891)
//   editor.unfoldAllMarkerRegions(:923) editor.foldAllExcept(:955) editor.unfoldAllExcept(:977)
//   editor.foldAll(:998) editor.unfoldAll(:1018) editor.gotoParentFold(:1051)
//   editor.gotoPreviousFold(:1081) editor.gotoNextFold(:1112)
//   editor.createFoldingRangeFromSelection(:1141) editor.removeManualFoldingRanges(:1192)
//   editor.toggleImportFold(:1217) editor.foldLevel1..7(:1263-1275 循环注册)
//   附加命令 _executeFoldingRangeProvider(:1280)。
//
// 载体差异（登记）：
//   1. 基准动作经 FoldingModel（自管折叠区间树）运算；本仓折叠区间由 Lexilla lexer
//      经 Scintilla 内核持有，动作直接映射 SCI_FOLDLINE/SCI_FOLDCHILDREN/SCI_FOLDALL/
//      SCI_FOLDCHILDREN 系消息（语义逐字：contract/expand/toggle 三态对位）。
//   2. 基准 invoke 后 reveal(selection.getStartPosition())；本仓等价：动作收尾调
//      FoldingController::reveal（folding.h :445 对位物）。
//   3. setCollapseStateLevelsUp/Down/AtLevel（foldingModel.ts 算法）→ Scintilla 折叠
//      消息承载：levelsUp=展开祖先（SCI_FOLDLINE expand 逐层向上）、levelsDown=展开
//      后代、AtLevel=按 SC_FOLDLEVELNUMBERMASK 逐行判定后 contract。
//   4. editor.foldAllBlockComments / foldAllMarkerRegions / unfoldAllMarkerRegions /
//      toggleImportFold / createFoldingRangeFromSelection / removeManualFoldingRanges /
//      _executeFoldingRangeProvider 依赖基准 FoldingRangeKind（comment/region/imports）
//      与手工区间维度——Scintilla 折叠区间由 lexer 全权计算，无 kind/手工维度，
//      登记不承载（基准出处 folding.ts:855-1240/:1137/:1280）。
//   5. kbOpts/menuOpts 呈现面（基准 ctor options）不落本仓 editor 层——键位/菜单由
//      workbench 装配登记（editorExtensions.h 文件头块注释的登记差异）。
//   6. 单区间差异：基准 getSelectedLines 对所有 selections 取 startLineNumber；
//      本仓编辑器单选区，取当前选区起始行。

#include "editor/browser/editorExtensions.h"

namespace nextpilot::plotscope::scintillaeditor {
class ScintillaEditorWidget;
}

namespace nextpilot::plotscope::editor {

class FoldingController;

// 对位 abstract class FoldingAction<T> extends EditorAction（folding.ts:546）：
// runEditorCommand 统一解析 FoldingController，无控制器静默（基准 :549-568），收尾 reveal。
class FoldingAction : public EditorAction
{
public:
    using EditorAction::EditorAction;

    QVariant runEditorCommand(const instantiation::ServicesAccessor &accessor,
                              scintillaeditor::ScintillaEditorWidget *editor, const QVariantMap &args) override;

    // 对位 invoke（:547 abstract）：拿到编辑器与控制器后的动作主体。
    virtual QVariant invoke(scintillaeditor::ScintillaEditorWidget *editor, FoldingController *controller,
                            const QVariantMap &args) = 0;

    // 对位 run（:600 空体）：族实体走 runEditorCommand→invoke，run 满足基类抽象。
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

// 对位 FoldingArguments（folding.ts:610）：levels/direction/selectionLines。
struct FoldingArguments
{
    int levels = 0;            // 0 = 未传（基准 undefined）
    QString direction;         // '' = 未传；'up' | 'down'
    QList<int> selectionLines; // 空 = 未传（0 基行号，基准语义）
};

// 对位 foldingArgumentsConstraint（folding.ts:618）：args 形状校验（类型错误拒绝执行）。
bool foldingArgumentsConstraint(const QVariantMap &args);

} // namespace nextpilot::plotscope::editor
