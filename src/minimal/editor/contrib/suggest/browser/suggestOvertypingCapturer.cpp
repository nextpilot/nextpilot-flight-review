#include "editor/contrib/suggest/browser/suggestOvertypingCapturer.h"

namespace nextpilot::plotscope::editor {

void OvertypingCapturer::capture(const QString &selectionValue, bool multiline, bool selectionEmpty)
{
    // 对位 :29-31：锁定中不捕获。
    if (m_locked)
        return;
    // 对位 :33-47：无将覆写选区（空选区）→ 清账返回。
    if (selectionEmpty)
    {
        if (!m_lastOvertyped.isEmpty())
            m_lastOvertyped.clear(); // 对位 :38
        return;
    }
    // 对位 :51-58：超长即弃（不记账，保持旧账——基准 return 语义）。
    if (selectionValue.size() > kMaxSelectionLength)
        return;
    // 对位 :55-58：捕获 { value, multiline }。
    m_lastOvertyped = QList<OvertypedInfo>{OvertypedInfo{selectionValue, multiline}};
}

OvertypedInfo OvertypingCapturer::lastOvertypedInfo(int idx) const
{
    // 对位 :78-84：越界返回 undefined → 默认构造承载。
    if (idx >= 0 && idx < m_lastOvertyped.size())
        return m_lastOvertyped[idx];
    return OvertypedInfo{};
}

QString OvertypingCapturer::take(int idx)
{
    const OvertypedInfo info = lastOvertypedInfo(idx);
    return info.value;
}

} // namespace nextpilot::plotscope::editor
