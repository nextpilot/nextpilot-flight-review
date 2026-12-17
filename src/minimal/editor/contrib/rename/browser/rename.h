#pragma once

// rename.h —— 对位 VSCode `editor/contrib/rename/browser/rename.ts`（1.148.0）。
//
// 基准出处：RenameController（:150 ID 'editor.contrib.renameController'，:170 run →
// prepareRename 链路、:280 acceptByName/_applyRenameEdits、:360 beginRename）、
// RenameAction（:361 'editor.action.rename'，"Rename Symbol"）、RenameCommand 三命令
// acceptRenameInput（:420）/ acceptRenameInputWithPreview（:431）/ cancelRenameInput
// （:442）、focusNext/PreviousRenameSuggestion（:454/:482）、_executeDocumentRenameProvider
// （:512）与 _executePrepareRename（:519），注册 :415-416。
//
// 载体差异（登记）：
//   1. RenameWidget（renameWidget.ts 悬浮输入框 + CONTEXT_RENAME_INPUT_VISIBLE）不承载
//      ——renameWidget.{h,cpp} 覆层承载（载体差异见 renameWidget.h）；
//      控制器暴露 trigger/accept(newName)/
//      cancel 编程面，accept 直接以给定名执行（对位 :380 accept(newName) 路径）。
//   2. RenameCommand 三命令的 precondition CONTEXT_RENAME_INPUT_VISIBLE → 控制器
//      isRenaming() 记账（载体差异：context key → bool）。
//   3. focusNext/PreviousRenameSuggestion 随 widget 不承载（差异 1，输入框联想列表）。
//   4. _executeDocumentRenameProvider/_executePrepareRename 的 (uri, position) 参数经
//      QVariantMap {uri, lineNumber, column} 承载；跨文档解析面属 workbench（语义登记），
//      uri 不匹配当前编辑器时返回空。

#include <QList>
#include <QString>

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/common/editorCommon.h"
#include "editor/contrib/rename/browser/renameWidget.h"
#include "editor/common/languages/languageProviders.h"

namespace nextpilot::plotscope::editor {

// 对位 rename.ts :43 RenameSkeleton：按 model ordered 的 rename provider 集 + 当前 position。
// 载体差异：基准 ctor 吃 LanguageFeatureRegistry，本仓直接持有 registry.ordered 结果快照
// （ITextModel 以 OutlineTarget 承载）。resolveRenameLocation 同步返回首个非空（Promise → 值）。
class RenameSkeleton
{
public:
    RenameSkeleton(const OutlineTarget &model, const core::Position &position,
                   const QList<RenameProvider *> &providers);

    bool hasProvider() const { return !m_providers.isEmpty(); } // 对位 hasProvider()
    // 对位 resolveRenameLocation(token)：逐 provider 试 resolveRenameLocation，命中即返回。
    bool resolveRenameLocation(RenameLocation &out);

private:
    QList<RenameProvider *> m_providers;
    core::Position m_position;
    OutlineTarget m_model;
    int m_providerRenameIdx = 0; // 对位 _providerRenameIdx
};

// 对位 rename.ts :150 RenameController。
class RenameController final : public QObject, public IEditorContribution
{
    Q_OBJECT
public:
    static constexpr const char *ID = "editor.contrib.renameController"; // 对位 :150

    explicit RenameController(scintillaeditor::ScintillaEditorWidget *editor);

    void dispose() override;
    static RenameController *get(scintillaeditor::ScintillaEditorWidget *editor);

    // 对位 :170 run：prepareRename 校验 → 进入改名态（renameWidget 呈现，差异 1 清理）。
    bool run();
    // 对位 :280 accept(newName)：provider edits 应用（多位置，含 undo 单组）；返回是否成功。
    bool accept(const QString &newName);
    // 对位 :300 cancel。
    void cancel();
    // 对位 :360 beginRename（run + 输入框打开语义；无 widget 则与 run 等价）。
    bool beginRename() { return run(); }

    // 载体差异 2：CONTEXT_RENAME_INPUT_VISIBLE 记账读取面。
    bool isRenaming() const { return m_renaming; }
    // prepareRename 命中的范围（对位 :200 _prepareRenameHooks 返回的 range）。
    const core::IRange &prepareRange() const { return m_prepareRange; }

private:
    scintillaeditor::ScintillaEditorWidget *m_editor = nullptr;
    bool m_renaming = false;
    core::IRange m_prepareRange;
    int m_positionLine1 = 0;
    int m_positionColumn1 = 0;
    RenameWidget *m_widget = nullptr; // 输入框呈现面
};

} // namespace nextpilot::plotscope::editor
