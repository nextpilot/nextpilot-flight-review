#include "BreadcrumbsPickerWidget.h"

#include "base/common/themables.h"
#include "platform/theme/common/themeService.h"

#include <QApplication>
#include <QCollator>
#include <QHeaderView>
#include <QIcon>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QTimer>

#include <algorithm>
#include <functional>

namespace nextpilot::plotscope::scintillaeditor {

BreadcrumbsPickerWidget::BreadcrumbsPickerWidget(QWidget *parent) : QTreeWidget(parent)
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
    // 对位 VSCode tree.onDidOpen：单击/双击候选项即 reveal。
    connect(this, &QTreeWidget::itemClicked, this, &BreadcrumbsPickerWidget::activate);
    connect(this, &QTreeWidget::itemDoubleClicked, this, &BreadcrumbsPickerWidget::activate);
}

// 对位 VSCode DocumentSymbolComparator：name/type/position 三路均带次排序键，
// name 用 Intl.Collator{numeric:true} 等价的 QCollator{numeric}。
static bool lessBy(const BreadcrumbSymbol &a, const BreadcrumbSymbol &b, const QString &sortOrder)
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
    std::sort(top.begin(), top.end(),
              [&sortOrder](const BreadcrumbSymbol &a, const BreadcrumbSymbol &b) { return lessBy(a, b, sortOrder); });
    std::function<QTreeWidgetItem *(const BreadcrumbSymbol &)> add =
        [&](const BreadcrumbSymbol &s) -> QTreeWidgetItem * {
        auto *item = new QTreeWidgetItem(this);
        item->setText(0, s.name);
        item->setData(0, Qt::UserRole, s.line);
        item->setIcon(0, workbench::renderThemeIcon(base::themeIconFromId(breadcrumbSymbolIconId(s.kind))));
        QList<BreadcrumbSymbol> kids = s.children;
        std::sort(kids.begin(), kids.end(), [&sortOrder](const BreadcrumbSymbol &a, const BreadcrumbSymbol &b) {
            return lessBy(a, b, sortOrder);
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
    // WA_DeleteOnClose 会在 close() 内删除自身；若正处于事件分发（如 eventFilter 收到外部点击），
    // 同步删除当前对象不安全，推迟到事件循环下一轮。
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
