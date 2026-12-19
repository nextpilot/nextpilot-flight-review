#pragma once

// quickInputController.h —— 对位 VSCode src/vs/platform/quickinput/browser/quickInputController.ts。
// 只做 QuickPick 的 overlay 宿主：一个置顶 QWidget（搜索框 + 列表），键盘导航，
// 项内按钮点击转发。不做业务裁决——候选由 QuickPick 提供，accept/hide 回调 QuickPick。

#include "platform/quickinput/common/quickInput.h"

#include <QObject>
#include <QPointer>
#include <QVariant>
#include <optional>
#include <QString>
#include <memory>
#include <vector>

class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QLabel;
class QToolButton;
class QWidget;
class QVBoxLayout;

namespace nextpilot::plotscope::quickinput {

class QuickPick;

// 对位基准 QuickInputController：管理当前显示的 QuickPick、overlay 定位、键盘路由。
class QuickInputController : public QObject
{
    Q_OBJECT

public:
    explicit QuickInputController(QWidget *parent = nullptr);
    ~QuickInputController() override;

    // 对位基准 QuickInputController.createQuickPick(options)（quickInputController.ts:700）：
    // controller 负责造 QuickPick（getUI + new QuickPick），service 只委托。
    std::unique_ptr<IQuickPick> createQuickPick(bool useSeparators = false);

    // 对位基准 QuickInputController.pick(...)（quickInputController.ts:504）：
    // 内部 createQuickPick({useSeparators:true}) + 事件回路同步得到结果。
    std::vector<IQuickPickItem> pick(const std::vector<QuickPickInput> &picks,
                                     const IQuickInputService::PickOptions &options);

    // 显示/隐藏（由 QuickPick::show/hide 调用）。
    void showQuickPick(QuickPick *pick);
    void hideQuickPick(QuickPick *pick);
    bool isShowing(const QuickPick *pick) const;

    // QuickPick 属性变化后重绘（由 QuickPick::setXxx 调用）。
    void onQuickPickChanged(QuickPick *pick);

    // 键盘路由：Up/Down 移动、Enter 接受、Esc 关闭（对位基准 controller.onKeyDown）。
    bool eventFilter(QObject *watched, QEvent *event) override;

    // 项内按钮点击转发（供 delegate/测试触发，非 GUI 布局依赖）。buttonIdx 对应该项
    // buttons 序列下标（对位基准 IQuickPickItemButtonEvent 携带具体按钮）。
    void onItemButtonClicked(int row, int buttonIdx);

    // 对位基准 config.quickInput.alignment（Top 默认 / Center）：overlay 纵向落点。
    void setCentered(bool on)
    {
        m_centered = on;
        if (m_current)
            positionOverlay();
    }
    bool isCentered() const { return m_centered; }

private slots:
    void onTextChanged(const QString &text);
    void onCurrentRowChanged(int row);
    void onItemActivated(QListWidgetItem *item);

private:
    void rebuildList(QuickPick *pick);
    void rebuildChrome(QuickPick *pick); // 标题 / 输入框显隐 / 窗口级按钮行（对位基准 renderInputBox + buttons）
    void positionOverlay();
    // 对位基准 quickInputList 渲染语义：行内按钮 alwaysVisible=false 时仅悬停/当前行显示
    // （quickInputUtils.quickInputButtonToAction 的 'always-visible' class 分支）。
    void updateRowButtons();

    QPointer<QWidget> m_overlay;
    // 构造时缓存 viewport：QPointer 在销毁链上自动置空，eventFilter 析构期不再悬空调 viewport()
    QPointer<QWidget> m_listViewport;
    QLabel *m_title = nullptr; // 对位基准 ui.title（quickInputController.ts:200）
    QLineEdit *m_input = nullptr;
    QListWidget *m_list = nullptr;
    QWidget *m_buttonRow = nullptr; // 窗口级按钮行（对位基准 ui.buttonRow）
    QuickPick *m_current = nullptr; // 当前显示的 pick（QuickPick 非 QObject，裸指针；hide 时置空）
    bool m_centered = false;
    int m_hoverRow = -1; // 列表悬停行号（对位基准 row:hover 显示行内按钮）
};

// === 以下逐项对位 quickinput/browser/quickInputController.ts 具名契约 ===

// 对位基准 quickInputController.ts:54 QuickInputViewState。
struct QuickInputViewState
{
    std::optional<int> top;
    std::optional<int> left;
};

// 对位基准 quickInputController.ts:59 QuickInputOverlayLayoutCorrection（IRect 用 QVariant 承载）。
struct QuickInputOverlayLayoutCorrection
{
    QVariant anchor; // IRect
    int left = 0;
    int right = 0;
    int top = 0;
    int bottom = 0;
    int width = 0;
};

// 对位基准 quickInputController.ts:1270 IQuickInputControllerHost extends ILayoutService。
// 本仓无 ILayoutService 具名类型，以布局/焦点服务的轻量方法面承载。
class IQuickInputControllerHost
{
public:
    virtual ~IQuickInputControllerHost() = default;
    virtual void layout() = 0;
    virtual void focus() = 0;
};

// 对位基准 quickInputController.ts:1272 QuickInputDragAndDropController extends Disposable。
// dndViewState/snapThreshold 等状态字段与 alignment 对位基准成员。
class QuickInputDragAndDropController
{
public:
    struct DndViewState
    {
        std::optional<int> top;
        std::optional<int> left;
        bool done = false;
    };
    std::optional<DndViewState> dndViewState;
    bool enabled = true;
    int snapThreshold = 20;
    double snapLineHorizontalRatio = 0.25;
    QuickInputAlignment alignment = QuickInputAlignment::Top;

    void enable(bool value) { enabled = value; }
};

} // namespace nextpilot::plotscope::quickinput
