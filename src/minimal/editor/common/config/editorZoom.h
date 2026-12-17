#pragma once

// editorZoom.h —— 对位 VSCode `editor/common/config/editorZoom.ts`（1.148.0，40 行）。
//
// 基准出处：EditorZoom 单例（:14-40）——zoomLevel 全局状态（默认 0）+ onDidChangeZoomLevel
// 事件 + setZoomLevel 夹紧 [-5, 20]（:32）。
//
// 载体差异（登记）：
//   1. 基准 Emitter 事件（onDidChangeZoomLevel）→ 观察者回调表承载（addZoomListener，
//      Qt 信号不可用于非 QObject 纯 common 层）。
//   2. 基准 zoomLevel 作用于 fontInfo 缩放（1.1^level 倍率，重算全部字体度量）；
//      本仓 ScintillaEditBase 以 SCI_SETZOOM 承载（1 级 ≈ ±1pt 等差缩放，倍率语义差异由
//      Scintilla 内核字体度量承担，登记差异）。widget 侧在构造时注册回调并应用当前档位。

#include <QVector>
#include <functional>

namespace nextpilot::plotscope::editor::config {

// 对位 editorZoom.ts :8 IEditorZoom 接口（getZoomLevel/setZoomLevel + 变更事件）。
// 载体差异 1：onDidChangeZoomLevel Event → 回调表（addZoomListener）。
class IEditorZoom
{
public:
    virtual ~IEditorZoom() = default;
    virtual int getZoomLevel() const = 0;
    virtual void setZoomLevel(int zoomLevel) = 0;
};

// 对位 editorZoom.ts :14 `EditorZoom: IEditorZoom = new class implements IEditorZoom`。
// 基准实现类为匿名 class；C++ 需具名，直接用导出名 EditorZoom 承载实现类，
// 单例访问与实例语义合一（静态 get/set 委托给 instance()）。
class EditorZoom : public IEditorZoom
{
public:
    int getZoomLevel() const override { return m_zoomLevel; }

    // 对位 setZoomLevel（:31）：夹紧 [-5, 20]，同值早退（:33），变更后广播（:35）。
    void setZoomLevel(int zoomLevel) override
    {
        zoomLevel = qBound(-5, zoomLevel, 20);
        if (m_zoomLevel == zoomLevel)
            return;
        m_zoomLevel = zoomLevel;
        for (const auto &listener : m_listeners)
            listener(m_zoomLevel);
    }

    // 载体差异 1：onDidChangeZoomLevel 事件 → 回调表。
    void addZoomListener(std::function<void(int)> listener) { m_listeners.append(std::move(listener)); }

    // 对位 `export const EditorZoom` 单例访问点（基准用 const 导出实例）。
    static EditorZoom &instance()
    {
        static EditorZoom inst;
        return inst;
    }

private:
    int m_zoomLevel = 0;
    QVector<std::function<void(int)>> m_listeners;
};

} // namespace nextpilot::plotscope::editor::config
