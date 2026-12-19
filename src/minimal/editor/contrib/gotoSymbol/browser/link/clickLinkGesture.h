#pragma once

// clickLinkGesture.h —— 对位 VSCode
// `editor/contrib/gotoSymbol/browser/link/clickLinkGesture.ts`（1.148.0）。
//
// 基准出处：clickLinkGesture.ts :15 hasModifier、:22 ClickLinkMouseEvent（hasTriggerModifier
// / hasSideBySideModifier / target.position / leftClickWithTriggerModifier 面）、:56
// ClickLinkKeyboardEvent、:68 TriggerModifier、:70 ClickLinkOptions（triggerKey /
// triggerModifier / triggerSideBySideKey / triggerSideBySideModifier / equals）、:101
// createOptions（multiCursorModifier 默认 'ctrlCmd'：非 mac → Ctrl 触发 / Alt 并列）、
// :122 ClickLinkGesture（onMouseMoveOrRelevantKeyDown / onExecute / onCancel 三事件面，
// editor.onMouseDown/onMouseMove/onKeyDown 订阅）。
//
// 载体差异（登记）：
//   1. Emitter 事件 → Qt signal 承载（QObject + eventFilter 挂编辑器，同 ZoneWidget
//      eventFilter 先例）；鼠标位置经 SCI_POSITIONFROMPOINT 换算（基准 IMouseTarget.position
//      面）。
//   2. ClickLinkOptions 多光标修饰键配置面 → Linux/Windows 默认（Ctrl 触发 / Alt 并列）
//      固定承载；'altKey' 配置面未实现。
//   3. MouseMiddleClickAction 中键重定向面 → 中键即执行（无配置面）。

#include <QObject>
#include <QPoint>
#include <QString>

#include <functional>


namespace nextpilot::plotscope::editor {
class ICodeEditor; // 前置声明：本头仅以指针持有编辑器契约面

// 对位 :70 ClickLinkOptions。
struct ClickLinkOptions
{
    // 对位 createOptions('ctrlCmd', ...): 非 mac 默认——Ctrl 触发 / Alt 并列。
    int triggerModifier = (1 << 1);    // KeyMod::SCMOD_CTRL
    int sideBySideModifier = (1 << 2); // KeyMod::SCMOD_ALT

    // 对位 :90 equals。
    bool equals(const ClickLinkOptions &other) const
    {
        return triggerModifier == other.triggerModifier && sideBySideModifier == other.sideBySideModifier;
    }
};

// 对位 :22 ClickLinkMouseEvent（位置 + 修饰键判定面）。
struct ClickLinkMouseEvent
{
    int position = 0;                          // 对位 target.position（Scintilla 字节偏移承载）
    bool hasTriggerModifier = false;           // 对位 hasTriggerModifier
    bool hasSideBySideModifier = false;        // 对位 hasSideBySideModifier
    bool leftClickWithTriggerModifier = false; // 对位 leftClickWithTriggerModifier
    QPoint pos;                                // 视口坐标（SCI_POSITIONFROMPOINT 输入，载体差异 1）
};

// 对位 TriggerModifier（clickLinkGesture.ts:68）：'ctrlKey' | 'shiftKey' | 'altKey' | 'metaKey'。
// 本仓以 QString 承载修饰键名。
using TriggerModifier = QString;

// 对位 ClickLinkKeyboardEvent（clickLinkGesture.ts:56）：键盘触发判定面。
struct ClickLinkKeyboardEvent
{
    // 对位构造（:62-66）：按 opts 的 triggerKey/triggerModifier 判定。
    ClickLinkKeyboardEvent(int keyCode, int triggerKey, int triggerSideBySideKey, int triggerModifier)
        : keyCodeIsTriggerKey(keyCode == triggerKey), keyCodeIsSideBySideKey(keyCode == triggerSideBySideKey),
          hasTriggerModifier((triggerModifier & keyCode) != 0 || triggerModifier == keyCode)
    {
    }
    bool keyCodeIsTriggerKey = false;    // :57
    bool keyCodeIsSideBySideKey = false; // :58
    bool hasTriggerModifier = false;     // :60
};

// 对位 IClickLinkGestureOptions（clickLinkGesture.ts:115）：gesture 行为配置。
struct IClickLinkGestureOptions
{
    // 对位 extractLineNumberFromMouseEvent（:118）：返回 0 表示该鼠标事件不计入。
    std::function<int(const ClickLinkMouseEvent &)> extractLineNumberFromMouseEvent;
};

// 对位 :122 ClickLinkGesture。
class ClickLinkGesture : public QObject
{
    Q_OBJECT
public:
    explicit ClickLinkGesture(editor::ICodeEditor *editor, QObject *parent = nullptr);
    ~ClickLinkGesture() override;

    // 对位 :135 _opts（配置面，载体差异 2：默认固定）。
    ClickLinkOptions options() const { return m_opts; }

Q_SIGNALS:
    // 对位 :125 onMouseMoveOrRelevantKeyDown（[mouse, keyboard] 二元收敛为 mouse 一元，
    // 键盘事件面并入修饰键记账——载体差异 1）。
    void onMouseMoveOrRelevantKeyDown(const nextpilot::plotscope::editor::ClickLinkMouseEvent &mouseEvent);
    // 对位 :128 onExecute。
    void onExecute(const nextpilot::plotscope::editor::ClickLinkMouseEvent &mouseEvent);
    // 对位 :131 onCancel。
    void onCancel();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    editor::ICodeEditor *m_editor = nullptr;
    // 构造时缓存的 domNode（QWidget）：eventFilter 在编辑器析构期仍可能被投递事件，
    // 此时经 m_editor 虚调用 getDomNode() 会落到纯虚槽；缓存裸指针仅用于指针比较与
    // install/removeEventFilter，不触碰半析构对象。
    QObject *m_domNode = nullptr;
    ClickLinkOptions m_opts;
    bool m_lastMouseMoveHadTrigger = false; // 对位 _lastMouseMoveEvent 记账（触发态漂移检测）
};

} // namespace nextpilot::plotscope::editor
