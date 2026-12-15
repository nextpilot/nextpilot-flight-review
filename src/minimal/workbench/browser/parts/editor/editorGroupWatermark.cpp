#include "workbench/browser/parts/editor/editorGroupWatermark.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QResizeEvent>
#include <QVBoxLayout>

namespace nextpilot::plotscope::workbench {

namespace {
// 尺寸全部取自基准 media/editorgroupview.css 的 `.editor-group-watermark` 规则。
constexpr int kBrandMaxWidth = 256;     // .letterpress max-width: 256px
constexpr int kBodyMaxWidth = 320;      // .editor-group-watermark max-width: 320px
constexpr int kBodyGap = 24;            // .editor-group-watermark gap: 24px
constexpr int kRowHeight = 28;          // .watermark-entry height
constexpr int kIconSize = 16;           // .watermark-entry codicon 尺寸
constexpr int kShortcutMaxHeight = 478; // 组内容器高度 ≤478px 时只留字标
// 条目 hover 底色：基准用主题 token 的半透明前景，这里取中性灰，深浅主题通用。
const char kEntryStyle[] = "QPushButton { background: transparent; border: none; text-align: left; padding: 0 8px; }"
                           "QPushButton:hover { background: rgba(128, 128, 128, 0.16); border-radius: 3px; }";
} // namespace

EditorGroupWatermark::EditorGroupWatermark(QWidget *parent) : QWidget(parent)
{
    // 视图自身的选择器：布局恢复后靠它判定"组内内容是水印还是真实编辑器"。
    setObjectName(QStringLiteral("ps.editor.watermark"));

    m_body = new QWidget(this);
    m_body->setMaximumWidth(kBodyMaxWidth);
    auto *body = new QVBoxLayout(m_body);
    body->setContentsMargins(0, 0, 0, 0);
    body->setSpacing(kBodyGap);

    auto *brand = new QLabel(m_body);
    brand->setObjectName(QStringLiteral("ps.editor.watermark.letterpress"));
    brand->setAlignment(Qt::AlignCenter);
    m_brand = brand;
    setScheme(m_scheme);
    body->addWidget(brand, 0, Qt::AlignHCenter);

    m_shortcuts = new QWidget(m_body);
    m_shortcuts->setObjectName(QStringLiteral("ps.editor.watermark.shortcuts"));
    m_shortcutLayout = new QVBoxLayout(m_shortcuts);
    m_shortcutLayout->setContentsMargins(0, 0, 0, 0);
    m_shortcutLayout->setSpacing(2);
    body->addWidget(m_shortcuts);

    // 基准 .editor-group-watermark-wrapper：整块水平 + 垂直居中。
    auto *outer = new QHBoxLayout(this);
    outer->setContentsMargins(16, 16, 16, 16);
    outer->setSpacing(0);
    outer->addStretch(1);
    auto *column = new QVBoxLayout;
    column->addStretch(1);
    column->addWidget(m_body, 0, Qt::AlignHCenter);
    column->addStretch(1);
    outer->addLayout(column, 0);
    outer->addStretch(1);
}

void EditorGroupWatermark::setEntries(const QList<WatermarkEntry> &entries)
{
    m_entries = entries;
    rebuildRows();
}

void EditorGroupWatermark::setCommandHandler(std::function<void(const QString &)> handler)
{
    m_handler = std::move(handler);
}

void EditorGroupWatermark::setScheme(theme::ColorScheme scheme)
{
    m_scheme = scheme;
    // 基准 CSS：`.letterpress { background-image: url('./letterpress-light.svg') }`，
    // `.workbench.vs-dark .letterpress { url('./letterpress-dark.svg') }` —— 字标是两套资源，
    // 不是同一张图染色。高对比两套（hcLight/hcDark）归入 platform/theme/common/theme.h
    // 已登记的"无高对比色表"裁剪，本仓不产出对应资源。
    const QString asset = scheme == theme::ColorScheme::DARK ? QStringLiteral(":/icons/letterpress-dark.svg")
                                                             : QStringLiteral(":/icons/letterpress-light.svg");
    QIcon source(asset);
    if (source.isNull())
    {
        // 资源缺失时退回应用图标，保证空组不是纯白：不静默画空白。
        source = QIcon(QStringLiteral(":/icons/appicon.png"));
    }
    m_logo = source.pixmap(QSize(kBrandMaxWidth, kBrandMaxWidth));
    applyBrand();
}

void EditorGroupWatermark::setCompact(bool compact)
{
    if (m_compact == compact)
        return;
    m_compact = compact;
    updateShortcutVisibility();
}

void EditorGroupWatermark::rebuildRows()
{
    while (QLayoutItem *item = m_shortcutLayout->takeAt(0))
    {
        if (QWidget *widget = item->widget())
            widget->deleteLater();
        delete item;
    }

    for (const WatermarkEntry &entry : m_entries)
    {
        if (entry.command.isEmpty() || entry.label.isEmpty())
            continue;
        auto *row = new QPushButton(m_shortcuts);
        row->setObjectName(QStringLiteral("ps.editor.watermark.entry"));
        row->setFlat(true);
        row->setStyleSheet(QLatin1String(kEntryStyle));
        row->setMinimumHeight(kRowHeight);
        // 行宽不参与布局竞争：条目文案/键位不同会让各行 sizeHint 相差很大，交给布局
        // 抢空间会把整块水印顶偏。宽度由水印块统一决定，行内靠 stretch 吸收余量。
        row->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        row->setMinimumWidth(0);
        row->setCursor(Qt::PointingHandCursor);
        row->setFocusPolicy(Qt::TabFocus);

        auto *layout = new QHBoxLayout(row);
        layout->setContentsMargins(8, 0, 8, 0);
        layout->setSpacing(8);
        if (!entry.icon.isNull())
        {
            auto *icon = new QLabel(row);
            icon->setObjectName(QStringLiteral("ps.editor.watermark.entry.icon"));
            icon->setPixmap(entry.icon.pixmap(kIconSize, kIconSize));
            icon->setFixedSize(kIconSize, kIconSize);
            layout->addWidget(icon);
        }
        auto *label = new QLabel(entry.label, row);
        label->setObjectName(QStringLiteral("ps.editor.watermark.entry.label"));
        layout->addWidget(label);
        layout->addStretch(1);
        if (!entry.keybinding.isEmpty())
        {
            // 基准 KeybindingLabel：键位文本靠右、弱化显示。
            auto *keys = new QLabel(entry.keybinding, row);
            keys->setObjectName(QStringLiteral("ps.editor.watermark.entry.keybinding"));
            keys->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
            keys->setEnabled(false);
            layout->addWidget(keys);
        }

        const QString command = entry.command;
        QObject::connect(row, &QPushButton::clicked, row, [this, command]() {
            if (m_handler)
                m_handler(command);
        });
        m_shortcutLayout->addWidget(row);
    }
    updateShortcutVisibility();
}

void EditorGroupWatermark::updateShortcutVisibility()
{
    const bool room = height() > kShortcutMaxHeight;
    m_shortcuts->setVisible(!m_compact && room && m_shortcutLayout->count() > 0);
}

void EditorGroupWatermark::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    // 水印块固定按"可用宽 - 边距"取，上限 320（基准 max-width）：条目行的 sizeHint
    // 会随文案/键位变长，交给布局竞争会把整块顶到右侧，这里直接钉住宽度保证居中。
    if (m_body)
        m_body->setFixedWidth(qBound(160, width() - 32, kBodyMaxWidth));
    applyBrand();
    updateShortcutVisibility();
}

void EditorGroupWatermark::applyBrand()
{
    // 字标随组尺寸收放：基准 .letterpress 最大 256px，组变窄时按可用宽等比缩。
    if (!m_brand || m_logo.isNull())
        return;
    const int side = qMin(kBrandMaxWidth, qMax(64, qMin(width() - 64, height() / 2)));
    m_brand->setPixmap(m_logo.scaled(side, side, Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

} // namespace nextpilot::plotscope::workbench
