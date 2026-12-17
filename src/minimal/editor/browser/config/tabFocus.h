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

// 对位 tabFocus.ts :11 TabFocusImpl（extends Disposable）：tab 焦点全局状态宿主。
// 载体差异 1：onDidChangeTabFocus Emitter → 观察者回调表。
class TabFocusImpl
{
public:
    bool getTabFocusMode() const { return m_tabFocus; }

    // 对位 setTabFocusMode（:21）：赋值后广播（:23）。
    void setTabFocusMode(bool tabFocusMode)
    {
        m_tabFocus = tabFocusMode;
        for (const auto &listener : m_listeners)
            listener(m_tabFocus);
    }

    // 对位 onDidChangeTabFocus 事件 → 回调表（载体差异 1）。
    void addTabFocusListener(std::function<void(bool)> listener) { m_listeners.append(std::move(listener)); }

private:
    bool m_tabFocus = false;
    QVector<std::function<void(bool)>> m_listeners;
};

// 对位 tabFocus.ts :25 `export const TabFocus = new TabFocusImpl()`：单例实例。
// 保留静态访问面（消费端不变），委托给唯一 TabFocusImpl 实例。
class TabFocus
{
public:
    static bool getTabFocusMode() { return instance().getTabFocusMode(); }
    static void setTabFocusMode(bool v) { instance().setTabFocusMode(v); }
    static void addTabFocusListener(std::function<void(bool)> l) { instance().addTabFocusListener(std::move(l)); }

private:
    static TabFocusImpl &instance()
    {
        static TabFocusImpl inst;
        return inst;
    }
};

} // namespace nextpilot::plotscope::editor
