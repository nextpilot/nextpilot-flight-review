#pragma once

// commandsQuickAccess.h —— 对位 VSCode
// `editor/contrib/quickAccess/browser/commandsQuickAccess.ts`（1.148.0）。
//
// 基准出处：AbstractEditorCommandsQuickAccessProvider（:17 继承 workbench
// AbstractCommandsQuickAccessProvider；:30 getEditorCommands —— EditorActionsRegistry
// 全量 + metadata.description 面板说明 :44-52）。
//
// 载体差异（登记）：
//   1. workbench 基类（quickinput CommandsQuickAccessProvider，ps_workbench_browser）
//      不可反向依赖——纯逻辑承载：编辑器动作候选产出（打分排序）+ accept 经
//      CommandsRegistry 执行（基准 runEditorCommand 路径同构）。
//   2. metadata.description（ILocalizedString 面板说明）→ QVariantMap['description']
//      字符串承载（基准 :44-52 类型判定语义同构）。
//   3. 与 platform/quickinput/browser/commandsQuickAccess（workbench 侧命令面板）分层：
//      本文件只产"编辑器动作"候选（基准 editor/contrib 侧 provider 同构）。

#include <QString>

#include "editor/contrib/quickAccess/browser/editorNavigationQuickAccess.h"

namespace nextpilot::plotscope::editor {

// 对位 platform/quickinput/commandsQuickAccess.ts ICommandQuickPick（候选承载）。
struct CommandQuickPickItem
{
    QString commandId;
    QString label;
    QString commandDescription; // 载体差异 2：metadata.description 字符串承载
    int score = 0;
};

// 对位 :17 AbstractEditorCommandsQuickAccessProvider。
class AbstractEditorCommandsQuickAccessProvider : public AbstractEditorNavigationQuickAccessProvider
{
public:
    AbstractEditorCommandsQuickAccessProvider()
        : AbstractEditorNavigationQuickAccessProvider(EditorNavigationQuickAccessOptions{true})
    {
    }

    // 对位 :30 getEditorCommands：EditorExtensionsRegistry::getEditorActions 全量 +
    // query fuzzyScorer 打分排序（基准 getEditorCommands 命中面）。
    QList<CommandQuickPickItem> getEditorCommands(const QString &query) const;

    bool provideWithTextEditor(const QuickAccessTextEditorContext &context, const QString &query,
                               QString &error) override;
};

} // namespace nextpilot::plotscope::editor
