#include "workbench/contrib/files/browser/autoSaveController.h"

#include <QDateTime>
#include <QTimer>

namespace nextpilot::plotscope::workbench {

AutoSaveController::AutoSaveController(ModeProvider mode, DelayProvider delay, StateProvider state, Saver saver,
                                       FocusInEditor focusInEditor, QObject *parent)
    : QObject(parent), m_mode(std::move(mode)), m_delay(std::move(delay)), m_state(std::move(state)),
      m_saver(std::move(saver)), m_focusInEditor(std::move(focusInEditor))
{
    // 轮询间隔取 100ms（基准 afterDelay 用 setTimeout；本仓以细粒度 tick 逼近 debounce，
    // 不引入 QML/EventLoop 异步抽象）。仅 afterDelay 模式下驱动，其它模式定时器停走。
    m_timer = new QTimer(this);
    m_timer->setInterval(100);
    QObject::connect(m_timer, &QTimer::timeout, this, &AutoSaveController::onTick);
    // 定时器常驻，onTick 按当前 mode 决定是否动作——这样运行时改 files.autoSave 也天然生效，
    // 无需额外订阅配置变更（对位基准 onDidChangeConfiguration 重算，本仓以实时读配置承载）。
    m_timer->start();
    reevaluate();
}

AutoSaveController::~AutoSaveController() = default;

QString AutoSaveController::mode() const { return m_mode ? m_mode() : QString::fromLatin1(kOff); }

int AutoSaveController::delayMs() const
{
    const int d = m_delay ? m_delay() : kDefaultDelayMs;
    return d > 0 ? d : kDefaultDelayMs;
}

void AutoSaveController::reevaluate()
{
    // 重置 debounce 基线（配置变更/显式重算时调用）；定时器常驻，不在此启停。
    const State s = m_state ? m_state() : State{};
    m_lastContent = s.content;
    m_dirtySinceMs = s.dirty ? QDateTime::currentMSecsSinceEpoch() : 0;
}

void AutoSaveController::onTick()
{
    if (mode() != QLatin1String(kAfterDelay))
        return;
    const State s = m_state ? m_state() : State{};
    if (!s.hasEditor || !s.dirty)
    {
        // 无活动编辑器或已保存：重置 debounce 基线。
        m_lastContent = s.content;
        m_dirtySinceMs = 0;
        return;
    }
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (s.content != m_lastContent)
    {
        // 内容变化即重置起算点（对位基准每次 content change 重新 setTimeout）。
        m_lastContent = s.content;
        m_dirtySinceMs = now;
        return;
    }
    if (m_dirtySinceMs == 0)
    {
        // 首次观察到 dirty（内容未变，可能是进入模式前已改）：此刻起算。
        m_dirtySinceMs = now;
        return;
    }
    if (now - m_dirtySinceMs >= delayMs())
    {
        if (m_saver)
            (void)m_saver();
        // 保存后重置基线：下一轮以保存后的内容为准，避免 dirty 未即时翻转时重复保存。
        const State after = m_state ? m_state() : State{};
        m_lastContent = after.content;
        m_dirtySinceMs = after.dirty ? now : 0;
    }
}

void AutoSaveController::onFocusChanged(QObject *from, QObject *to)
{
    if (mode() != QLatin1String(kOnFocusChange))
        return;
    // 焦点"离开编辑器"时保存：from 在编辑器内、to 不在（对位基准 onDidChangeFocus → save）。
    const bool fromEditor = from && m_focusInEditor && m_focusInEditor(from);
    const bool toEditor = to && m_focusInEditor && m_focusInEditor(to);
    if (fromEditor && !toEditor)
    {
        const State s = m_state ? m_state() : State{};
        if (s.hasEditor && s.dirty && m_saver)
            (void)m_saver();
    }
}

void AutoSaveController::onWindowDeactivated()
{
    if (mode() != QLatin1String(kOnWindowChange))
        return;
    const State s = m_state ? m_state() : State{};
    if (s.hasEditor && s.dirty && m_saver)
        (void)m_saver();
}

} // namespace nextpilot::plotscope::workbench
