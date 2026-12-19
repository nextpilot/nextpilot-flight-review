#include "editor/contrib/gotoSymbol/browser/link/clickLinkGesture.h"

#include "editor/browser/editorBrowser.h"

#include <QMouseEvent>
#include <QKeyEvent>

namespace nextpilot::plotscope::editor {

using editor::ICodeEditor;

namespace {

// 对位 :15 hasModifier。
bool hasModifier(int modifiers, int modifier) { return (modifiers & modifier) != 0; }

// 视口坐标 → 文档位置（对位 IMouseTarget.position；出界返回 -1）。
int positionFromPoint(editor::ICodeEditor *editor, const QPoint &pos)
{
    // 像素命中走载体助手（清零 SCI_POSITIONFROMPOINTCLOSE）。
    return editor->positionFromPointClose(pos.x(), pos.y());
}

} // namespace

ClickLinkGesture::ClickLinkGesture(editor::ICodeEditor *editor, QObject *parent) : QObject(parent), m_editor(editor)
{
    // 对位 :141-150 _register(editor.onMouseDown/onMouseMove/onKeyDown) → eventFilter 挂载。
    // 缓存 domNode 裸指针：编辑器析构期（~QWidget 的 hide/close 事件链）filter 仍挂载，
    // 此刻经 m_editor 契约虚调用 getDomNode() 会落到纯虚槽（__cxa_pure_virtual, asan 稳定复现）。
    // 缓存指针的指针比较与 removeEventFilter 都是安全的，不触碰半析构对象。
    if (m_editor)
        m_domNode = m_editor->getDomNode();
    if (m_domNode)
        m_domNode->installEventFilter(this);
}

ClickLinkGesture::~ClickLinkGesture()
{
    if (m_domNode)
        m_domNode->removeEventFilter(this);
}

bool ClickLinkGesture::eventFilter(QObject *watched, QEvent *event)
{
    if (watched != m_domNode)
        return QObject::eventFilter(watched, event);

    switch (event->type())
    {
        case QEvent::MouseMove: {
            // 对位 onMouseMove 订阅：触发修饰键按下 → onMouseMoveOrRelevantKeyDown；
            // 松开且展示过装饰 → onCancel（基准 :160-166 hover 态漂移）。
            auto *mouse = static_cast<QMouseEvent *>(event);
            const int modifiers = mouse->modifiers();
            const bool trigger =
                hasModifier(modifiers, m_opts.triggerModifier) || hasModifier(Qt::MetaModifier, m_opts.triggerModifier);
            if (trigger)
            {
                ClickLinkMouseEvent e;
                e.pos = mouse->pos();
                e.position = positionFromPoint(m_editor, mouse->pos());
                e.hasTriggerModifier = true;
                e.hasSideBySideModifier = hasModifier(modifiers, m_opts.sideBySideModifier);
                e.leftClickWithTriggerModifier = true;
                m_lastMouseMoveHadTrigger = true;
                Q_EMIT onMouseMoveOrRelevantKeyDown(e);
            }
            else if (m_lastMouseMoveHadTrigger)
            {
                m_lastMouseMoveHadTrigger = false;
                Q_EMIT onCancel();
            }
            return false;
        }
        case QEvent::MouseButtonRelease: {
            // 对位 onMouseDown（左键 + 触发修饰键）→ onExecute（基准 :182-190 execute 面）。
            auto *mouse = static_cast<QMouseEvent *>(event);
            if (mouse->button() != Qt::LeftButton)
                return false;
            const int modifiers = mouse->modifiers();
            const bool trigger =
                hasModifier(modifiers, m_opts.triggerModifier) || hasModifier(Qt::MetaModifier, m_opts.triggerModifier);
            if (!trigger)
                return false;
            ClickLinkMouseEvent e;
            e.pos = mouse->pos();
            e.position = positionFromPoint(m_editor, mouse->pos());
            e.hasTriggerModifier = true;
            e.hasSideBySideModifier = hasModifier(modifiers, m_opts.sideBySideModifier);
            e.leftClickWithTriggerModifier = true;
            Q_EMIT onExecute(e);
            return false;
        }
        case QEvent::KeyPress:
        case QEvent::KeyRelease: {
            // 对位 onKeyDown 订阅（:193-200）：触发修饰键单独按下/松开 → 相关键事件面
            // （ClickLinkKeyboardEvent.hasTriggerModifier），驱动装饰刷新/清理。
            auto *key = static_cast<QKeyEvent *>(event);
            if (key->key() != Qt::Key_Control && key->key() != Qt::Key_Meta)
                return false;
            if (event->type() == QEvent::KeyRelease)
                Q_EMIT onCancel();
            return false;
        }
        default: return QObject::eventFilter(watched, event);
    }
}

} // namespace nextpilot::plotscope::editor
