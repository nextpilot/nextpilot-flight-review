#pragma once

// goToCommands.h —— 对位 VSCode
// `editor/contrib/gotoSymbol/browser/goToCommands.ts`（1.148.0）。
//
// 基准出处：SymbolNavigationAction（:75 abstract：runEditorCommand 采集 →
// altAction 链 → :144 无结果 MessageController.showMessage → _onResult
// goto/peek 双分支）、DefinitionAction（:253）、DeclarationAction（:380）、
// TypeDefinitionAction（:467）、ImplementationAction（:553）、ReferencesAction
// （:644 abstract）、registerAction2 五类 11 动作（GoToDefinitionAction :274 /
// OpenDefinitionToSideAction :314 / PeekDefinitionAction :343 / GoToDeclarationAction
// :401 / PeekDeclarationAction :440 / GoToTypeDefinitionAction :488 /
// PeekTypeDefinitionAction :523 / GoToImplementationAction :574 /
// PeekImplementationAction :609 / GoToReferencesAction :661 / PeekReferencesAction
// :702）、GenericGoToLocationAction（:735）、goToLocations 命令（:770-806）、
// peekLocations 命令（:808-830）、findReferences 命令（:834-855）、
// showReferences 别名（:859 registerCommandAlias → peekLocations）。
//
// 载体差异（登记）：
//   1. revealDefinitionAside（:314，分栏打开）不承载——本仓编辑器无分栏 editor pane
//      面（登记 gap）；aside 变体与 goto 变体同语义（单编辑器）。
//   2. goToLocations/peekLocations/findReferences 注册式命令（:770-856）→
//      CommandsRegistry 命令承载（args QVariantMap，形状按基准：resource uri /
//      position{lineNumber,column} / locations[{uri,range} 或
//      {targetUri,targetRange}] / multiple / noResultsMessage / openInPeek）；
//      'editor.action.goToLocation'（:743）只是 GenericGoToLocationAction 的类 id、
//      无 CommandsRegistry 注册 → 不承载独立命令；四条 CommandsRegistry 别名
//      （:310 goToDeclaration → revealDefinition / :339 openDeclarationToTheSide →
//      revealDefinitionAside / :372 previewDeclaration → peekDefinition / :859
//      showReferences → peekLocations）均经 CommandsRegistry::registerCommandAlias
//      承载。
//   3. _onResult 分支全对位（:174-201）：openInPeek 或（'peek' 且 >1 目标）→
//      ReferencesController.toggleWidget；否则首目标跳转（_openReference 载体：
//      单编辑器直跳，跨文件 openCodeEditor 面未实现——跨 uri 目标跳转仅承载
//      当前文档，差异登记）；'gotoAndPeek' 且 >1 目标 → 跳转后再开 peek；
//      'goto' → SymbolNavigationService.put。
//   4. editor.getOption(EditorOption.gotoLocation).multipleXxx / alternativeXxxCommand
//      配置键未实现（editorOptions gotoLocation 项未登记）——_getGoToPreference
//      缺省回落基准默认值 'peek'（editorOptions.ts:2252），_getAlternativeCommand
//      返回空 → altAction 链（:124-140）不触发；语义登记为"未实现待补"。
//   5. MessageController（:144 无结果提示承载）不在仓（contrib/message 未落地）——
//      _getNoResultFoundMessage 文本面承载，呈现调用点未实现，差异登记。

#include <QList>
#include <QString>

#include "editor/browser/editorExtensions.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/common/core/position.h"
#include "editor/common/editorCommon.h"
#include "editor/common/languages/languageProviders.h"

namespace nextpilot::plotscope::editor {

class ITextModel;

// 对位 goToCommands.ts :57 SymbolNavigationAnchor：goToLocations 命令参数的
// 位置锚点形态（model + position）。C++ 以具名字段承载 readonly model/position，
// 静态 is() 对位基准类型守卫（QVariant 参数形态判定）。
class SymbolNavigationAnchor
{
public:
    SymbolNavigationAnchor(ITextModel *model, const core::Position &position) : model(model), position(position) {}

    // 对位 :58-71 static is(thing)：判定 QVariant 是否为合法锚点形态。
    static bool is(const QVariant &thing);

    ITextModel *model;       // 对位 readonly model
    core::Position position; // 对位 readonly position
};

// 对位 goToCommands.ts :64-73 SymbolNavigationActionConfig。
struct SymbolNavigationActionConfig
{
    bool openToSide = false;
    bool openInPeek = false;
    bool muteMessage = false;
};

class ReferencesModel;

// 对位 goToCommands.ts :75 abstract class SymbolNavigationAction extends
// EditorAction2：模板方法 run——采集（子类 _getLocationModel）→ 无结果消息面 →
// _onResult goto/peek 双分支（载体差异 3/4/5）。
class SymbolNavigationAction : public EditorAction
{
public:
    SymbolNavigationAction(const SymbolNavigationActionConfig &config, const IActionOptions &opts);

    // 对位 :106 runEditorCommand → run 主体（采集 + 分支）。
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;

    // 对位 configuration 只读面。
    const SymbolNavigationActionConfig &configuration() const { return m_configuration; }

protected:
    // 对位 :171-175 四个抽象面。
    virtual QList<LocationLink> _getLocationModel(scintillaeditor::ScintillaEditorWidget *editor, int line1,
                                                  int column1) = 0;
    virtual QString _getNoResultFoundMessage(const QString &word) const = 0;
    virtual QString _getAlternativeCommand(scintillaeditor::ScintillaEditorWidget *editor) const = 0;
    virtual QString _getGoToPreference(scintillaeditor::ScintillaEditorWidget *editor) const = 0;

private:
    // 对位 :174-201 _onResult：openInPeek 或（'peek' 且 >1）→ peek；否则首目标
    // 跳转（gotoAndPeek 且 >1 再 peek；'goto' → put）。
    void _onResult(scintillaeditor::ScintillaEditorWidget *editor, const QList<LocationLink> &links);
    // 对位 :230 _openInPeek → ReferencesController.toggleWidget。
    void _openInPeek(scintillaeditor::ScintillaEditorWidget *editor, const QList<LocationLink> &links) const;

    SymbolNavigationActionConfig m_configuration;
};

// 对位 goToCommands.ts :735 GenericGoToLocationAction extends SymbolNavigationAction：
// 显式 references 集 + 可选 multiple 偏好覆盖。
class GenericGoToLocationAction : public SymbolNavigationAction
{
public:
    GenericGoToLocationAction(const SymbolNavigationActionConfig &config, const QList<LocationLink> &references,
                              const QString &gotoMultipleBehaviour = QString());

protected:
    QList<LocationLink> _getLocationModel(scintillaeditor::ScintillaEditorWidget *, int, int) override;
    QString _getNoResultFoundMessage(const QString &word) const override;
    QString _getAlternativeCommand(scintillaeditor::ScintillaEditorWidget *) const override;
    QString _getGoToPreference(scintillaeditor::ScintillaEditorWidget *editor) const override;

private:
    QList<LocationLink> m_references;
    QString m_gotoMultipleBehaviour; // 对位 :737 _gotoMultipleBehaviour（空 = 回落默认）。
};

} // namespace nextpilot::plotscope::editor
