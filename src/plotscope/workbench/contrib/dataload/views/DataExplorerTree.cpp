// DataExplorer 视图层：数据源树 widget（从原 3347 行 DataExplorerContribution.cpp 拆出）。
// 只负责 UI 展示与交互；数据操作按命令 id 走命令总线，不直接调用命令 handler。
// 对位 VSCode 的 view 与 command 分层。
#include "DataExplorerContribution.h"
#include "DataExplorerTree.h"
#include "DataExplorerShared.h"

#include "ChannelMime.h"
#include "DataDialogs.h"
#include "IDataEngineService.h"
#include "DataSource.h"
#include "Dataset.h"
#include "DatasetTable.h"
#include "ParserCatalog.h"
#include "Source.h"
#include "platform/commands/common/commands.h"
#include "platform/contextview/browser/contextView.h" // IContextMenuService（统一右键菜单）
#include "base/common/actions.h"                      // base::IAction / SubmenuAction
#include "platform/theme/common/themeService.h"
#include "platform/theme/browser/iconsStyleSheet.h" // renderThemeIcon（browser 面）
#include "platform/dialogs/common/dialogs.h"
#include "platform/instantiation/common/instantiation.h"
#include "platform/notification/common/notification.h"
#include "workbench/common/views.h"
#include "workbench/services/editor/common/editorService.h"
#include "platform/extensions/common/extensions.h"

#include <QAbstractItemView>
#include <QAction>
#include <QApplication>
#include <QByteArray>
#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QCursor>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QDrag>
#include <QFileInfo>
#include <QFont>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QInputDialog>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QLabel>
#include <QLineEdit>
#include <QList>
#include <QMimeData>
#include <QMouseEvent>
#include <QObject>
#include <QPainter>
#include <QPalette>
#include <QPen>
#include <QPoint>
#include <QPixmap>
#include <QPolygonF>
#include <QPushButton>
#include <QRect>
#include <QSet>
#include <QSpinBox>
#include <QStyle>
#include <QStyledItemDelegate>
#include <QString>
#include <QStringList>
#include <QTextStream>
#include <QTimer>
#include <QToolButton>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QUrl>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <functional>
#include <memory>

namespace nextpilot::plotscope::contrib::data {

using namespace nextpilot::plotscope;
using dataengine::Dataset;
using dataengine::DatasetId;
using dataengine::DataSourceInfo;
using dataengine::IModelService;
using dataengine::SourceKind;
using dataengine::SourceState;
using dataengine::Table;
using namespace explorer;

namespace {

// 数据源行卡片底色：比树底色略深，明暗主题自适应（取 base 向 text 混 6%）。
QColor sourceCardColor(const QPalette &pal)
{
    const QColor base = pal.color(QPalette::Base);
    const QColor text = pal.color(QPalette::Text);
    const auto mix = [](int a, int b) { return a + (b - a) * 6 / 100; };
    return QColor(mix(base.red(), text.red()), mix(base.green(), text.green()), mix(base.blue(), text.blue()));
}

// 状态底色（对齐老界面 loaded绿/live青/off灰的半透明叠加）。
QColor stateTint(const QString &stateLabel, const QPalette &pal)
{
    Q_UNUSED(pal);
    if (stateLabel == QStringLiteral("运行中"))
        return QColor(57, 197, 207); // 青
    if (stateLabel == QStringLiteral("已加载") || stateLabel == QStringLiteral("已暂停"))
        return QColor(126, 231, 135); // 绿
    if (stateLabel == QStringLiteral("错误"))
        return QColor(229, 72, 77); // 红
    return QColor(110, 125, 136);   // 灰/离线
}

// 只接管 kind=="source" 的节点自绘，其余交回基类，拖拽/选中/展开不受影响。
class SourceRowDelegate : public QStyledItemDelegate
{
public:
    explicit SourceRowDelegate(QObject *parent = nullptr) : QStyledItemDelegate(parent) {}

    QSize sizeHint(const QStyleOptionViewItem &opt, const QModelIndex &index) const override
    {
        if (index.data(kRoleNodeKind).toString() != QStringLiteral("source"))
            return QStyledItemDelegate::sizeHint(opt, index);
        QSize s = QStyledItemDelegate::sizeHint(opt, index);
        s.setHeight(qMax(s.height(), 40));
        return s;
    }

    void paint(QPainter *p, const QStyleOptionViewItem &opt, const QModelIndex &index) const override
    {
        if (index.data(kRoleNodeKind).toString() != QStringLiteral("source"))
        {
            QStyledItemDelegate::paint(p, opt, index);
            return;
        }
        const bool active = index.data(kRoleSourceActive).toBool();
        const QPalette &pal = opt.palette;
        const QColor card = sourceCardColor(pal);
        const QRect r = opt.rect;
        auto *view = qobject_cast<const QTreeWidget *>(parent());
        const int cardRight = (view ? view->viewport()->width() : r.right()) - 1;
        const int cardLeft = 0;

        p->save();
        p->fillRect(QRect(cardLeft, r.top(), cardRight - cardLeft, r.height()),
                    opt.state & QStyle::State_Selected ? pal.color(QPalette::Highlight).lighter(120) : card);
        if (!(opt.state & QStyle::State_Selected))
        {
            QColor tint = stateTint(index.data(Qt::UserRole).toString(), pal);
            tint.setAlpha(26);
            p->fillRect(QRect(cardLeft, r.top(), cardRight - cardLeft, r.height()), tint);
        }
        if (opt.state & QStyle::State_MouseOver)
        {
            QColor hover = pal.color(QPalette::Text);
            hover.setAlpha(14);
            p->fillRect(QRect(cardLeft, r.top(), cardRight - cardLeft, r.height()), hover);
        }
        // 激活源左侧竖条：语义 token 不可得时回落历史橙 #f2b134。
        if (active)
            p->fillRect(QRect(cardLeft, r.top(), 3, r.height()), QColor(QStringLiteral("#f2b134")));
        p->setPen(pal.color(QPalette::Mid));
        p->drawLine(cardLeft, r.bottom(), cardRight, r.bottom());

        const bool expanded = view && view->isExpanded(index);
        const bool hasChildren = index.model()->hasChildren(index);
        const int arrowX = cardLeft + 9;
        const int arrowY = r.top() + r.height() / 2;
        if (hasChildren)
        {
            p->setBrush(pal.color(QPalette::Text));
            p->setPen(Qt::NoPen);
            if (expanded)
                p->drawPolygon(QPolygonF(
                    {QPointF(arrowX - 3, arrowY - 2), QPointF(arrowX + 4, arrowY - 2), QPointF(arrowX, arrowY + 3)}));
            else
                p->drawPolygon(QPolygonF(
                    {QPointF(arrowX - 2, arrowY - 4), QPointF(arrowX - 2, arrowY + 4), QPointF(arrowX + 4, arrowY)}));
        }

        const QString text = index.data(Qt::DisplayRole).toString();
        const int sep = text.indexOf(QLatin1Char('\n'));
        const QString name = sep < 0 ? text : text.left(sep);
        const QString meta = sep < 0 ? QString() : text.mid(sep + 1);
        const bool live = index.data(kRoleSourceKind).toString() == QStringLiteral("live");
        const int iconZone = live ? 70 : 48;
        const int left = cardLeft + (hasChildren ? 22 : 8);
        const int textW = qMax(10, cardRight - left - iconZone);
        QFont nameFont = opt.font;
        nameFont.setPixelSize(12);
        QFont metaFont = opt.font;
        metaFont.setPixelSize(10);
        p->setFont(nameFont);
        p->setPen(pal.color(QPalette::Text));
        p->drawText(QRect(left, r.top() + 2, textW, 16),
                    Qt::AlignLeft | Qt::AlignVCenter | Qt::TextElideMode::ElideRight, name);
        if (!meta.isEmpty())
        {
            p->setFont(metaFont);
            p->setPen(pal.color(QPalette::Text).lighter(155));
            p->drawText(QRect(left, r.top() + 18, textW, 14),
                        Qt::AlignLeft | Qt::AlignVCenter | Qt::TextElideMode::ElideRight, meta);
        }

        const int iconY = r.top() + (r.height() - 16) / 2;
        auto drawIcon = [&](const QIcon &ic, int x) {
            if (!ic.isNull())
                ic.paint(p, QRect(cardRight - iconZone + x, iconY, 16, 16));
        };
        // 卡片按钮图标走主题读回接口 + Qt 渲染特例：直读 SVG 会带出浅色主题写死的灰。
        const QIcon playIcon = workbench::renderThemeIcon({QStringLiteral("play"), std::nullopt});
        const QIcon pauseIcon = workbench::renderThemeIcon({QStringLiteral("pause"), std::nullopt});
        const QIcon settingsIcon = workbench::renderThemeIcon({QStringLiteral("settings"), std::nullopt});
        const QIcon trashIcon = workbench::renderThemeIcon({QStringLiteral("trash"), std::nullopt});
        if (live)
        {
            const bool paused = index.data(Qt::UserRole).toString() == QStringLiteral("已暂停");
            drawIcon(paused ? playIcon : pauseIcon, 4);
            drawIcon(settingsIcon, 26);
            drawIcon(trashIcon, 48);
        }
        else
        {
            drawIcon(settingsIcon, 4);
            drawIcon(trashIcon, 26);
        }
        p->restore();
    }
};

enum class SourceRowAction
{
    Config,
    Remove,
    PauseResume
};

// 列节点可拖拽：只发 ChannelMime 逻辑标识，不暴露 Dataset 内部结构。
class ChannelTreeWidget : public QTreeWidget
{
public:
    explicit ChannelTreeWidget(QWidget *parent = nullptr) : QTreeWidget(parent) {}

    std::function<void(int, SourceRowAction)> onRowAction;

protected:
    void mousePressEvent(QMouseEvent *e) override
    {
        if (e->button() == Qt::LeftButton && onRowAction)
        {
            QTreeWidgetItem *item = itemAt(e->pos());
            if (item && item->data(0, kRoleNodeKind).toString() == QStringLiteral("source"))
            {
                const QRect row = visualRect(indexFromItem(item));
                const int cardRight = viewport()->width() - 1;
                const bool live = item->data(0, kRoleSourceKind).toString() == QStringLiteral("live");
                const int iconZone = live ? 70 : 48;
                const int iconY = row.top() + (row.height() - 16) / 2;
                const int sid = item->data(0, kRoleSourceId).toInt();
                const int cfgOff = live ? 26 : 4;
                const int delOff = live ? 48 : 26;
                if (live && QRect(cardRight - iconZone + 4, iconY, 16, 16).contains(e->pos()))
                {
                    onRowAction(sid, SourceRowAction::PauseResume);
                    return;
                }
                if (QRect(cardRight - iconZone + cfgOff, iconY, 16, 16).contains(e->pos()))
                {
                    onRowAction(sid, SourceRowAction::Config);
                    return;
                }
                if (QRect(cardRight - iconZone + delOff, iconY, 16, 16).contains(e->pos()))
                {
                    onRowAction(sid, SourceRowAction::Remove);
                    return;
                }
            }
        }
        QTreeWidget::mousePressEvent(e);
    }

    void startDrag(Qt::DropActions supportedActions) override
    {
        QTreeWidgetItem *item = currentItem();
        if (!item)
            return;
        const QVariant dsId = item->data(0, kRoleDatasetId);
        const QVariant table = item->data(0, kRoleTable);
        const QVariant column = item->data(0, kRoleColumn);
        if (!dsId.isValid() || !table.isValid() || !column.isValid())
            return;
        auto *mime = new QMimeData;
        mime->setData(QString::fromLatin1(dataengine::channel_mime::type()),
                      dataengine::channel_mime::encode(dsId.toInt(), table.toString(), column.toString()).toUtf8());
        mime->setText(table.toString() + QLatin1Char('.') + column.toString());
        auto *drag = new QDrag(this);
        drag->setMimeData(mime);
        drag->exec(supportedActions, Qt::CopyAction);
    }
};

// 数据集树 widget：数据源为顶层（每行一个源），展开直接是表/列；dataset 层 UI 透明化。
// 对位老 DataManagerPanel 的完整能力，数据来源为构造注入的 IDataEngineService（不依赖老 AppContext）。
class DataSourceTreeWidget : public QWidget
{
public:
    // 订阅句柄随宿主销毁撤销：宿主先于 ModelService 析构时，必须先断开回调，
    // 否则 ModelService 后续发事件会回调已销毁的 widget（use-after-free）。
    ~DataSourceTreeWidget() override
    {
        if (m_modelAddedSub)
            m_modelAddedSub->dispose();
        if (m_modelRemovedSub)
            m_modelRemovedSub->dispose();
    }

    DataSourceTreeWidget(workbench::IEditorService *editors,
                         ::nextpilot::plotscope::dataengine::IDataEngineService *service,
                         ::nextpilot::plotscope::dataengine::IModelService *models,
                         notification::INotificationService *notify, dialogs::IFileDialogService *fileDialogs,
                         workbench::IContextMenuService *contextMenu, QWidget *parent)
        : QWidget(parent), m_editors(editors), m_service(service), m_models(models), m_notify(notify),
          m_fileDialogs(fileDialogs), m_contextMenu(contextMenu), m_tree(nullptr), m_filter(nullptr),
          m_srcCount(nullptr), m_empty(nullptr)
    {
        auto *lay = new QVBoxLayout(this);
        lay->setContentsMargins(0, 0, 0, 0);
        lay->setSpacing(0);

        // 标题行：源计数（左侧 section header 已给标题，避免重复）。
        auto *headerRow = new QWidget(this);
        auto *headerLay = new QHBoxLayout(headerRow);
        headerLay->setContentsMargins(8, 6, 8, 4);
        headerLay->addStretch(1);
        m_srcCount = new QLabel(QStringLiteral("0 源 · 0 已连接"), headerRow);
        m_srcCount->setObjectName(QStringLiteral("textDim"));
        headerLay->addWidget(m_srcCount);
        lay->addWidget(headerRow);

        // chip：字段 / 参数 / 消息（对齐老界面隐藏，保留能力与测试入口）。
        auto *chipHost = new QWidget(this);
        auto *chipLay = new QHBoxLayout(chipHost);
        chipLay->setContentsMargins(6, 2, 6, 2);
        chipLay->setSpacing(4);
        const QString chipQss = QStringLiteral(
            "QToolButton#sourceChip{background:palette(button);border:1px solid palette(mid);border-radius:9px;"
            "color:palette(button-text);font-size:11px;padding:2px 8px;}"
            "QToolButton#sourceChip:checked{background:palette(highlight);color:palette(highlighted-text);}");
        const char *chipLabels[3] = {"字段 0", "参数 0", "消息 0"};
        for (int i = 0; i < 3; ++i)
        {
            auto *chip = new QToolButton(chipHost);
            chip->setCheckable(true);
            chip->setChecked(i == 0);
            // chipLabels 是 UTF-8 中文字面量：fromLatin1 会出乱码，必须 fromUtf8。
            chip->setText(QString::fromUtf8(chipLabels[i]));
            chip->setObjectName(QStringLiteral("sourceChip"));
            chip->setStyleSheet(chipQss);
            chip->setProperty("chipIndex", i);
            m_chips[i] = chip;
            chipLay->addWidget(chip, 1);
            connect(chip, &QToolButton::clicked, this, [this, i] { selectChip(i); });
        }
        chipHost->hide();
        lay->addWidget(chipHost);

        m_filter = new QLineEdit(this);
        m_filter->setPlaceholderText(QStringLiteral("搜索字段 / 参数 / 消息"));
        m_filter->setClearButtonEnabled(true);
        m_filter->setObjectName(QStringLiteral("searchBox"));
        m_filter->setFixedHeight(30);
        // 搜索框前置图标同样走主题读回接口：直读 SVG 在深色主题下几乎看不见。
        const QIcon searchIcon = workbench::renderThemeIcon({QStringLiteral("search"), std::nullopt});
        if (!searchIcon.isNull())
            m_filter->addAction(searchIcon, QLineEdit::LeadingPosition);
        lay->addWidget(m_filter);
        connect(m_filter, &QLineEdit::textChanged, this, &DataSourceTreeWidget::applyFilter);

        m_tree = new ChannelTreeWidget(this);
        m_tree->header()->hide();
        m_tree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
        m_tree->setItemDelegate(new SourceRowDelegate(m_tree));
        m_tree->setDragEnabled(true);
        m_tree->setDragDropMode(QAbstractItemView::DragOnly);
        m_tree->setDefaultDropAction(Qt::CopyAction);
        m_tree->setContextMenuPolicy(Qt::CustomContextMenu);
        m_tree->setIndentation(14);
        m_tree->setObjectName(QStringLiteral("dataSourceTree"));
        static_cast<ChannelTreeWidget *>(m_tree)->onRowAction = [this](int sourceId, SourceRowAction action) {
            onSourceRowAction(sourceId, action);
        };
        lay->addWidget(m_tree, 1);

        // 空态：无源时显示提示。
        m_empty = new QWidget(this);
        m_empty->setObjectName(QStringLiteral("dataEmptyState"));
        auto *emptyLay = new QVBoxLayout(m_empty);
        // 标题与正文拆成两个 QLabel：单个 label 用 "\n" 换行时，布局按单行高度分配，
        // 窄栏下两行会重叠、第三行被裁。上下加 stretch 实现居中，
        // 正文随内容增高，避免被压扁。
        emptyLay->setContentsMargins(8, 8, 8, 8);
        emptyLay->setSpacing(8);
        emptyLay->addStretch(1);
        auto *emptyTitle = new QLabel(QStringLiteral("还没有数据源"), m_empty);
        emptyTitle->setAlignment(Qt::AlignCenter);
        emptyTitle->setObjectName(QStringLiteral("textDim"));
        emptyLay->addWidget(emptyTitle);
        auto *emptyHint = new QLabel(QStringLiteral("打开飞行日志，或连接一个数据源开始分析"), m_empty);
        emptyHint->setAlignment(Qt::AlignCenter);
        emptyHint->setWordWrap(true);
        emptyHint->setObjectName(QStringLiteral("textDim"));
        emptyHint->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
        emptyLay->addWidget(emptyHint);

        auto *openBtn = new QPushButton(QStringLiteral("打开数据文件…"), m_empty);
        openBtn->setObjectName(QStringLiteral("dataOpenFile"));
        connect(openBtn, &QPushButton::clicked, this, [] { executeIfRegistered(kCmdLoadPick); });
        emptyLay->addWidget(openBtn);

        auto *recentBtn = new QPushButton(QStringLiteral("最近文件…"), m_empty);
        recentBtn->setObjectName(QStringLiteral("dataRecentFiles"));
        connect(recentBtn, &QPushButton::clicked, this, [this] { showRecentFilesMenu(QCursor::pos()); });
        emptyLay->addWidget(recentBtn);

        auto *liveBtn = new QPushButton(QStringLiteral("连接实时数据源（UDP）…"), m_empty);
        liveBtn->setObjectName(QStringLiteral("dataLiveConnect"));
        connect(liveBtn, &QPushButton::clicked, this, [] { executeIfRegistered(kCmdLiveConnect); });
        emptyLay->addWidget(liveBtn);
        emptyLay->addStretch(1);
        lay->addWidget(m_empty, 1);

        // 底部状态条：live 绿点 + record 红点（对位老面板 updateLiveStatus）。
        m_liveStatus = new QLabel(this);
        m_liveStatus->setTextFormat(Qt::RichText);
        m_liveStatus->setObjectName(QStringLiteral("textDim"));
        m_liveStatus->setContentsMargins(8, 2, 8, 2);
        m_liveStatus->hide();
        lay->addWidget(m_liveStatus);
        auto *statusTimer = new QTimer(this);
        statusTimer->setInterval(1000);
        connect(statusTimer, &QTimer::timeout, this, &DataSourceTreeWidget::refreshStatus);
        statusTimer->start();
        refreshStatus();

        connect(m_tree, &QTreeWidget::itemDoubleClicked, this, &DataSourceTreeWidget::onDoubleClicked);
        connect(m_tree, &QTreeWidget::itemClicked, this, &DataSourceTreeWidget::onClicked);
        connect(m_tree, &QTreeWidget::customContextMenuRequested, this, &DataSourceTreeWidget::onContextMenu);

        // 数据在运行期增删，树随数据中枢变化重建；context 用本 widget，销毁自动断连。
        if (auto *service = m_service)
        {
            auto *sources = &service->orchestrator();
            connect(sources, &context::IngestOrchestrator::sourceAdded, this, [this](int) { rebuildTree(); });
            connect(sources, &context::IngestOrchestrator::sourceRemoved, this, [this](int) { rebuildTree(); });
            connect(sources, &context::IngestOrchestrator::sourceChanged, this, [this](int) { rebuildTree(); });
        }
        // 模型增删随模型契约事件重建（对位基准 onModelAdded/onModelRemoved）。
        if (m_models)
        {
            m_modelAddedSub = m_models->onModelAdded()([this](DatasetId) { rebuildTree(); });
            m_modelRemovedSub = m_models->onModelRemoved()([this](DatasetId) { rebuildTree(); });
        }

        rebuildTree();
    }

    // ---- 诊断/测试入口（契约对齐老面板）----
    int sourceNodeCount() const { return m_tree->topLevelItemCount(); }
    int paramRowCount() const { return m_paramCount; }
    int msgRowCount() const { return m_msgCount; }
    int activeChip() const { return m_shownChip; }
    QString chipText(int index) const
    {
        return (index >= 0 && index < 3 && m_chips[index]) ? m_chips[index]->text() : QString();
    }
    QString sourceStateText(int row) const
    {
        QTreeWidgetItem *src = m_tree->topLevelItem(row);
        return src ? src->data(0, Qt::UserRole).toString() : QString();
    }
    void showChip(int chip) { selectChip(chip); }

private:
    // 状态条：live 绿点（会话/包数）+ record 红点（格式/字节数），走命令面读取。
    void refreshStatus()
    {
        if (!m_liveStatus)
            return;
        QString text;
        const QVariantList liveRows = executeCommandValue(kCmdLiveStats).toList();
        if (!liveRows.isEmpty())
        {
            const QVariantMap m = liveRows.first().toMap();
            text += QStringLiteral("<span style=\"color:#2e7d32;font-weight:600\">\u25CF</span> %1 · %2 包")
                        .arg(m.value(QStringLiteral("name"), QStringLiteral("live")).toString().toHtmlEscaped())
                        .arg(m.value(QStringLiteral("packets")).toLongLong());
        }
        const QVariantList recRows = executeCommandValue(kCmdRecordList).toList();
        for (const QVariant &v : recRows)
        {
            const QVariantMap m = v.toMap();
            if (!m.value(QStringLiteral("open")).toBool())
                continue;
            text += QStringLiteral(" <span style=\"color:#d9363e;font-weight:600\">\u25CF</span> %1/%2 %3 KB")
                        .arg(m.value(QStringLiteral("format")).toString().toHtmlEscaped(),
                             m.value(QStringLiteral("backend")).toString().toHtmlEscaped())
                        .arg(double(m.value(QStringLiteral("bytes")).toLongLong()) / 1024.0, 0, 'f', 1);
        }
        if (text.isEmpty())
        {
            m_liveStatus->hide();
            return;
        }
        m_liveStatus->setText(text);
        m_liveStatus->show();
    }

    void rebuildTree()
    {
        const bool blocked = m_tree->blockSignals(true);
        m_tree->clear();
        rebuildChips();

        auto *service = m_service;
        if (!service || !m_models)
        {
            m_tree->blockSignals(blocked);
            updateEmptyState();
            return;
        }
        auto &sources = service->orchestrator();

        int connected = 0;
        for (int sid : sources.sourceIds())
        {
            const DataSourceInfo *ci = sources.sourceInfo(sid);
            if (ci && ci->state != SourceState::Opening && ci->state != SourceState::Error)
                ++connected;
        }
        m_srcCount->setText(QStringLiteral("%1 源 · %2 已连接").arg(sources.sourceCount()).arg(connected));

        for (int sid : sources.sourceIds())
        {
            const DataSourceInfo *info = sources.sourceInfo(sid);
            if (!info)
                continue;

            auto *srcItem = new QTreeWidgetItem(m_tree);
            const QString srcName = info->name.isEmpty() ? QFileInfo(info->origin).fileName() : info->name;
            int chCount = 0;
            for (int dsId : info->datasetIds)
                if (const Dataset *ds = m_models->getModel(dsId))
                    for (int t = 0; t < ds->tableCount(); ++t)
                        if (!isKeyValueTable(ds->table(t)))
                            chCount += ds->table(t)->columns.size();
            const QString srcMeta = QStringLiteral("%1 · %2 通道").arg(stateText(info->state)).arg(chCount);
            srcItem->setText(0, srcName + QLatin1Char('\n') + srcMeta);
            srcItem->setData(0, kRoleSourceId, sid);
            srcItem->setData(0, kRoleNodeKind, QStringLiteral("source"));
            srcItem->setData(0, kRoleSourceActive, sid == m_shownSourceId || m_shownSourceId < 0);
            srcItem->setData(0, kRoleSourceKind,
                             info->kind == SourceKind::Live     ? QStringLiteral("live")
                             : info->kind == SourceKind::Replay ? QStringLiteral("replay")
                             : info->kind == SourceKind::Stream ? QStringLiteral("stream")
                                                                : QStringLiteral("file"));
            srcItem->setData(0, Qt::UserRole, stateText(info->state));
            srcItem->setFirstColumnSpanned(true);

            if (m_shownChip == 0)
                buildFields(srcItem, *info, *m_models);
            else if (m_shownChip == 1)
                buildParams(srcItem, *info, *m_models);
            else
                buildMessages(srcItem, *info, *m_models);

            srcItem->setExpanded(sid == m_shownSourceId || m_shownSourceId < 0);
        }
        m_tree->blockSignals(blocked);
        applyFilter();
        updateEmptyState();
    }

    void buildFields(QTreeWidgetItem *srcItem, const DataSourceInfo &info, const IModelService &models)
    {
        struct FieldTable
        {
            int dsId;
            const Table *table;
        };
        QList<FieldTable> tables;
        for (int dsId : info.datasetIds)
        {
            const Dataset *ds = models.getModel(dsId);
            if (!ds)
                continue;
            for (int t = 0; t < ds->tableCount(); ++t)
            {
                const Table *table = ds->table(t);
                if (table && !isKeyValueTable(table))
                    tables.append({dsId, table});
            }
        }
        const bool flatten = tables.size() == 1;
        for (const FieldTable &ft : tables)
        {
            QTreeWidgetItem *owner = srcItem;
            if (!flatten)
            {
                auto *tItem = new QTreeWidgetItem(srcItem);
                tItem->setText(0, ft.table->name);
                const double span = (ft.table->lastTimeNs - ft.table->firstTimeNs) / 1000000000.0;
                tItem->setText(1, QStringLiteral("%1 行 · %2 s").arg(ft.table->rows).arg(span, 0, 'f', 2));
                tItem->setData(0, kRoleTable, ft.table->name);
                tItem->setData(0, kRoleDatasetId, ft.dsId);
                tItem->setData(0, kRoleNodeKind, QStringLiteral("table"));
                tItem->setToolTip(0, QStringLiteral("数据集 #%1").arg(ft.dsId));
                tItem->setExpanded(true);
                owner = tItem;
            }
            for (const auto &col : ft.table->columns)
            {
                auto *cItem = new QTreeWidgetItem(owner);
                cItem->setText(0, col.name);
                cItem->setText(1, col.unit);
                cItem->setData(0, kRoleColumn, col.name);
                cItem->setData(0, kRoleTable, ft.table->name);
                cItem->setData(0, kRoleDatasetId, ft.dsId);
                cItem->setData(0, kRoleNodeKind, QStringLiteral("column"));
                cItem->setFlags(cItem->flags() | Qt::ItemIsDragEnabled);
                cItem->setToolTip(0, QStringLiteral("拖到画布即可绘制 %1.%2").arg(ft.table->name, col.name));
            }
        }
    }

    void buildParams(QTreeWidgetItem *srcItem, const DataSourceInfo &info, const IModelService &models)
    {
        for (int dsId : info.datasetIds)
        {
            const Dataset *ds = models.getModel(dsId);
            if (!ds)
                continue;
            for (int t = 0; t < ds->tableCount(); ++t)
            {
                const Table *tbl = ds->table(t);
                if (!tbl || !isKeyValueTable(tbl))
                    continue;
                if (!(tbl->name.contains(QStringLiteral("param"), Qt::CaseInsensitive) ||
                      tbl->name.contains(QStringLiteral("fact"), Qt::CaseInsensitive)))
                    continue;
                auto *pItem = new QTreeWidgetItem(srcItem);
                pItem->setText(0, tbl->name);
                pItem->setText(1, QStringLiteral("%1 项").arg(tbl->rows));
                pItem->setData(0, kRoleNodeKind, QStringLiteral("param"));
                pItem->setData(0, kRoleDatasetId, dsId);
                pItem->setData(0, kRoleTable, tbl->name);
                pItem->setFlags(pItem->flags() & ~Qt::ItemIsDragEnabled);

                QStringList textCols;
                for (const auto &tc : tbl->columns)
                    if (tc.type == dataengine::ValueType::Text)
                        textCols << tc.name;
                if (textCols.isEmpty())
                    continue;
                QStringList keys, vals;
                const int nKeys = ds->readTextRows(tbl->name, textCols.first(), 0, qMin(tbl->rows, 200), keys);
                if (textCols.size() > 1)
                    ds->readTextRows(tbl->name, textCols.at(1), 0, qMin(tbl->rows, 200), vals);
                for (int i = 0; i < nKeys; ++i)
                {
                    auto *rItem = new QTreeWidgetItem(pItem);
                    rItem->setText(0, keys.at(i));
                    const QString v = i < vals.size() ? vals.at(i) : QString();
                    rItem->setText(1, v.isEmpty() ? QStringLiteral("—") : v);
                    rItem->setData(0, kRoleNodeKind, QStringLiteral("param-row"));
                    rItem->setData(0, kRoleDatasetId, dsId);
                    rItem->setFlags(rItem->flags() & ~Qt::ItemIsDragEnabled);
                }
                if (tbl->rows > nKeys)
                {
                    auto *more = new QTreeWidgetItem(pItem);
                    more->setText(0, QStringLiteral("…另有 %1 项（展开上限 200）").arg(tbl->rows - nKeys));
                    more->setData(0, kRoleNodeKind, QStringLiteral("param-more"));
                    more->setFlags(more->flags() & ~Qt::ItemIsDragEnabled & ~Qt::ItemIsSelectable);
                }
                pItem->setExpanded(tbl->rows <= 200);
            }
        }
    }

    void buildMessages(QTreeWidgetItem *srcItem, const DataSourceInfo &info, const IModelService &models)
    {
        for (int dsId : info.datasetIds)
        {
            const Dataset *ds = models.getModel(dsId);
            if (!ds)
                continue;
            for (int t = 0; t < ds->tableCount(); ++t)
            {
                const Table *tbl = ds->table(t);
                if (!tbl || tbl->rows <= 0 || isKeyValueTable(tbl))
                    continue;
                auto *mItem = new QTreeWidgetItem(srcItem);
                mItem->setText(0, tbl->name);
                mItem->setText(1, QStringLiteral("%1 字段 · %2 s")
                                      .arg(tbl->columns.size())
                                      .arg(tbl->firstTimeNs / 1000000000.0, 0, 'f', 2));
                mItem->setData(0, kRoleNodeKind, QStringLiteral("msg"));
                mItem->setData(0, kRoleDatasetId, dsId);
                mItem->setFlags(mItem->flags() & ~Qt::ItemIsDragEnabled);
            }
        }
    }

    void rebuildChips()
    {
        int nFields = 0, nParams = 0, nMsgs = 0;
        m_paramCount = 0;
        m_msgCount = 0;
        auto *service = m_service;
        if (service)
        {
            auto &sources = service->orchestrator();
            for (int sid : sources.sourceIds())
            {
                const DataSourceInfo *info = sources.sourceInfo(sid);
                if (!info)
                    continue;
                for (int dsId : info->datasetIds)
                {
                    const Dataset *ds = m_models->getModel(dsId);
                    if (!ds)
                        continue;
                    for (int t = 0; t < ds->tableCount(); ++t)
                    {
                        const Table *tbl = ds->table(t);
                        if (!tbl || tbl->rows <= 0)
                            continue;
                        if (isKeyValueTable(tbl))
                        {
                            if (tbl->name.contains(QStringLiteral("param"), Qt::CaseInsensitive) ||
                                tbl->name.contains(QStringLiteral("fact"), Qt::CaseInsensitive))
                            {
                                nParams += tbl->rows;
                                ++m_paramCount;
                            }
                            else
                            {
                                nMsgs += tbl->rows;
                                ++m_msgCount;
                            }
                        }
                        else
                            nFields += tbl->columns.size();
                    }
                }
            }
        }
        m_chips[0]->setText(QStringLiteral("字段 %1").arg(nFields));
        m_chips[1]->setText(QStringLiteral("参数 %1").arg(nParams));
        m_chips[2]->setText(QStringLiteral("消息 %1").arg(nMsgs));
        for (int i = 0; i < 3; ++i)
            m_chips[i]->setChecked(i == m_shownChip);
    }

    void selectChip(int chip)
    {
        if (chip == m_shownChip)
            return;
        m_shownChip = chip;
        rebuildTree();
    }

    void applyFilter()
    {
        const QString needle = m_filter->text().trimmed();
        const bool empty = needle.isEmpty();
        for (int i = 0; i < m_tree->topLevelItemCount(); ++i)
        {
            QTreeWidgetItem *src = m_tree->topLevelItem(i);
            bool srcHit = false;
            for (int d = 0; d < src->childCount(); ++d)
            {
                QTreeWidgetItem *child = src->child(d);
                const bool tableSelfHit = child->text(0).contains(needle, Qt::CaseInsensitive);
                bool leafHitAny = false;
                for (int c = 0; c < child->childCount(); ++c)
                {
                    QTreeWidgetItem *leaf = child->child(c);
                    const bool hit = empty || leaf->text(0).contains(needle, Qt::CaseInsensitive);
                    leaf->setHidden(!hit);
                    leafHitAny = leafHitAny || hit;
                }
                const bool childHit = empty || tableSelfHit || leafHitAny;
                child->setHidden(!childHit);
                if (!empty && childHit)
                    child->setExpanded(true);
                srcHit = srcHit || childHit;
            }
            const bool nameHit = empty || src->text(0).contains(needle, Qt::CaseInsensitive);
            src->setHidden(!(srcHit || nameHit));
        }
    }

    void updateEmptyState()
    {
        auto *service = m_service;
        const bool hasSource = service && service->orchestrator().sourceCount() > 0;
        m_tree->setVisible(hasSource);
        m_empty->setVisible(!hasSource);
    }

    void onDoubleClicked(QTreeWidgetItem *item, int)
    {
        if (!item)
            return;
        const QVariant dsId = item->data(0, kRoleDatasetId);
        const QVariant table = item->data(0, kRoleTable);
        const QVariant column = item->data(0, kRoleColumn);
        if (!dsId.isValid() || !table.isValid() || !column.isValid())
            return;
        // 双击列 = 激活通道：按 VSCode 契约走命令面（未注册则降级为直接开表）。
        QVariantMap args;
        args.insert(QStringLiteral("dataset"), dsId);
        args.insert(QStringLiteral("table"), table);
        args.insert(QStringLiteral("column"), column);
        if (executeIfRegistered(kCmdActivateChannel, args))
            return;
        executeCommandValue(QStringLiteral("data.table.open"),
                            {{QStringLiteral("id"), dsId.toInt()}, {QStringLiteral("table"), table.toString()}});
    }

    void onClicked(QTreeWidgetItem *item, int col)
    {
        if (!item || col != 0)
            return;
        const QVariant sid = item->data(0, kRoleSourceId);
        if (!sid.isValid())
            return;
        const int sourceId = sid.toInt();
        if (sourceId != m_shownSourceId)
        {
            m_shownSourceId = sourceId;
            rebuildTree();
        }
    }

    void showRecentFilesMenu(const QPoint &globalPos)
    {
        const QStringList files = executeCommandValue(kCmdRecent).toStringList();
        if (files.isEmpty())
        {
            if (m_notify)
                m_notify->info(QStringLiteral("暂无最近文件"), QStringLiteral("data.recent"));
            return;
        }
        std::vector<base::IAction> actions;
        for (const QString &path : files)
        {
            base::IAction a;
            a.label = QFileInfo(path).fileName();
            a.tooltip = path;
            a.run = [this, path]() {
                QVariantMap args;
                args.insert(QStringLiteral("path"), path);
                executeIfRegistered(kCmdLoad, args);
            };
            actions.push_back(std::move(a));
        }
        showContextActions(globalPos, std::move(actions));
    }

    // 对位基准 showContextMenu(delegate)：右键菜单统一走工作台 IContextMenuService。
    // 业务菜单项组装为 base::IAction[]（含 SubmenuAction 子菜单），trigger 直接绑定业务动作；
    // 不再用自造 QMenu::exec + chosen 分派。Delegate 栈对象在模态回路期间有效。
    struct ActionsDelegate final : workbench::IContextMenuDelegate
    {
        QRect anchor;
        std::vector<base::IAction> actions;
        QRect getAnchor() const override { return anchor; }
        std::vector<base::IAction> getActions() const override { return actions; }
    };

    void showContextActions(const QPoint &global, std::vector<base::IAction> actions)
    {
        if (!m_contextMenu)
            return; // headless/未注入服务：无右键交互（对位基准服务缺失即 no-op）
        ActionsDelegate delegate;
        delegate.anchor = QRect(global, QSize(1, 1));
        delegate.actions = std::move(actions);
        m_contextMenu->showContextMenu(delegate);
    }

    void onContextMenu(const QPoint &pos)
    {
        QTreeWidgetItem *item = m_tree->itemAt(pos);
        if (!item)
            return;
        const QPoint global = m_tree->viewport()->mapToGlobal(pos);
        const QString kind = item->data(0, kRoleNodeKind).toString();
        const QVariant sid = item->data(0, kRoleSourceId);

        if (sid.isValid() && kind == QStringLiteral("source"))
        {
            auto *service = m_service;
            const DataSourceInfo *info = service ? service->orchestrator().sourceInfo(sid.toInt()) : nullptr;
            const bool isLive = info && (info->kind == SourceKind::Live || info->kind == SourceKind::Stream);
            const bool paused = info && info->state == SourceState::Paused;

            // 对位基准 IContextMenuDelegate.getActions()：业务菜单项组装为 IAction[]，
            // 三项子菜单（导出全部表/时间对齐/录制）用 SubmenuAction（对位 SubmenuItemAction）。
            std::vector<base::IAction> actions;

            base::IAction reloadAct;
            reloadAct.label = QStringLiteral("重载数据源");
            reloadAct.run = [this, sid]() {
                QVariantMap a;
                a.insert(QStringLiteral("id"), sid.toInt());
                executeIfRegistered(kCmdReload, a);
            };
            actions.push_back(std::move(reloadAct));

            base::IAction renameAct;
            renameAct.label = QStringLiteral("重命名…");
            renameAct.run = [this, sid, info]() {
                QVariantMap a;
                a.insert(QStringLiteral("id"), sid.toInt());
                const QString name =
                    QInputDialog::getText(this, QStringLiteral("重命名数据源"), QStringLiteral("名称:"),
                                          QLineEdit::Normal, info ? info->name : QString());
                if (!name.isEmpty())
                {
                    a.insert(QStringLiteral("name"), name);
                    executeIfRegistered(kCmdRenameSource, a);
                }
            };
            actions.push_back(std::move(renameAct));

            if (isLive)
            {
                base::IAction toggleAct;
                toggleAct.label = paused ? QStringLiteral("继续接收") : QStringLiteral("暂停接收");
                toggleAct.run = [this, sid, paused]() {
                    QVariantMap a;
                    a.insert(QStringLiteral("id"), sid.toInt());
                    executeIfRegistered(paused ? kCmdResumeSource : kCmdPauseSource, a);
                };
                actions.push_back(std::move(toggleAct));
            }

            base::IAction infoAct;
            infoAct.label = QStringLiteral("数据源信息…");
            infoAct.run = [this, sid]() {
                // 1:1 复刻老属性面板 Source provider：完整属性表对话框。
                QVariantMap a;
                a.insert(QStringLiteral("id"), sid.toInt());
                a.insert(QStringLiteral("nodeKind"), QStringLiteral("source"));
                a.insert(QStringLiteral("interactive"), true);
                executeCommandValue(kCmdSourceProperties, a);
            };
            actions.push_back(std::move(infoAct));

            base::IAction exportAct;
            exportAct.label = QStringLiteral("导出数据集 CSV…");
            exportAct.run = [this, info]() {
                if (info && !info->datasetIds.isEmpty())
                {
                    QVariantMap a;
                    a.insert(QStringLiteral("id"), info->datasetIds.first());
                    executeCommandValue(kCmdExportCsv, a);
                }
            };
            actions.push_back(std::move(exportAct));

            // 子菜单「导出全部表」：两形态（xlsx 工作簿 / csv 目录）——对位 SubmenuItemAction。
            {
                auto exportAllTrigger = [this, info](bool xlsx) {
                    if (!info || info->datasetIds.isEmpty())
                        return;
                    QString target;
                    if (m_fileDialogs)
                    {
                        if (xlsx)
                        {
                            dialogs::ISaveDialogOptions options;
                            options.title = QStringLiteral("导出全部表到 Excel");
                            options.filters = QList<dialogs::FileFilter>{
                                {{QStringLiteral("*.xlsx")}, QStringLiteral("Excel 工作簿")}};
                            const std::optional<foundation::URI> picked = m_fileDialogs->showSaveDialog(options);
                            if (picked)
                                target = picked->path();
                            if (!target.isEmpty() && !target.endsWith(QStringLiteral(".xlsx"), Qt::CaseInsensitive))
                                target += QStringLiteral(".xlsx");
                        }
                        else
                        {
                            dialogs::IOpenDialogOptions options;
                            options.title = QStringLiteral("导出全部表");
                            options.canSelectFiles = false;
                            options.canSelectFolders = true;
                            const QList<foundation::URI> picked = m_fileDialogs->showOpenDialog(options);
                            if (!picked.isEmpty())
                                target = picked.first().path();
                        }
                    }
                    if (!target.isEmpty())
                    {
                        QVariantMap a;
                        a.insert(QStringLiteral("datasets"), QVariantList{info->datasetIds.first()});
                        a.insert(QStringLiteral("format"), xlsx ? QStringLiteral("xlsx") : QStringLiteral("csv"));
                        a.insert(QStringLiteral("path"), target);
                        const QVariantMap result = executeCommandValue(kCmdExportSnapshot, a).toMap();
                        if (m_notify)
                        {
                            if (!result.value(QStringLiteral("ok"), false).toBool())
                                m_notify->warn(result.value(QStringLiteral("error")).toString(),
                                               QStringLiteral("data.export"));
                            else
                                m_notify->info(QStringLiteral("%1 张表 · %2 行 → %3")
                                                   .arg(result.value(QStringLiteral("table_count")).toInt())
                                                   .arg(result.value(QStringLiteral("rows")).toLongLong())
                                                   .arg(target),
                                               QStringLiteral("data.export"));
                        }
                    }
                };
                std::vector<base::IAction> exportChildren;
                base::IAction xlsxAct;
                xlsxAct.label = QStringLiteral("Excel 工作簿（.xlsx）…");
                xlsxAct.run = [exportAllTrigger]() { exportAllTrigger(true); };
                exportChildren.push_back(std::move(xlsxAct));
                base::IAction dirAct;
                dirAct.label = QStringLiteral("CSV 目录（每表一个文件）…");
                dirAct.run = [exportAllTrigger]() { exportAllTrigger(false); };
                exportChildren.push_back(std::move(dirAct));
                actions.push_back(base::SubmenuAction(QStringLiteral("submenuitem.exportAll"),
                                                      QStringLiteral("导出全部表"), std::move(exportChildren)));
            }

            base::IAction clearCacheAct;
            clearCacheAct.label = QStringLiteral("清除解析缓存");
            clearCacheAct.run = [this]() { executeIfRegistered(kCmdClearCache); };
            actions.push_back(std::move(clearCacheAct));

            base::IAction activeAct;
            activeAct.label = QStringLiteral("设为活动数据源");
            activeAct.run = [this, sid]() {
                m_shownSourceId = sid.toInt();
                rebuildTree();
            };
            actions.push_back(std::move(activeAct));

            base::IAction settingsAct;
            settingsAct.label = QStringLiteral("数据设置…");
            settingsAct.run = [this]() { executeIfRegistered(kCmdOpenSettings); };
            actions.push_back(std::move(settingsAct));

            // 子菜单「时间对齐」：五模式 1:1（data.time.align → plot.offset.set）。
            {
                auto alignTrigger = [this, sid](const QString &mode) {
                    QVariantMap a;
                    a.insert(QStringLiteral("mode"), mode);
                    a.insert(QStringLiteral("source"), sid.toInt());
                    const QVariantMap r = executeCommandValue(kCmdTimeAlign, a).toMap();
                    if (m_notify && !r.value(QStringLiteral("ok"), false).toBool())
                        m_notify->info(r.value(QStringLiteral("error")).toString(), QStringLiteral("data.timeAlign"));
                };
                struct AlignSpec
                {
                    const char *label;
                    const char *mode;
                };
                static const AlignSpec specs[] = {
                    {"设为时间基准（清零偏移）", "base"}, {"起点对齐到基准", "start"}, {"终点对齐到基准", "end"},
                    {"中点对齐到基准", "center"},         {"重置偏移", "reset"},
                };
                std::vector<base::IAction> alignChildren;
                for (const auto &spec : specs)
                {
                    base::IAction a;
                    a.label = QString::fromUtf8(spec.label);
                    const QString mode = QString::fromUtf8(spec.mode);
                    a.run = [alignTrigger, mode]() { alignTrigger(mode); };
                    alignChildren.push_back(std::move(a));
                }
                actions.push_back(base::SubmenuAction(QStringLiteral("submenuitem.timeAlign"),
                                                      QStringLiteral("时间对齐"), std::move(alignChildren)));
            }

            // 子菜单「录制（sink）」：开始/停止。
            {
                std::vector<base::IAction> recordChildren;
                base::IAction startAct;
                startAct.label = QStringLiteral("开始录制…");
                startAct.run = [this]() { executeIfRegistered(kCmdRecordStart); };
                recordChildren.push_back(std::move(startAct));
                base::IAction stopAct;
                stopAct.label = QStringLiteral("停止全部录制");
                stopAct.run = [this]() { executeIfRegistered(kCmdRecordStop); };
                recordChildren.push_back(std::move(stopAct));
                actions.push_back(base::SubmenuAction(QStringLiteral("submenuitem.record"),
                                                      QStringLiteral("录制（sink）"), std::move(recordChildren)));
            }

            base::IAction removeAct;
            removeAct.label = QStringLiteral("移除数据源");
            removeAct.run = [this, sid]() {
                QVariantMap a;
                a.insert(QStringLiteral("id"), sid.toInt());
                executeIfRegistered(kCmdRemoveSource, a);
            };
            actions.push_back(std::move(removeAct));

            base::IAction removeAllAct;
            removeAllAct.label = QStringLiteral("移除全部数据源");
            removeAllAct.run = [this]() { executeIfRegistered(kCmdRemoveAll); };
            actions.push_back(std::move(removeAllAct));

            showContextActions(global, std::move(actions));
            return;
        }

        if (kind == QStringLiteral("table"))
        {
            std::vector<base::IAction> actions;
            base::IAction viewAct;
            viewAct.label = QStringLiteral("查看数据表格");
            viewAct.run = [this, item]() {
                QVariantMap a;
                a.insert(QStringLiteral("id"), item->data(0, kRoleDatasetId));
                a.insert(QStringLiteral("table"), item->data(0, kRoleTable));
                executeCommandValue(kCmdOpenTable, a);
            };
            actions.push_back(std::move(viewAct));

            base::IAction expandAct;
            expandAct.label = QStringLiteral("展开数据列到画布（≤8 条）");
            expandAct.run = [this, item]() {
                QVariantMap a;
                a.insert(QStringLiteral("dataset"), item->data(0, kRoleDatasetId));
                a.insert(QStringLiteral("table"), item->data(0, kRoleTable));
                const QVariant r = executeCommandValue(kCmdExpandColumns, a);
                if (m_notify && (r.isNull() || !r.toMap().value(QStringLiteral("ok"), true).toBool()))
                    m_notify->info(QStringLiteral("画布未就绪或该表没有可画的数值列。"),
                                   QStringLiteral("data.expandColumns"));
            };
            actions.push_back(std::move(expandAct));

            showContextActions(global, std::move(actions));
            return;
        }

        if (kind == QStringLiteral("column"))
        {
            const int dsId = item->data(0, kRoleDatasetId).toInt();
            const QString table = item->data(0, kRoleTable).toString();
            const QString column = item->data(0, kRoleColumn).toString();

            // 分析命令的公共参数：dataset/table/column，所有派生/过滤/状态共用。
            auto baseArgs = [dsId, table, column] {
                QVariantMap a;
                a.insert(QStringLiteral("dataset"), dsId);
                a.insert(QStringLiteral("table"), table);
                a.insert(QStringLiteral("column"), column);
                return a;
            };

            std::vector<base::IAction> actions;

            base::IAction plotAct;
            plotAct.label = QStringLiteral("画到当前画布");
            plotAct.run = [this, baseArgs]() { executeIfRegistered(kCmdActivateChannel, baseArgs()); };
            actions.push_back(std::move(plotAct));

            base::IAction viewTableAct;
            viewTableAct.label = QStringLiteral("查看数据表格");
            viewTableAct.run = [this, dsId, table]() {
                QVariantMap a;
                a.insert(QStringLiteral("id"), dsId);
                a.insert(QStringLiteral("table"), table);
                executeCommandValue(kCmdOpenTable, a);
            };
            actions.push_back(std::move(viewTableAct));

            // 派生列子菜单：8 个内置配方（对位老面板「添加变换…」）。
            {
                auto deriveTrigger = [this, baseArgs](const DeriveRecipe &r) {
                    QVariantMap a = baseArgs();
                    a.insert(QStringLiteral("filter"), QString::fromUtf8(r.id));
                    QJsonParseError e;
                    const QJsonObject p = QJsonDocument::fromJson(QByteArray(r.params), &e).object();
                    a.insert(QStringLiteral("params"), p);
                    executeCommandValue(kCmdDerive, a);
                };
                std::vector<base::IAction> deriveChildren;
                for (const DeriveRecipe &r : kDeriveRecipes)
                {
                    base::IAction a;
                    a.label = QString::fromUtf8(r.label);
                    a.run = [deriveTrigger, r]() { deriveTrigger(r); };
                    deriveChildren.push_back(std::move(a));
                }
                actions.push_back(base::SubmenuAction(QStringLiteral("submenuitem.derive"), QStringLiteral("派生列"),
                                                      std::move(deriveChildren)));
            }

            base::IAction customDeriveAct;
            customDeriveAct.label = QStringLiteral("添加变换…");
            customDeriveAct.run = [this, baseArgs, table, column]() {
                // 重建老「统一变换编辑器」：minimal 同样是 Qt Widgets，可建对话框。
                QDialog dlg(this);
                dlg.setWindowTitle(QStringLiteral("变换编辑器 · %1.%2").arg(table, column));
                auto *lay = new QFormLayout(&dlg);
                auto *op = new QComboBox(&dlg);
                for (const DeriveRecipe &r : kDeriveRecipes)
                    op->addItem(QString::fromUtf8(r.label), QString::fromUtf8(r.id));
                auto *scale = new QDoubleSpinBox(&dlg);
                scale->setDecimals(4);
                scale->setRange(-1e9, 1e9);
                scale->setValue(1.0);
                auto *offset = new QDoubleSpinBox(&dlg);
                offset->setDecimals(4);
                offset->setRange(-1e9, 1e9);
                auto *window = new QSpinBox(&dlg);
                window->setRange(1, 100000);
                window->setValue(10);
                lay->addRow(QStringLiteral("算子"), op);
                lay->addRow(QStringLiteral("缩放"), scale);
                lay->addRow(QStringLiteral("偏移"), offset);
                lay->addRow(QStringLiteral("窗口"), window);
                auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
                lay->addRow(buttons);
                QObject::connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
                QObject::connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
                if (dlg.exec() != QDialog::Accepted)
                    return;
                const QString filterId = op->currentData().toString();
                QJsonObject params;
                if (filterId == QLatin1String("scale"))
                {
                    params.insert(QStringLiteral("value_scale"), scale->value());
                    params.insert(QStringLiteral("value_offset"), offset->value());
                }
                else if (filterId.startsWith(QLatin1String("moving")))
                    params.insert(QStringLiteral("window"), window->value());
                QVariantMap a = baseArgs();
                a.insert(QStringLiteral("filter"), filterId);
                a.insert(QStringLiteral("params"), params);
                executeCommandValue(kCmdDerive, a);
            };
            actions.push_back(std::move(customDeriveAct));

            base::IAction filterAct;
            filterAct.label = QStringLiteral("过滤…");
            filterAct.run = [this, baseArgs, table, column]() {
                // 重建老「过滤器编辑器」：选算子 + 参数，走同一派生内核（只读叠加）。
                QDialog dlg(this);
                dlg.setWindowTitle(QStringLiteral("过滤器 · %1.%2").arg(table, column));
                auto *lay = new QFormLayout(&dlg);
                auto *op = new QComboBox(&dlg);
                for (const DeriveRecipe &r : kDeriveRecipes)
                    op->addItem(QString::fromUtf8(r.label), QString::fromUtf8(r.id));
                auto *window = new QSpinBox(&dlg);
                window->setRange(1, 100000);
                window->setValue(10);
                lay->addRow(QStringLiteral("过滤器"), op);
                lay->addRow(QStringLiteral("窗口"), window);
                auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
                lay->addRow(buttons);
                QObject::connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
                QObject::connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
                if (dlg.exec() != QDialog::Accepted)
                    return;
                const QString filterId = op->currentData().toString();
                QJsonObject params;
                if (filterId.startsWith(QLatin1String("moving")))
                    params.insert(QStringLiteral("window"), window->value());
                QVariantMap a = baseArgs();
                a.insert(QStringLiteral("filter"), filterId);
                a.insert(QStringLiteral("params"), params);
                a.insert(QStringLiteral("name"), QStringLiteral("%1.%2[filter:%3]").arg(table, column, filterId));
                executeCommandValue(kCmdFilter, a);
            };
            actions.push_back(std::move(filterAct));

            base::IAction stateAct;
            stateAct.label = QStringLiteral("状态视图");
            stateAct.run = [this, baseArgs]() { executeCommandValue(kCmdState, baseArgs()); };
            actions.push_back(std::move(stateAct));

            // 子菜单「已派生通道…」：右键时查询派生列表，构造 SubmenuAction 子项
            // （对位 SubmenuItemAction；本仓子项静态承载，右键时刻即查询时刻）。
            {
                QVariantMap a = baseArgs();
                const QVariantList derived = executeCommandValue(kCmdDeriveList, a).toList();
                std::vector<base::IAction> children;
                for (const QVariant &v : derived)
                {
                    const QVariantMap m = v.toMap();
                    const QString name = m.value(QStringLiteral("name")).toString();
                    base::IAction rm;
                    rm.label = QStringLiteral("%1  (%2 点)").arg(name).arg(m.value(QStringLiteral("points")).toInt());
                    rm.run = [this, baseArgs, name]() {
                        QVariantMap rmArgs = baseArgs();
                        rmArgs.insert(QStringLiteral("name"), name);
                        executeIfRegistered(kCmdDeriveRemove, rmArgs);
                    };
                    children.push_back(std::move(rm));
                }
                if (children.empty())
                {
                    base::IAction none;
                    none.label = QStringLiteral("（暂无派生通道）");
                    children.push_back(std::move(none));
                }
                else
                {
                    base::IAction clearAll;
                    clearAll.label = QStringLiteral("删除本列全部派生");
                    clearAll.run = [this, baseArgs]() {
                        QVariantMap rmArgs = baseArgs();
                        rmArgs.insert(QStringLiteral("name"), QString());
                        executeIfRegistered(kCmdDeriveRemove, rmArgs);
                    };
                    children.push_back(std::move(clearAll));
                }
                actions.push_back(base::SubmenuAction(QStringLiteral("submenuitem.deriveList"),
                                                      QStringLiteral("已派生通道…"), std::move(children)));
            }

            base::IAction propsAct;
            propsAct.label = QStringLiteral("属性…");
            propsAct.run = [this, baseArgs, table, column]() {
                QVariantMap a = baseArgs();
                a.insert(QStringLiteral("nodeKind"), QStringLiteral("column"));
                a.insert(QStringLiteral("column"), column);
                a.insert(QStringLiteral("interactive"), true);
                executeCommandValue(kCmdSourceProperties, a);
            };
            actions.push_back(std::move(propsAct));

            base::IAction overlayAct;
            overlayAct.label = QStringLiteral("叠加全部同名通道…");
            overlayAct.tooltip = QStringLiteral("把其它源的的同名通道叠到当前画布，曲线名带源前缀");
            overlayAct.run = [this, baseArgs]() { executeCommandValue(kCmdOverlaySame, baseArgs()); };
            actions.push_back(std::move(overlayAct));

            base::IAction compareAct;
            compareAct.label = QStringLiteral("对比同名通道…");
            compareAct.tooltip = QStringLiteral("只取两条、双色对比，并给出终点对齐的偏移建议");
            compareAct.run = [this, baseArgs]() {
                const QVariant r = executeCommandValue(kCmdCompareSame, baseArgs());
                if (m_notify && (r.isNull() || !r.toMap().value(QStringLiteral("ok"), true).toBool()))
                    m_notify->info(QStringLiteral("画布未就绪，或没有其它源的同名通道可比。"),
                                   QStringLiteral("data.compareSame"));
            };
            actions.push_back(std::move(compareAct));

            showContextActions(global, std::move(actions));
            return;
        }
    }

    void onSourceRowAction(int sourceId, SourceRowAction action)
    {
        auto *service = m_service;
        const DataSourceInfo *info = service ? service->orchestrator().sourceInfo(sourceId) : nullptr;
        if (action == SourceRowAction::PauseResume)
        {
            if (!info || info->kind != SourceKind::Live)
                return;
            QVariantMap args;
            args.insert(QStringLiteral("id"), sourceId);
            executeIfRegistered(info->state == SourceState::Paused ? kCmdResumeSource : kCmdPauseSource, args);
            return;
        }
        if (action == SourceRowAction::Remove)
        {
            QVariantMap args;
            args.insert(QStringLiteral("id"), sourceId);
            executeIfRegistered(kCmdRemoveSource, args);
        }
        // Config：文件源无独立解析选项，属于重操作；按命令面透出，注册了才生效。
    }

    workbench::IEditorService *m_editors = nullptr;
    ::nextpilot::plotscope::dataengine::IDataEngineService *m_service = nullptr;
    ::nextpilot::plotscope::dataengine::IModelService *m_models = nullptr;
    std::unique_ptr<nextpilot::plotscope::base::IDisposable> m_modelAddedSub;
    std::unique_ptr<nextpilot::plotscope::base::IDisposable> m_modelRemovedSub;
    notification::INotificationService *m_notify = nullptr;
    dialogs::IFileDialogService *m_fileDialogs = nullptr;
    workbench::IContextMenuService *m_contextMenu = nullptr;
    ChannelTreeWidget *m_tree = nullptr;
    QLineEdit *m_filter = nullptr;
    QLabel *m_srcCount = nullptr;
    QLabel *m_liveStatus = nullptr;
    QWidget *m_empty = nullptr;
    QToolButton *m_chips[3] = {nullptr, nullptr, nullptr};
    int m_shownSourceId = -1;
    int m_shownChip = 0;
    int m_paramCount = 0;
    int m_msgCount = 0;
};

} // namespace  // 视图 widget 匿名 namespace 结束

// views 声明需外部链接（供 Contribution 层调用），置于匿名 namespace 外。

nextpilot::plotscope::workbench::IViewContainer activityContainer()
{
    nextpilot::plotscope::workbench::IViewContainer c;
    c.id = QString::fromLatin1(kActivityId);
    c.title = QStringLiteral("数据");
    c.area = QStringLiteral("activitybar");
    c.icon = QStringLiteral("datasource");
    c.order = 1;
    c.panelTypes << QString::fromLatin1(kViewId);
    c.ribbonPage = QStringLiteral("ribbon.page.data");
    return c;
}

nextpilot::plotscope::workbench::IViewContainer sidebarContainer()
{
    nextpilot::plotscope::workbench::IViewContainer c;
    c.id = QString::fromLatin1(kContainerId);
    c.title = QStringLiteral("数据集");
    c.area = QStringLiteral("sidebar");
    c.icon = QStringLiteral("datasource");
    c.order = 1;
    return c;
}

nextpilot::plotscope::workbench::IView datasetTree()
{
    nextpilot::plotscope::workbench::IView v;
    v.id = QString::fromLatin1(kViewId);
    v.name = QStringLiteral("数据集");
    v.container = QString::fromLatin1(kContainerId);
    v.icon = QStringLiteral("datasource");
    v.order = 0;
    return v;
}

nextpilot::plotscope::workbench::IExtensionContributions declaredViews()
{
    nextpilot::plotscope::workbench::IExtensionContributions doc;
    doc.owner = QString::fromLatin1(kOwner);
    doc.viewContainers << activityContainer() << sidebarContainer();
    doc.views << datasetTree();
    return doc;
}

QWidget *createDataSourceTree(workbench::IEditorService *editors,
                              ::nextpilot::plotscope::dataengine::IDataEngineService *service,
                              ::nextpilot::plotscope::dataengine::IModelService *models,
                              notification::INotificationService *notify, dialogs::IFileDialogService *fileDialogs,
                              workbench::IContextMenuService *contextMenu, QWidget *parent)
{
    return new DataSourceTreeWidget(editors, service, models, notify, fileDialogs, contextMenu, parent);
}

} // namespace nextpilot::plotscope::contrib::data
