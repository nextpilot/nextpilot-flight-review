#pragma once

// tabFocus.h —— 对位 VSCode `editor/browser/config/tabFocus.ts`（1.148.0，36 行）。
//
// 基准出处：TabFocusImpl（:11-26）——tabFocus 全局状态（默认 false）+ onDidChangeTabFocus
// 事件；语义（:29-33）：false = Tab 由编辑器处理（插入缩进），true = Tab 移动焦点（tab trapping）。
//
// 载体差异（登记）：
//   1. 基准 Emitter 事件（onDidChangeTabFocus）→ 观察者回调表承载（addTabFocusListener）。
//   2. 基准消费点为编辑器 Tab 键浏览路径（Tab 在键位表里绑定 focus 侧行为）；本仓消费点
//      在 ScintillaEditorWidget::keyPressEvent：tabFocusMode 为真时对 Tab/Backtab 事件
//      ignore()，交还焦点导航链。

#include <QVector>
#include <functional>

namespace nextpilot::plotscope::editor {

// 对位 TabFocus 单例（tabFocus.ts:25）。
class TabFocus
{
public:
    static bool getTabFocusMode() { return s_tabFocus; }

    // 对位 setTabFocusMode（:21）：赋值后广播（:23）。
    static void setTabFocusMode(bool tabFocusMode)
    {
        s_tabFocus = tabFocusMode;
        for (const auto &listener : s_listeners)
            listener(s_tabFocus);
    }

    // 载体差异 1：onDidChangeTabFocus 事件 → 回调表。
    static void addTabFocusListener(std::function<void(bool)> listener) { s_listeners.append(std::move(listener)); }

private:
    inline static bool s_tabFocus = false;
    inline static QVector<std::function<void(bool)>> s_listeners;
};

} // namespace nextpilot::plotscope::editor
