#include "BreadcrumbsWidget.h"

#include "base/common/themables.h"
#include "platform/theme/common/themeService.h"

#include <QContextMenuEvent>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QSizePolicy>

namespace nextpilot::plotscope::scintillaeditor {

BreadcrumbsWidget::BreadcrumbsWidget(QWidget *parent) : QWidget(parent)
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

int BreadcrumbsWidget::segmentCount() const
{
    int count = m_layout->count();
    return count;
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
    auto addSegment = [this](const QString &text, bool icon, const QString &iconId) -> QPushButton * {
        auto *button = new QPushButton(text, this);
        if (icon)
        {
            const QIcon rendered = workbench::renderThemeIcon(base::themeIconFromId(iconId));
            if (!rendered.isNull())
                button->setIcon(rendered);
        }
        button->setFlat(true);
        button->setCursor(Qt::PointingHandCursor);
        button->setFocusPolicy(Qt::NoFocus);
        button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        m_layout->addWidget(button);
        return button;
    };

    // 文件段：filePath=off 时调用方传空 → 不显示。对位 VSCode 文件段用 symbolFile codicon。
    if (!fileName.isEmpty())
    {
        QPushButton *button = addSegment(fileName, m_icons, QStringLiteral("symbolFile"));
        connect(button, &QPushButton::clicked, this,
                [this, button]() { emit segmentPicked(-1, true, button->mapToGlobal(QPoint(0, button->height()))); });
    }
    for (int i = 0; i < symbols.size(); ++i)
    {
        const BreadcrumbSymbol &symbol = symbols[i];
        if (m_icons)
        {
            auto *sep = new QLabel(this);
            sep->setPixmap(workbench::renderThemeIcon(base::themeIconFromId(QStringLiteral("chevronRight")))
                               .pixmap(QSize(12, 12)));
            sep->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
            m_layout->addWidget(sep);
        }
        else
        {
            auto *sep = new QLabel(QStringLiteral("›"), this);
            sep->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
            m_layout->addWidget(sep);
        }
        QPushButton *button = addSegment(symbol.name, m_icons, breadcrumbSymbolIconId(symbol.kind));
        connect(button, &QPushButton::clicked, this, [this, button, i]() {
            emit segmentPicked(i, false, button->mapToGlobal(QPoint(0, button->height())));
        });
    }
    setFixedHeight(24);
    show();
    raise();
}

} // namespace nextpilot::plotscope::scintillaeditor
