#pragma once

// lightBulbWidget.h —— 对位 VSCode
// `editor/contrib/codeAction/browser/lightBulbWidget.ts`（1.148.0）。
//
// 基准出处：lightBulbWidget.ts LightBulbWidget（IContentWidget，'editor.contrib.lightBulbWidget'
// —— gutter 灯泡呈现：quickfixes 可用时在行槽显示 💡，点击 → 触发 quickFix）、
// :60 行更新面（lineChanged/onUpdate）、codeAction.ts :200 quickFix 命令联动。
//
// 载体差异（登记）：
//   1. IContentWidget gutter 灯泡 → editor 子 QLabel 覆层承载（💡 文字灯泡，SCI
//      POINTX/Y 定位到行首左侧；margin 图标面随编辑器 margin 布局拉起）。
//   2. 点击 → quickFix 命令的 quick pick 呈现面 → QMenu 弹出承载（动作 = CodeAction
//      标题，点击即 applyCodeAction；quick pick UI 面收敛为 QMenu，登记）。

#include <QObject>
#include <QPointer>
#include <QString>

#include "base/common/themables.h"
#include "editor/common/languages.h"
#include "editor/contrib/codeAction/browser/codeAction.h"

class QLabel;

namespace nextpilot::plotscope {
namespace scintillaeditor {
} // namespace scintillaeditor
} // namespace nextpilot::plotscope

namespace nextpilot::plotscope::editor {
class ICodeEditor; // 前置声明：本头仅以指针持有编辑器契约面

// 对位 lightBulbWidget.ts:33 LightBulbInfo（computeLightBulbInfo 的返回载荷）：灯泡呈现所需的
// action 集、触发类型、图标、autoRun、title 与 gutter 标志。基准 readonly 面以只读字段承载。
// trigger 以本仓 CodeActionTriggerType 归位（基准 CodeActionTrigger 的 type 语义）。
struct LightBulbInfo
{
    CodeActionSet actions;                                         // :34 actions
    CodeActionTriggerType trigger = CodeActionTriggerType::Invoke; // :35 trigger
    base::ThemeIcon icon;                                          // :36 icon
    bool autoRun = false;                                          // :37 autoRun
    QString title;                                                 // :38 title
    bool isGutter = false;                                         // :39 isGutter
};

// 对位 lightBulbWidget.ts LightBulbWidget。
class LightBulbWidget : public QObject
{
    Q_OBJECT
public:
    static constexpr const char *ID = "editor.contrib.lightBulbWidget"; // 对位基准 ID

    explicit LightBulbWidget(editor::ICodeEditor *editor, QObject *parent = nullptr);
    ~LightBulbWidget() override;

    // 对位 :60 行更新面：行有 quickfixes → 灯泡显示在行首；无 → 隐藏。
    void updateAtLine(int line1, bool hasQuickFixes);

Q_SIGNALS:
    // 对位基准 lightBulb 点击 → quickFix 触发面（载体差异 2：QMenu 呈现由装配方接线）。
    void clicked();

public:
    // 对位 :60 行更新面（无 quickfixes → 隐藏）。
    void hide();
    bool isVisible() const;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    editor::ICodeEditor *m_editor = nullptr;
    QPointer<QObject> m_editorGuard;
    QLabel *m_label = nullptr;
};

} // namespace nextpilot::plotscope::editor
