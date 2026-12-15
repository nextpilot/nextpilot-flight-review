#include "breadcrumbsWidget.h"

#include "base/browser/ui/themeIconRenderer.h"
#include "base/common/themables.h"

#include <QApplication>
#include <QCollator>
#include <QContextMenuEvent>
#include <QEnterEvent>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QKeyEvent>
#include <QLabel>
#include <QMenu>
#include <QMouseEvent>
#include <QPixmap>
#include <QSizePolicy>
#include <QTimer>
#include <QTreeWidgetItem>

#include <algorithm>
#include <functional>
#include <utility>

namespace nextpilot::plotscope::scintillaeditor {

namespace {

// VSCode 面包屑段外观（breadcrumbsWidget.css / breadcrumbscontrol.css）：
//   .monaco-breadcrumb-item { display:flex; align-items:center; cursor:pointer; height:100%; outline:none; }
//   —— 无 border、无 background、无按钮立体感，图标 + 文字 flex 排列；故不用 QPushButton。
//   .monaco-breadcrumb-item.selected/.focused .monaco-icon-label { text-decoration-line: underline; }
//   —— 选中/聚焦是文字下划线，不是按钮高亮框。
//   .shows-symbol-icon .codicon[class*='codicon-symbol-'] { padding-right: 6px; }
//   —— 图标与文字间距 6px（用内部 QHBoxLayout spacing=6 承载）。
class BreadcrumbItem : public QWidget
{
public:
    BreadcrumbItem(const QString &text, const QString &iconId, bool showIcon,
                   const BreadcrumbColorProvider &colorProvider, QWidget *parent,
                   std::function<void(const QPoint &)> onPicked)
        : QWidget(parent), m_text(text), m_iconId(iconId), m_showIcon(showIcon), m_colorProvider(colorProvider),
          m_onPicked(std::move(onPicked))
    {
        setObjectName(QStringLiteral("editor.scintilla.breadcrumb.item"));
        setCursor(Qt::PointingHandCursor);
        setFocusPolicy(Qt::NoFocus);
        setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        setAttribute(Qt::WA_Hover, true);

        auto *layout = new QHBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(m_showIcon ? 6 : 0); // padding-right:6px（对位 codicon 规则）。
        m_iconLabel = new QLabel(this);
        m_iconLabel->setObjectName(QStringLiteral("editor.scintilla.breadcrumb.icon"));
        m_iconLabel->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        m_textLabel = new QLabel(text, this);
        m_textLabel->setObjectName(QStringLiteral("editor.scintilla.breadcrumb.text"));
        m_textLabel->setTextInteractionFlags(Qt::NoTextInteraction);
        m_textLabel->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        layout->addWidget(m_iconLabel);
        layout->addWidget(m_textLabel);
        if (!m_showIcon)
            m_iconLabel->hide();
        applyTheme();
    }

    // 对位 registerThemingParticipant：主题切换时重取 breadcrumb.* token 并重绘。
    void applyTheme()
    {
        auto colorOr = [this](const char *token, const char *fallback) -> QColor {
            const QColor c = m_colorProvider ? m_colorProvider(QString::fromLatin1(token)) : QColor();
            return c.isValid() ? c : QColor(QString::fromLatin1(fallback));
        };
        m_fg = colorOr("breadcrumb.foreground", "#CC616161");
        m_focusFg = colorOr("breadcrumb.focusForeground", "#4E4E4E");
        const QColor iconColor = m_hovered ? m_focusFg : m_fg;

        // VSCode 图标走 CSS currentColor；Qt 侧无 codicon 字体，按 base 适配特例把
        // SVG 当蒙版烘焙成目标色（themeIconRenderer.h 注释已登记此平台特例）。
        if (m_showIcon)
        {
            const QIcon icon = nextpilot::plotscope::base::renderThemeIcon(
                nextpilot::plotscope::base::themeIconFromId(m_iconId), iconColor);
            m_iconLabel->setPixmap(icon.pixmap(QSize(16, 16)));
        }

        // 文字色（无 border/background）：对位 .monaco-breadcrumb-item 纯文字项。
        m_textLabel->setStyleSheet(QStringLiteral("#editor\\.scintilla\\.breadcrumb\\.text { color: %1; }")
                                       .arg(m_hovered ? m_focusFg.name() : m_fg.name()));
        // .selected/.focused 下划线：用 QFont 下划线承载（QLabel 无 text-decoration）。
        QFont f = m_textLabel->font();
        f.setUnderline(m_hovered);
        m_textLabel->setFont(f);
    }

    void setHovered(bool hovered)
    {
        if (m_hovered == hovered)
            return;
        m_hovered = hovered;
        applyTheme();
    }

protected:
    void enterEvent(QEnterEvent *) override { setHovered(true); }
    void leaveEvent(QEvent *) override { setHovered(false); }
    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton && m_onPicked)
            m_onPicked(mapToGlobal(QPoint(0, height())));
    }

private:
    QString m_text;
    QString m_iconId;
    bool m_showIcon = false;
    BreadcrumbColorProvider m_colorProvider;
    std::function<void(const QPoint &)> m_onPicked;
    QLabel *m_iconLabel = nullptr;
    QLabel *m_textLabel = nullptr;
    QColor m_fg;
    QColor m_focusFg;
    bool m_hovered = false;
};

// 分隔符：对位 .codicon-breadcrumb-separator（chevronRight），CSS color:inherit → breadcrumb.foreground。
class BreadcrumbSeparator : public QLabel
{
public:
    explicit BreadcrumbSeparator(const BreadcrumbColorProvider &colorProvider, QWidget *parent)
        : QLabel(parent), m_colorProvider(colorProvider)
    {
        setObjectName(QStringLiteral("editor.scintilla.breadcrumb.separator"));
        setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        applyTheme();
    }

    void applyTheme()
    {
        const QColor fg = m_colorProvider ? m_colorProvider(QStringLiteral("breadcrumb.foreground")) : QColor();
        if (fg.isValid())
        {
            const QIcon icon = nextpilot::plotscope::base::renderThemeIcon(
                nextpilot::plotscope::base::themeIconFromId(QStringLiteral("chevronRight")), fg);
            setPixmap(icon.pixmap(QSize(12, 12)));
        }
        else
        {
            setText(QStringLiteral("\u203A"));
        }
    }

private:
    BreadcrumbColorProvider m_colorProvider;
};

} // namespace

BreadcrumbsWidget::BreadcrumbsWidget(QWidget *parent, BreadcrumbColorProvider colorProvider)
    : QWidget(parent), m_colorProvider(std::move(colorProvider))
{
    setObjectName(QStringLiteral("editor.scintilla.breadcrumbs"));
    setAttribute(Qt::WA_StyledBackground, true);
    setAutoFillBackground(true);
    m_layout = new QHBoxLayout(this);
    m_layout->setContentsMargins(6, 0, 6, 0);
    m_layout->setSpacing(2);
    m_layout->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    hide();
}

void BreadcrumbsWidget::contextMenuEvent(QContextMenuEvent *event)
{
    QMenu menu(this);
    QAction *copy = menu.addAction(QStringLiteral("复制符号路径"));
    if (menu.exec(event->globalPos()) == copy)
        emit copyPathRequested();
}

void BreadcrumbsWidget::clearSegments()
{
    while (QLayoutItem *item = m_layout->takeAt(0))
    {
        if (QWidget *w = item->widget())
            w->deleteLater();
        delete item;
    }
}

int BreadcrumbsWidget::segmentCount() const { return m_layout->count(); }

void BreadcrumbsWidget::refreshTheme()
{
    // 对位 registerThemingParticipant：每个段/分隔符重取 breadcrumb.* token。
    // 内部类无 Q_OBJECT（局部类不参与 AUTOMOC），按 objectName 分发。
    for (int i = 0; i < m_layout->count(); ++i)
    {
        QWidget *w = m_layout->itemAt(i)->widget();
        if (!w)
            continue;
        if (w->objectName() == QStringLiteral("editor.scintilla.breadcrumb.item"))
            static_cast<BreadcrumbItem *>(w)->applyTheme();
        else if (w->objectName() == QStringLiteral("editor.scintilla.breadcrumb.separator"))
            static_cast<BreadcrumbSeparator *>(w)->applyTheme();
    }
}

void BreadcrumbsWidget::setPath(const QString &fileName, const QList<BreadcrumbSymbol> &symbols, bool icons,
                                const QString &sortOrder, std::function<void(int)> onJump)
{
    clearSegments();
    m_symbols = symbols;
    m_fileName = fileName;
    m_icons = icons;
    m_sortOrder = sortOrder;
    Q_UNUSED(onJump);

    // 段始终可点击（icons 只控制是否渲染图标），点击一律发 segmentPicked 弹 picker。
    auto addSegment = [this](const QString &text, const QString &iconId, std::function<void(const QPoint &)> onPicked) {
        auto *item = new BreadcrumbItem(text, iconId, m_icons, m_colorProvider, this, std::move(onPicked));
        m_layout->addWidget(item);
    };

    // 文件段：filePath=off 时调用方传空 → 不显示。对位 VSCode 文件段用 symbolFile codicon。
    if (!fileName.isEmpty())
    {
        addSegment(fileName, QStringLiteral("symbolFile"),
                   [this](const QPoint &pos) { emit segmentPicked(-1, true, pos); });
    }
    for (int i = 0; i < symbols.size(); ++i)
    {
        const BreadcrumbSymbol &symbol = symbols[i];
        m_layout->addWidget(new BreadcrumbSeparator(m_colorProvider, this));

        const int idx = i;
        addSegment(symbol.name, breadcrumbSymbolIconId(symbol.kind),
                   [this, idx](const QPoint &pos) { emit segmentPicked(idx, false, pos); });
    }
    setFixedHeight(kBreadcrumbsHeight);
    show();
    raise();
}

// ---- BreadcrumbsPickerWidget（对位 breadcrumbsControl.ts 内的 BreadcrumbsOutlinePicker）----

BreadcrumbsPickerWidget::BreadcrumbsPickerWidget(QWidget *parent, BreadcrumbColorProvider colorProvider)
    : QTreeWidget(parent), m_colorProvider(std::move(colorProvider))
{
    setWindowFlags(Qt::Popup | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_DeleteOnClose, true);
    setHeaderHidden(true);
    setRootIsDecorated(true);
    setIndentation(14);
    setSelectionBehavior(QAbstractItemView::SelectRows);
    setSelectionMode(QAbstractItemView::SingleSelection);
    setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setFocusPolicy(Qt::StrongFocus);
    setObjectName(QStringLiteral("editor.scintilla.breadcrumbs.picker"));
    qApp->installEventFilter(this);
    connect(this, &QTreeWidget::itemClicked, this, &BreadcrumbsPickerWidget::activate);
    connect(this, &QTreeWidget::itemDoubleClicked, this, &BreadcrumbsPickerWidget::activate);
}

// 对位 VSCode DocumentSymbolComparator：name/type/position 三路均带次排序键，
// name 用 Intl.Collator{numeric:true} 等价的 QCollator{numeric}。
static bool breadcrumbLessBy(const BreadcrumbSymbol &a, const BreadcrumbSymbol &b, const QString &sortOrder)
{
    QCollator collator;
    collator.setNumericMode(true);
    const int byName = collator.compare(a.name, b.name);
    const int byType = static_cast<int>(a.kind) - static_cast<int>(b.kind);
    const int byPos = a.line - b.line;
    if (sortOrder == QLatin1String("name"))
        return byName != 0 ? byName < 0 : byPos < 0;
    if (sortOrder == QLatin1String("type"))
        return byType != 0 ? byType < 0 : (byName != 0 ? byName < 0 : byPos < 0);
    return byPos != 0 ? byPos < 0 : byName < 0;
}

void BreadcrumbsPickerWidget::setInput(const BreadcrumbSymbol &symbol, const QString &sortOrder)
{
    clear();
    QList<BreadcrumbSymbol> top = symbol.children;
    std::sort(top.begin(), top.end(), [&sortOrder](const BreadcrumbSymbol &a, const BreadcrumbSymbol &b) {
        return breadcrumbLessBy(a, b, sortOrder);
    });
    std::function<QTreeWidgetItem *(const BreadcrumbSymbol &)> add =
        [&](const BreadcrumbSymbol &s) -> QTreeWidgetItem * {
        auto *item = new QTreeWidgetItem(this);
        item->setText(0, s.name);
        item->setData(0, Qt::UserRole, s.line);
        const QColor iconColor = m_colorProvider ? m_colorProvider(QStringLiteral("breadcrumb.foreground")) : QColor();
        item->setIcon(0, nextpilot::plotscope::base::renderThemeIcon(
                             nextpilot::plotscope::base::themeIconFromId(breadcrumbSymbolIconId(s.kind)),
                             iconColor.isValid() ? iconColor : QColor(QStringLiteral("#858585"))));
        QList<BreadcrumbSymbol> kids = s.children;
        std::sort(kids.begin(), kids.end(), [&sortOrder](const BreadcrumbSymbol &a, const BreadcrumbSymbol &b) {
            return breadcrumbLessBy(a, b, sortOrder);
        });
        for (const auto &kid : kids)
            item->addChild(add(kid));
        return item;
    };
    for (const auto &s : top)
        add(s);
    if (topLevelItem(0))
    {
        setCurrentItem(topLevelItem(0));
        topLevelItem(0)->setSelected(true);
    }
    if (top.isEmpty())
        hide();
}

void BreadcrumbsPickerWidget::activate(QTreeWidgetItem *item)
{
    if (!item)
        return;
    emit picked(item->data(0, Qt::UserRole).toInt());
    closeSafely();
}

void BreadcrumbsPickerWidget::closeSafely()
{
    // WA_DeleteOnClose 会在 close() 内删除自身；事件分发中同步删除不安全，推迟到下一轮。
    QTimer::singleShot(0, this, [this]() { close(); });
}

void BreadcrumbsPickerWidget::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)
    {
        activate(currentItem());
        return;
    }
    if (event->key() == Qt::Key_Escape)
    {
        closeSafely();
        return;
    }
    QTreeWidget::keyPressEvent(event);
}

bool BreadcrumbsPickerWidget::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::MouseButtonPress)
    {
        auto *me = static_cast<QMouseEvent *>(event);
        if (!rect().contains(mapFromGlobal(me->globalPos())))
            closeSafely();
    }
    return QTreeWidget::eventFilter(watched, event);
}

} // namespace nextpilot::plotscope::scintillaeditor
