#pragma once

// renameWidget.h —— 对位 VSCode `editor/contrib/rename/browser/renameWidget.ts`
// （1.148.0）。
//
// 基准出处：renameWidget.ts :109 RenameWidget（IContentWidget，:200 domNode
// 'monaco-editor rename-box'、:232 _label、:213 mouse click acceptInput(false)、
// :360 acceptInput(wantsPreview)、Esc → cancelRenameInput、:666
// RenameCandidateListView 联想候选面）、IRenameWidget :102 acceptInput 面。
//
// 载体差异（登记）：
//   1. IContentWidget 浮动布局 → editor 子 QWidget 覆层承载（SCI_POINTX/YFROMPOSITION
//      定位，同 peekView/zoneWidget 先例）；rename-box 样式收敛为 palette 承载。
//   2. RenameCandidateListView 候选联想列表（:666-840）不承载——单输入框承载
//      （候选面基准默认仅一个输入候选，登记）。
//   3. wantsPreview 经 IRenameWidget::acceptInput(bool) 传入（:360-364）；preview
//      记账面由控制器承载。

#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QWidget>

#include <functional>
#include <optional>

class QLineEdit;
class QLabel;

namespace nextpilot::plotscope {
namespace editor {
struct Range;
} // namespace editor
} // namespace nextpilot::plotscope

namespace nextpilot::plotscope {
namespace scintillaeditor {
class ScintillaEditorWidget;
} // namespace scintillaeditor
} // namespace nextpilot::plotscope

namespace nextpilot::plotscope::editor {

// 对位 renameWidget.ts:65 NewNameSource（union of tagged variants）：新名字来源。
enum class NewNameSource
{
    InputField,
    RenameSuggestion,
    UserEditedRenameSuggestion,
};

// 对位 renameWidget.ts:73 RenameWidgetStats：rename 输入框统计面。
struct RenameWidgetStats
{
    int nRenameSuggestions = 0;
    NewNameSource source = NewNameSource::InputField;
    std::optional<int> timeBeforeFirstInputFieldEdit;
    int nRenameSuggestionsInvocations = 0;
    bool hadAutomaticRenameSuggestionsInvocation = false;
};

// 对位 renameWidget.ts:81 RenameWidgetResult：rename 提交结果（新名 + 统计）。
struct RenameWidgetResult
{
    QString newName;
    bool wantsPreview = false;
    RenameWidgetStats stats;
};

// 对位 renameWidget.ts:90 IRenameWidget：rename 部件对控制器的接口面（acceptInput/cancelInput/
// focus 候选）。Promise 面以同步返回承载（载体差异同文件头注）。
class IRenameWidget
{
public:
    virtual ~IRenameWidget() = default;
    virtual QString acceptInput(bool wantsPreview) = 0;
    virtual void cancelInput(bool focusEditor, const QString &caller) = 0;
    virtual void focusNextRenameSuggestion() = 0;
    virtual void focusPreviousRenameSuggestion() = 0;
};

// 对位 renameWidget.ts:666 RenameCandidateListView：候选联想列表视图（DOM List → QWidget 承载）。
class RenameCandidateListView : public QWidget
{
public:
    explicit RenameCandidateListView(QWidget *parent = nullptr);
    void setCandidates(const QStringList &candidates);
    QString selected() const;

private:
    QStringList m_candidates;
    int m_selected = -1;
};

// 对位 renameWidget.ts:895 InputWithButton implements IDisposable：带 AI 按钮的输入行。
class InputWithButton : public QWidget
{
    Q_OBJECT
public:
    explicit InputWithButton(QWidget *parent = nullptr);
    QString text() const;

Q_SIGNALS:
    void inputChanged(const QString &text);

private:
    QLineEdit *m_input = nullptr;
};

// 对位 renameWidget.ts:1009 RenameCandidateView：单个候选行视图（图标 + 标签）。
class RenameCandidateView : public QWidget
{
public:
    explicit RenameCandidateView(const QString &label, QWidget *parent = nullptr);
    QString label() const { return m_labelText; }

private:
    QString m_labelText;
    QLabel *m_labelWidget = nullptr;
};

// 对位 renameWidget.ts :109 RenameWidget（IContentWidget；真实实现 IRenameWidget 契约面，
// 呈现层以 QWidget 覆层实现，见文件头注 1/2）。
class RenameWidget : public QObject, public IRenameWidget
{
    Q_OBJECT
public:
    static constexpr const char *ID =
        "editor.widget.renameWidget"; // 对位 IRenameWidget _serviceBrand 面（ID 收敛登记）

    explicit RenameWidget(scintillaeditor::ScintillaEditorWidget *editor, QObject *parent = nullptr);
    ~RenameWidget() override;

    // 对位 :154 show(range, currentName,支持 preview)：
    // 覆层显示在 rename range 起点，预填 currentName（全选态）。
    void showAt(const Range &renameRange, const QString &currentName, const QString &label = QString());

    // 对位 :360 acceptInput(wantsPreview)：返回当前输入名（Promise<string> 同步承载）；
    // 无输入态返回空串。wantsPreview 记账由控制器承载（文件头注 3）。
    QString acceptInput(bool wantsPreview) override;

    // 对位 IRenameWidget.cancelInput(focusEditor, caller)：隐藏覆层（Esc/失焦取消路径）。
    void cancelInput(bool focusEditor, const QString &caller) override;

    // 对位 IRenameWidget 候选联想聚焦面：单输入承载下为空实现（文件头注 2）。
    void focusNextRenameSuggestion() override;
    void focusPreviousRenameSuggestion() override;

    // 内部便利取消路径；controller 回调经 setCallbacks 接线。
    void cancel();

    // accept/cancel 回调（控制器接线面，载体差异 3：wantsPreview 由控制器记账）。
    void setCallbacks(std::function<void(const QString &newName)> accept, std::function<void()> cancel);

    bool isVisible() const;

protected:
    // 对位 Esc 取消（renameWidget.ts :434 keydown 面）。
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void reposition();

    QPointer<scintillaeditor::ScintillaEditorWidget> m_editor;
    QLineEdit *m_input = nullptr; // 对位 _input（rename-box 输入行）
    QLabel *m_label = nullptr;    // 对位 :232 _label
    std::function<void(const QString &)> m_accept;
    std::function<void()> m_cancel;
};

} // namespace nextpilot::plotscope::editor
