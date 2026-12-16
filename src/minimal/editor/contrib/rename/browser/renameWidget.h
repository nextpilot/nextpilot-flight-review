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
//   3. wantsPreview 面（:360-364 acceptInput(wantsPreview)）收敛为 accept 回调一元
//      （preview 记账面由控制器承载）。

#include <QObject>
#include <QPointer>

#include <functional>

class QLineEdit;
class QLabel;

namespace nextpilot::plotscope
{
namespace editor
{
struct Range;
} // namespace editor
} // namespace nextpilot::plotscope

namespace nextpilot::plotscope
{
namespace scintillaeditor
{
class ScintillaEditorWidget;
} // namespace scintillaeditor
} // namespace nextpilot::plotscope

namespace nextpilot::plotscope::editor {

// 对位 renameWidget.ts :109 RenameWidget。
class RenameWidget : public QObject
{
    Q_OBJECT
public:
    static constexpr const char *ID = "editor.widget.renameWidget"; // 对位 IRenameWidget _serviceBrand 面（ID 收敛登记）

    explicit RenameWidget(scintillaeditor::ScintillaEditorWidget *editor, QObject *parent = nullptr);
    ~RenameWidget() override;

    // 对位 :154 show(range, currentName,支持 preview)：
    // 覆层显示在 rename range 起点，预填 currentName（全选态）。
    void showAt(const Range &renameRange, const QString &currentName,
                const QString &label = QString());

    // 对位 :360 acceptInput(wantsPreview)：返回当前输入名；无输入态返回空串。
    QString acceptInput();

    // 对位 Esc/失焦取消路径：隐藏覆层。
    void cancel();

    // accept/cancel 回调（控制器接线面，载体差异 3：wantsPreview 由控制器记账）。
    void setCallbacks(std::function<void(const QString &newName)> accept,
                      std::function<void()> cancel);

    bool isVisible() const;

protected:
    // 对位 Esc 取消（renameWidget.ts :434 keydown 面）。
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void reposition();

    QPointer<scintillaeditor::ScintillaEditorWidget> m_editor;
    QLineEdit *m_input = nullptr;   // 对位 _input（rename-box 输入行）
    QLabel *m_label = nullptr;      // 对位 :232 _label
    std::function<void(const QString &)> m_accept;
    std::function<void()> m_cancel;
};

} // namespace nextpilot::plotscope::editor
