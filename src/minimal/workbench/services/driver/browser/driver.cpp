#include "workbench/services/driver/browser/driver.h"

#include "platform/commands/common/commands.h"

#include <QApplication>
#include <QDir>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QScreen>
#include <QTimer>
#include <QTextEdit>
#include <cstdio>

namespace nextpilot::plotscope::workbench {

namespace {
void reportFailure(int *failed, const char *op, const QString &detail)
{
    ++*failed;
    std::fprintf(stderr, "[driver] %s: %s\n", op, detail.toUtf8().constData());
}
} // namespace

BrowserWindowDriver::BrowserWindowDriver(QWidget *workbenchWindow) : m_window(workbenchWindow) {}

// —— IWindowDriver 12 方法（对位基准 browser/driver.ts 同名方法）——

// 对位基准 setValue：querySelector 命中后直写 value 并派发 input 事件。Qt 侧
// QLineEdit/QPlainTextEdit/QTextEdit 的 setText 本身就会派发 textChanged/输入事件。
void BrowserWindowDriver::setValue(const QString &selector, const QString &text, QString *error)
{
    QWidget *w = findSelector(selector, error);
    if (!w)
    {
        if (error)
            *error = QStringLiteral("setValue: ") + *error;
        ++m_failed;
        return;
    }
    if (auto *edit = qobject_cast<QLineEdit *>(w))
        edit->setText(text);
    else if (auto *plain = qobject_cast<QPlainTextEdit *>(w))
        plain->setPlainText(text);
    else if (auto *rich = qobject_cast<QTextEdit *>(w))
        rich->setPlainText(text);
    else
        reportFailure(&m_failed, "setValue", QStringLiteral("%1 不是文本输入控件").arg(selector));
}

// 对位基准 isActiveElement：不匹配时基准抛错并带焦点链（tagName#id.class > ...）；
// 本仓返回 false 并在 error 里给焦点控件链。
bool BrowserWindowDriver::isActiveElement(const QString &selector, QString *error)
{
    QWidget *w = findSelector(selector, error);
    if (!w)
    {
        if (error)
            *error = QStringLiteral("isActiveElement: ") + *error;
        ++m_failed;
        return false;
    }
    if (QApplication::focusWidget() != w)
    {
        QString chain;
        for (QWidget *el = QApplication::focusWidget(); el; el = el->parentWidget())
        {
            if (!chain.isEmpty())
                chain += QStringLiteral(" > ");
            chain += QStringLiteral("%1(%2)").arg(el->metaObject()->className(), el->objectName());
        }
        if (error)
            *error = QStringLiteral("Active element not found. Current active element is '%1'. Looking for %2")
                         .arg(chain, selector);
        ++m_failed;
        return false;
    }
    return true;
}

// 对位基准 getElements + 私有 serializeElement：querySelectorAll → IElement 序列化。
std::vector<DriverElement> BrowserWindowDriver::getElements(const QString &selector, bool recursive, QString *error)
{
    std::vector<DriverElement> result;
    if (!m_window)
        return result;
    const QList<QWidget *> matches = m_window->findChildren<QWidget *>(selector);
    if (matches.isEmpty())
    {
        if (error)
            *error = QStringLiteral("getElements: 找不到 objectName=%1").arg(selector);
        ++m_failed;
        return result;
    }
    for (QWidget *w : matches)
        result.push_back(serializeElement(w, recursive));
    return result;
}

DriverElement BrowserWindowDriver::serializeElement(QWidget *widget, bool recursive) const
{
    // 对位基准 serializeElement：tagName=DOM 标签 → Qt 取 metaObject 类名；
    // className=DOM class → Qt 样式类；attributes=DOM 属性 → Qt 动态属性；
    // top/left=getTopLeftOffset → 相工作台窗口坐标。
    DriverElement element;
    element.tagName = QString::fromLatin1(widget->metaObject()->className());
    element.className = widget->property("class").toString();
    for (const QByteArray &name : widget->dynamicPropertyNames())
        element.attributes.insert(QString::fromLatin1(name), widget->property(name.constData()));
    if (auto *edit = qobject_cast<QLineEdit *>(widget))
        element.textContent = edit->text();
    else if (auto *plain = qobject_cast<QPlainTextEdit *>(widget))
        element.textContent = plain->toPlainText();
    else if (auto *rich = qobject_cast<QTextEdit *>(widget))
        element.textContent = rich->toPlainText();
    else
        element.textContent = widget->objectName();
    if (m_window)
    {
        const QPoint local = widget->mapTo(m_window, QPoint(0, 0));
        element.left = local.x();
        element.top = local.y();
    }
    if (recursive)
    {
        for (QObject *child : widget->children())
        {
            if (auto *childWidget = qobject_cast<QWidget *>(child))
                element.children.append(QVariant::fromValue(serializeElement(childWidget, true).tagName));
        }
    }
    return element;
}

// 对位基准 getElementXY/_getElementXY：带偏移取元素左上+偏移，不带偏移取中心。
QVariantMap BrowserWindowDriver::getElementXY(const QString &selector, int xoffset, int yoffset, QString *error)
{
    QWidget *w = findSelector(selector, error);
    if (!w)
    {
        if (error)
            *error = QStringLiteral("getElementXY: ") + *error;
        ++m_failed;
        return {};
    }
    QVariantMap xy;
    if (xoffset >= 0 && yoffset >= 0)
    {
        const QPoint topLeft = w->mapTo(m_window, QPoint(0, 0));
        xy.insert(QStringLiteral("x"), topLeft.x() + xoffset);
        xy.insert(QStringLiteral("y"), topLeft.y() + yoffset);
    }
    else
    {
        const QPoint center = w->mapTo(m_window, w->rect().center());
        xy.insert(QStringLiteral("x"), center.x());
        xy.insert(QStringLiteral("y"), center.y());
    }
    return xy;
}

// 对位基准 typeInEditor：textarea/editContext 光标处插入文本。Qt 侧 QPlainTextEdit/
// QTextEdit/QLineEdit 的 insert。
void BrowserWindowDriver::typeInEditor(const QString &selector, const QString &text, QString *error)
{
    QWidget *w = findSelector(selector, error);
    if (!w)
    {
        if (error)
            *error = QStringLiteral("typeInEditor: ") + *error;
        ++m_failed;
        return;
    }
    if (auto *plain = qobject_cast<QPlainTextEdit *>(w))
        plain->insertPlainText(text);
    else if (auto *rich = qobject_cast<QTextEdit *>(w))
        rich->insertPlainText(text);
    else if (auto *edit = qobject_cast<QLineEdit *>(w))
        edit->insert(text);
    else
        reportFailure(&m_failed, "typeInEditor", QStringLiteral("%1 不是编辑器控件").arg(selector));
}

// 对位基准 getEditorSelection：selectionStart/End。
QVariantMap BrowserWindowDriver::getEditorSelection(const QString &selector, QString *error)
{
    QWidget *w = findSelector(selector, error);
    if (!w)
    {
        if (error)
            *error = QStringLiteral("getEditorSelection: ") + *error;
        ++m_failed;
        return {};
    }
    QVariantMap result;
    const QTextCursor *cursor = nullptr;
    QTextCursor plainCursor;
    if (auto *plain = qobject_cast<QPlainTextEdit *>(w))
    {
        plainCursor = plain->textCursor();
        cursor = &plainCursor;
    }
    else if (auto *rich = qobject_cast<QTextEdit *>(w))
    {
        plainCursor = rich->textCursor();
        cursor = &plainCursor;
    }
    if (!cursor)
    {
        reportFailure(&m_failed, "getEditorSelection", QStringLiteral("%1 不是编辑器控件").arg(selector));
        if (error)
            *error = QStringLiteral("Unknown type of element: %1").arg(selector);
        return result;
    }
    result.insert(QStringLiteral("selectionStart"), cursor->selectionStart());
    result.insert(QStringLiteral("selectionEnd"), cursor->selectionEnd());
    return result;
}

// 对位基准 getTerminalBuffer：xterm 缓冲逐行取文本。本仓 minimal 工作台无终端面板
// （xterm 不存在），与基准"Element not found/Xterm not found"语义一致直接报错。
QStringList BrowserWindowDriver::getTerminalBuffer(const QString &selector, QString *error)
{
    ++m_failed;
    if (error)
        *error = QStringLiteral("Xterm not found: %1（本仓无终端面板）").arg(selector);
    reportFailure(&m_failed, "getTerminalBuffer", QStringLiteral("Xterm not found: %1").arg(selector));
    return {};
}

// 对位基准 writeInTerminal：xterm.input(text)。本仓无终端面板，报错同上。
void BrowserWindowDriver::writeInTerminal(const QString &selector, const QString &text, QString *error)
{
    Q_UNUSED(text);
    ++m_failed;
    if (error)
        *error = QStringLiteral("Xterm not found: %1（本仓无终端面板）").arg(selector);
    reportFailure(&m_failed, "writeInTerminal", QStringLiteral("Xterm not found: %1").arg(selector));
}

// 对位基准 getLocaleInfo：language/locale（基准取 platform/common/language.ts 的
// language/locale 全局，本仓取 QLocale）。
DriverLocaleInfo BrowserWindowDriver::getLocaleInfo()
{
    const QLocale locale = QLocale::system();
    DriverLocaleInfo info;
    info.language = QLocale::languageToString(locale.language());
    info.locale = locale.name();
    return info;
}

// 对位基准 getLocalizedStrings：open/close/find 三串（基准取
// platform/languagePacks/common/localizedStrings；Qt 无对应本地化资源，取 tr 口径）。
DriverLocalizedStrings BrowserWindowDriver::getLocalizedStrings()
{
    DriverLocalizedStrings strings;
    strings.open = QObject::tr("打开");
    strings.close = QObject::tr("关闭");
    strings.find = QObject::tr("查找");
    return strings;
}

// 对位基准 getLogs：FileService 读 log 文件夹。本仓 minimal 尚无日志文件落盘
// 契约（本仓无日志落盘能力，属客观差异），返回空集。
std::vector<DriverLogFile> BrowserWindowDriver::getLogs() { return {}; }

// 对位基准 whenWorkbenchRestored：等 Restored 生命周期。本仓 startup() 同步完成
// 后才进事件循环，构造驱动时工作台必然已 restored，直等一轮事件循环。
void BrowserWindowDriver::whenWorkbenchRestored() { QCoreApplication::processEvents(); }

// —— test/automation 等价（Playwright API 名）——

void BrowserWindowDriver::key(const QString &keys, QString *error)
{
    QWidget *target = QApplication::focusWidget() ? QApplication::focusWidget() : m_window.data();
    const QKeySequence sequence(keys);
    const int key = sequence.isEmpty() ? Qt::Key_unknown : sequence[0].key();
    if (!target || key == Qt::Key_unknown)
    {
        reportFailure(&m_failed, "key", QStringLiteral("无法解析键位 %1 或无目标控件").arg(keys));
        if (error)
            *error = QStringLiteral("key: 无法解析 %1").arg(keys);
        return;
    }
    QKeyEvent press(QEvent::KeyPress, key, QApplication::queryKeyboardModifiers(),
                    sequence.toString(QKeySequence::NativeText));
    QApplication::sendEvent(target, &press);
}

void BrowserWindowDriver::click(const QString &selector, QString *error)
{
    QWidget *w = findSelector(selector, error);
    if (!w)
    {
        if (error)
            *error = QStringLiteral("click: ") + *error;
        ++m_failed;
        return;
    }
    const QPoint center = w->rect().center();
    QMouseEvent press(QEvent::MouseButtonPress, center, w->mapToGlobal(center), Qt::LeftButton, Qt::LeftButton,
                      Qt::NoModifier);
    QApplication::sendEvent(w, &press);
    QMouseEvent release(QEvent::MouseButtonRelease, center, w->mapToGlobal(center), Qt::LeftButton, Qt::NoButton,
                        Qt::NoModifier);
    QApplication::sendEvent(w, &release);
}

bool BrowserWindowDriver::capturePage(const QString &absolutePath)
{
    const QPixmap pm = QGuiApplication::primaryScreen()->grabWindow(0);
    if (pm.isNull() || !pm.save(absolutePath))
    {
        reportFailure(&m_failed, "capturePage", QStringLiteral("落盘失败：%1").arg(absolutePath));
        return false;
    }
    return true;
}

void BrowserWindowDriver::command(const QString &id, QString *error)
{
    QString local;
    const QVariant rc = commands::commandsRegistry().executeById(id, {}, &local);
    if (!rc.isValid())
    {
        reportFailure(&m_failed, "command", QStringLiteral("%1：%2").arg(id, local));
        if (error)
            *error = local;
    }
}

// smoketest flow 等价：见 driver.h runScript 注释的 op 词表。
void BrowserWindowDriver::runScript(const std::vector<DriverStep> &steps, const QString &outDir,
                                    std::function<void(int)> onDone)
{
    m_steps = steps;
    m_outDir = outDir;
    m_onDone = std::move(onDone);
    m_step = 0;
    m_failed = 0;
    m_terminated = false;
    if (!m_window)
        return;
    QTimer::singleShot(0, m_window, [this]() {
        // 与入口 --smoke 同款节拍：先一轮事件循环让 dock/ribbon/面板补登与首帧跑完。
        QCoreApplication::processEvents();
        runStep();
    });
}

void BrowserWindowDriver::scheduleNext(int delayMs)
{
    QTimer::singleShot(delayMs, m_window, [this]() { runStep(); });
}

void BrowserWindowDriver::runStep()
{
    if (m_terminated || m_step >= int(m_steps.size()))
    {
        const int code = m_failed > 0 ? 1 : 0;
        std::fprintf(stderr, "[driver] done: %d op(s), %d failed\n", m_step, m_failed);
        if (m_failed > 0)
            std::fprintf(stderr, "[driver] FAILED: %d op(s) failed\n", m_failed);
        if (m_onDone)
        {
            auto done = m_onDone;
            m_onDone = nullptr;
            done(code);
        }
        return;
    }
    const DriverStep step = m_steps.at(m_step++);
    const QVariantMap &p = step.params;

    if (step.op == QLatin1String("command"))
    {
        command(p.value(QStringLiteral("id")).toString());
    }
    else if (step.op == QLatin1String("settle"))
    {
        const QVariant msVar = p.value(QStringLiteral("ms"));
        scheduleNext(msVar.isValid() ? msVar.toInt() : 600);
        return;
    }
    else if (step.op == QLatin1String("capturePage"))
    {
        const QString path = QDir(m_outDir).absoluteFilePath(p.value(QStringLiteral("out")).toString());
        capturePage(path);
    }
    else if (step.op == QLatin1String("key"))
    {
        key(p.value(QStringLiteral("keys")).toString());
    }
    else if (step.op == QLatin1String("click"))
    {
        click(p.value(QStringLiteral("widget")).toString());
    }
    else if (step.op == QLatin1String("setValue") || step.op == QLatin1String("typeInEditor"))
    {
        setValue(p.value(QStringLiteral("widget")).toString(), p.value(QStringLiteral("text")).toString());
    }
    else if (step.op == QLatin1String("terminate"))
    {
        // 对位 smoketest 流程的提前收场：后续步骤跳过，按已有失败数定退出码。
        m_terminated = true;
        return runStep();
    }
    else
    {
        reportFailure(&m_failed, "op", QStringLiteral("未知 op：%1").arg(step.op));
    }
    scheduleNext();
}

QWidget *BrowserWindowDriver::findSelector(const QString &selector, QString *error) const
{
    QWidget *w = m_window ? m_window->findChild<QWidget *>(selector) : nullptr;
    if (!w && error)
        *error = QStringLiteral("Element not found: %1").arg(selector); // 对位基准错误文案
    return w;
}

} // namespace nextpilot::plotscope::workbench
