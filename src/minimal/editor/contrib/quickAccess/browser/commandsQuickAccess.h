#pragma once

// 对位 VSCode src/vs/editor/contrib/quickAccess/browser/commandsQuickAccess.ts（1.148.0）。
//   AbstractEditorCommandsQuickAccessProvider → :17（getEditorCommands :30、
//   provideWithoutTextEditor、provideWithTextEditor）

#include <QList>
#include <QString>

#include <memory>

#include "base/common/cancellation.h"
#include "editor/contrib/quickAccess/browser/editorNavigationQuickAccess.h"

namespace nextpilot::plotscope::editor {

// 对位 commandsQuickAccess.ts 的项承载（commandId + 命令描述）。
// 语言差异可豁免：基准是 IQuickPickItem 内联字面量面（无具名类型），C++ 以 struct 承载；
// 各字段语义逐一对位，只换实现形式，功能与结果一致。
struct CommandQuickPickItem
{
    QString commandId;
    QString label;
    QString commandDescription;
    int score = 0;
};

// 对位 :17 AbstractEditorCommandsQuickAccessProvider。
class AbstractEditorCommandsQuickAccessProvider : public AbstractEditorNavigationQuickAccessProvider
{
public:
    AbstractEditorCommandsQuickAccessProvider();

    // 对位 :30 getEditorCommands：EditorExtensionsRegistry::getEditorActions 全量 +
    // query fuzzyScorer 打分排序（基准 getEditorCommands 命中面）。
    QList<CommandQuickPickItem> getEditorCommands(const QString &query) const;

protected:
    std::unique_ptr<base::IDisposable> provideWithoutTextEditor(quickinput::IQuickPick *picker,
                                                                const foundation::CancellationToken &token) override;

    std::unique_ptr<base::IDisposable>
    provideWithTextEditor(const IQuickAccessTextEditorContext &context, quickinput::IQuickPick *picker,
                          const foundation::CancellationToken &token,
                          const quickinput::IQuickAccessProviderRunOptions &runOptions) override;
};

} // namespace nextpilot::plotscope::editor
