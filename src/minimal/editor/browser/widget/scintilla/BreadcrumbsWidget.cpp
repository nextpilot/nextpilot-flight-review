#include "BreadcrumbsWidget.h"

#include <QHBoxLayout>
#include <QLabel>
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

void BreadcrumbsWidget::setPath(const QString &fileName, const QList<BreadcrumbSymbol> &symbols,
                                std::function<void(int)> onJump)
{
    // 清空旧段（QLayout::takeAt 后 delete widget）。
    while (QLayoutItem *item = m_layout->takeAt(0))
    {
        if (QWidget *w = item->widget())
            w->deleteLater();
        delete item;
    }
    auto addLabel = [this](const QString &text) {
        auto *label = new QLabel(text, this);
        label->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        m_layout->addWidget(label);
    };
    // 文件段：filePath=off 时调用方传空 → 不显示；否则显示文件名。
    if (!fileName.isEmpty())
        addLabel(fileName);
    for (const BreadcrumbSymbol &symbol : symbols)
    {
        addLabel(QStringLiteral("›"));
        auto *button = new QPushButton(symbol.name, this);
        button->setFlat(true);
        button->setCursor(Qt::PointingHandCursor);
        button->setFocusPolicy(Qt::NoFocus);
        button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        const int line = symbol.line;
        connect(button, &QPushButton::clicked, this, [onJump, line]() {
            if (onJump)
                onJump(line);
        });
        m_layout->addWidget(button);
    }
    setFixedHeight(24);
    show();
    raise();
}

} // namespace nextpilot::plotscope::scintillaeditor
