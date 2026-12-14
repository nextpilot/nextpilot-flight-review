#include "BreadcrumbsPickerWidget.h"

#include "base/common/themables.h"
#include "platform/theme/common/themeService.h"

#include <QApplication>
#include <QHeaderView>
#include <QIcon>
#include <QKeyEvent>
#include <QMouseEvent>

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
}

static bool lessBy(const BreadcrumbSymbol &a, const BreadcrumbSymbol &b, const QString &sortOrder)
{
    if (sortOrder == QLatin1String("name"))
        return a.name < b.name;
    if (sortOrder == QLatin1String("type"))
        return static_cast<int>(a.kind) < static_cast<int>(b.kind);
    return a.line < b.line;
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

void BreadcrumbsPickerWidget::activateCurrent()
{
    if (QTreeWidgetItem *item = currentItem())
    {
        emit picked(item->data(0, Qt::UserRole).toInt());
        close();
    }
}

void BreadcrumbsPickerWidget::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)
    {
        activateCurrent();
        return;
    }
    if (event->key() == Qt::Key_Escape)
    {
        close();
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
            close();
    }
    return QTreeWidget::eventFilter(watched, event);
}

} // namespace nextpilot::plotscope::scintillaeditor
