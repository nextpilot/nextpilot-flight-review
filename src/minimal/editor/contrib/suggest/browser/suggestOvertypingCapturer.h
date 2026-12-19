#pragma once

// suggestOvertypingCapturer.h —— 对位 VSCode
// `editor/contrib/suggest/browser/suggestOvertypingCapturer.ts`（1.148.0）。
//
// 基准出处：suggestOvertypingCapturer.ts :14 OvertypingCapturer（:20 _maxSelectionLength
// 51200、:23 _lastOvertyped {value, multiline}[]、:25 _locked、:28 onWillType 挂点——
// 非空选区全量捕获、超长即弃、trigger 锁定 / cancel 解锁、:78 getLastOvertypedInfo）。
//
// 载体差异（登记）：
//   1. editor.onWillType 挂点 → SuggestModel.trigger 前捕获承载（基准在打字前捕获，
//      本仓 accept 时若选区已存即回放——捕获点收敛为 trigger 时刻，语义同构：
//      accept 用捕获值覆写选区）。
//   2. suggestModel.onDidTrigger/onDidCancel 事件 → 显式 lock/unlock 调用承载
//      （同 linkedEditing 差异 2 触发面收敛口径）。

#include <QList>
#include <QString>

namespace nextpilot::plotscope::editor {

// 对位 :76 { value: string; multiline: boolean }。
// 语言差异可豁免：基准是内联对象字面量（无具名类型），C++ 以 struct 承载；
// value/multiline 两字段与基准逐一对位，只换实现形式，功能与结果一致。
struct OvertypedInfo
{
    QString value;
    bool multiline = false;
};

// 对位 :14 OvertypingCapturer。
class OvertypingCapturer
{
public:
    static constexpr int kMaxSelectionLength = 51200; // 对位 :20 逐字

    // 对位 :28 onWillType 挂点：捕获当前选区文本（非空选区才捕获；空选区清账）。
    // 选区文本/多行标志由调用方自编辑器解析传入（载体差异 1 纯逻辑化）。
    void capture(const QString &selectionValue, bool multiline, bool selectionEmpty);

    // 对位 :60-66 trigger 锁定 / :64-66 cancel 解锁。
    void lock() { m_locked = true; }
    void unlock() { m_locked = false; }

    // 对位 :78 getLastOvertypedInfo(idx)。
    OvertypedInfo lastOvertypedInfo(int idx) const;

    // accept 面（载体差异 1）：返回 idx 处捕获值（空串 = 无捕获，调用方走默认插入）。
    QString take(int idx);

    void reset() { m_lastOvertyped.clear(); } // 对位 :38 _lastOvertyped.length = 0

private:
    QList<OvertypedInfo> m_lastOvertyped;
    bool m_locked = false;
};

} // namespace nextpilot::plotscope::editor
