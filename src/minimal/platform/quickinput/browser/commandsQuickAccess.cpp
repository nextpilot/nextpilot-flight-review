#include "platform/quickinput/browser/commandsQuickAccess.h"
#include "base/common/fuzzyScorer.h"
#include "base/common/lifecycle.h"
#include "platform/quickinput/common/quickAccess.h"

#include <QApplication>
#include <QDebug>
#include <QEvent>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>

#include <algorithm>

namespace nextpilot::plotscope::workbench {

namespace {
constexpr int kIdRole = Qt::UserRole;
constexpr const char *kPaletteStyle = R"(
QWidget#commandPalette {
    background: palette(window);
    border: 1px solid palette(mid);
}
QLabel#commandPalette.title {
    color: palette(text);
    font-size: 12px;
    font-weight: bold;
    padding: 2px 4px;
}
QLineEdit#commandPalette.input {
    border: 1px solid palette(mid);
    border-radius: 3px;
    padding: 5px 7px;
    background: palette(base);
    color: palette(text);
    font-size: 13px;
}
QTreeWidget#commandPalette.list {
    border: 0;
    background: palette(base);
    color: palette(text);
    font-size: 12px;
    outline: 0;
}
QTreeWidget#commandPalette.list::item {
    padding: 4px 2px;
}
QTreeWidget#commandPalette.list::item:selected {
    background: palette(highlight);
    color: palette(highlighted-text);
}
)";

struct ScoredItem
{
    int score = -1;
    int order = 0;
    CommandPalette::Item item;
};
} // namespace

CommandPalette::CommandPalette(QWidget *parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("commandPalette"));
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet(QString::fromLatin1(kPaletteStyle));
    setFocusPolicy(Qt::StrongFocus);
    hide();

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 6, 8, 8);
    layout->setSpacing(5);

    m_titleLabel = new QLabel(QStringLiteral("命令面板"), this);
    m_titleLabel->setObjectName(QStringLiteral("commandPalette.title"));
    layout->addWidget(m_titleLabel);

    m_input = new QLineEdit(this);
    m_input->setObjectName(QStringLiteral("commandPalette.input"));
    m_input->setPlaceholderText(QStringLiteral("输入命令名或关键字…"));
    m_input->installEventFilter(this);
    layout->addWidget(m_input);

    m_list = new QTreeWidget(this);
    m_list->setObjectName(QStringLiteral("commandPalette.list"));
    m_list->setColumnCount(3);
    // 对位基准 quick pick：列表只有条目行，没有表头行（表头会把首项顶成「表格第一行」，
    // 与其余条目看起来不是同一套格式）。三列仍保留：命令 / 快捷键 / 说明。
    m_list->setHeaderHidden(true);
    m_list->setRootIsDecorated(false);
    m_list->setAlternatingRowColors(false);
    m_list->setUniformRowHeights(true);
    m_list->setSelectionMode(QAbstractItemView::SingleSelection);
    m_list->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_list->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_list->header()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_list->installEventFilter(this);
    layout->addWidget(m_list, 1);

    connect(m_input, &QLineEdit::textChanged, this, [this]() { rebuild(); });
    connect(m_list, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem *, int) { activateCurrent(); });

    if (parent)
        parent->installEventFilter(this);
}

void CommandPalette::setActivationHandler(std::function<void(const QString &)> handler)
{
    m_activationHandler = std::move(handler);
}

IQuickAccessProvider *CommandPalette::providerForPrefix(const QString &prefix) const
{
    // 对位基准 quickAccess.ts:212 Extensions.Quickaccess：provider 只登记在 QuickAccessRegistry，
    // 面板不另持注册表；首次命中时按 descriptor.ctor 建立实例并缓存复用。
    const IQuickAccessProviderDescriptor *descriptor = QuickAccessRegistry::instance().getQuickAccessProvider(prefix);
    if (!descriptor || !descriptor->ctor)
        return nullptr;
    const auto cached = m_providers.constFind(descriptor->prefix);
    if (cached != m_providers.constEnd())
        return cached.value();
    IQuickAccessProvider *provider = descriptor->ctor().release();
    m_providers.insert(descriptor->prefix, provider);
    return provider;
}

QString CommandPalette::modeForPrefix(const QString &prefix) const
{
    if (prefix.isEmpty())
        return QStringLiteral("quick");
    if (prefix == QStringLiteral(">"))
        return QStringLiteral("commands");
    // 已注册前缀按语义归模式；未注册前缀按 default 处理。
    if (!providerForPrefix(prefix))
        return QStringLiteral("quick");
    if (prefix == QStringLiteral(":"))
        return QStringLiteral("goto");
    if (prefix == QStringLiteral("@"))
        return QStringLiteral("symbols");
    // '#' 工作区符号（SymbolsQuickAccessProvider.PREFIX）：与 '@' 同为符号选择模式。
    if (prefix == QStringLiteral("#"))
        return QStringLiteral("symbols");
    if (prefix == QStringLiteral("%"))
        return QStringLiteral("files");
    return QStringLiteral("quick");
}

QString CommandPalette::detectPrefix(const QString &text, QString *providerQuery) const
{
    // 取输入首字符，命中已注册的非空前缀则切模式；否则回退 default。
    if (!text.isEmpty())
    {
        const QString first = text.left(1);
        if (providerForPrefix(first))
        {
            if (providerQuery)
                *providerQuery = text.mid(1);
            return first;
        }
    }
    if (providerQuery)
        *providerQuery = text;
    return QString();
}

void CommandPalette::openWithPrefix(const QString &prefix, const QString &title)
{
    m_mode = modeForPrefix(prefix);
    if (m_titleLabel)
        m_titleLabel->setText(
            title.isEmpty() ? (prefix == QStringLiteral(">") ? QStringLiteral("命令面板") : QStringLiteral("快速切换"))
                            : title);

    IQuickAccessProvider *provider = providerForPrefix(prefix);
    if (m_input)
    {
        m_input->setPlaceholderText(provider ? provider->placeholder() : QStringLiteral("输入命令名或关键字…"));
        m_input->blockSignals(true);
        m_input->setText(prefix); // 预填前缀；default 模式前缀为空即清空输入
        m_input->blockSignals(false);
    }
    rebuild();

    const QRect area = parentWidget() ? parentWidget()->rect() : QRect(0, 0, 1200, 800);
    const int width = qMin(760, qMax(420, area.width() - 120));
    const int height = qMin(430, qMax(260, area.height() - 160));
    setGeometry(area.x() + (area.width() - width) / 2, area.y() + 68, width, height);
    show();
    raise();
    if (m_input)
        m_input->setFocus();
}

void CommandPalette::closePalette()
{
    hide();
    if (parentWidget())
        parentWidget()->setFocus();
}

QString CommandPalette::query() const
{
    // 返回输入框原始文本（含模式前缀），与旧契约一致：">打开设置"。
    return m_input ? m_input->text() : QString();
}

void CommandPalette::setQuery(const QString &query)
{
    if (!m_input)
        return;
    // 保留当前模式前缀：用户靠改写前缀切模式，setQuery 只改搜索词。
    QString providerQuery;
    const QString prefix = detectPrefix(m_input->text(), &providerQuery);
    m_input->setText(prefix + query);
}

QStringList CommandPalette::visibleIds() const
{
    QStringList out;
    if (!m_list)
        return out;
    for (int i = 0; i < m_list->topLevelItemCount(); ++i)
        out << m_list->topLevelItem(i)->data(0, kIdRole).toString();
    return out;
}

int CommandPalette::visibleCount() const { return m_list ? m_list->topLevelItemCount() : 0; }

bool CommandPalette::activateCurrent()
{
    if (!m_list)
        return false;
    QTreeWidgetItem *item = m_list->currentItem();
    if (!item)
        return false;
    const QString id = item->data(0, kIdRole).toString();
    for (const Item &candidate : m_items)
    {
        if (candidate.id != id)
            continue;
        if (!candidate.reason.isEmpty())
            return false; // 灰显项不执行，保留面板展示原因
        activateItem(candidate);
        return true;
    }
    return false;
}

void CommandPalette::rebuild()
{
    if (!m_list || !m_input)
        return;
    m_list->clear();

    QString providerQuery;
    const QString prefix = detectPrefix(m_input->text(), &providerQuery);
    m_mode = modeForPrefix(prefix);

    IQuickAccessProvider *provider = providerForPrefix(prefix);
    QList<Item> candidates = provider ? provider->provide(providerQuery) : m_items;

    QList<ScoredItem> scored;
    scored.reserve(candidates.size());
    for (int i = 0; i < candidates.size(); ++i)
    {
        const int score = itemScore(candidates.at(i), providerQuery);
        if (score < 0 && !candidates.at(i).alwaysShow)
            continue;
        ScoredItem entry;
        entry.score = score;
        entry.order = i;
        entry.item = candidates.at(i);
        scored.append(entry);
    }

    // 分数降序 → 同分看 MRU → 再保持原序；灰显项（reason 非空）统一置后。
    std::stable_sort(scored.begin(), scored.end(), [this](const ScoredItem &a, const ScoredItem &b) {
        const bool aDisabled = !a.item.reason.isEmpty();
        const bool bDisabled = !b.item.reason.isEmpty();
        if (aDisabled != bDisabled)
            return !aDisabled;
        if (a.score != b.score)
            return a.score > b.score;
        const int ai = m_mru.indexOf(a.item.id);
        const int bi = m_mru.indexOf(b.item.id);
        if (ai >= 0 && bi >= 0 && ai != bi)
            return ai < bi;
        if (ai >= 0 && bi < 0)
            return true;
        if (ai < 0 && bi >= 0)
            return false;
        return a.order < b.order;
    });

    m_items.clear();
    m_items.reserve(scored.size());
    for (const ScoredItem &entry : scored)
    {
        const Item &item = entry.item;
        m_items.append(item);
        // 类别前缀对位基准 commandsQuickAccess.ts getGlobalCommandPicks()：
        //   label = category ? localize('commandWithCategory', "{0}: {1}", category, label) : label;
        // 全行同一分隔符（冒号）：面板是唯一拼接点，任何一条命令都不许自带前缀，
        // 否则会出现「首选项：打开设置」与「视图 · 命令面板」两种格式并存。
        QString title = item.title;
        if (!item.category.isEmpty())
            title = QStringLiteral("%1: %2").arg(item.category, item.title);
        auto *row = new QTreeWidgetItem(m_list, {title, item.shortcut, item.reason});
        row->setData(0, kIdRole, item.id);
        if (!item.reason.isEmpty())
        {
            const QBrush grey = palette().brush(QPalette::Disabled, QPalette::Text);
            row->setForeground(0, grey);
            row->setForeground(1, grey);
            row->setForeground(2, grey);
            row->setToolTip(0, item.reason);
        }
    }

    if (m_list->topLevelItemCount() > 0)
        m_list->setCurrentItem(m_list->topLevelItem(0));
}

int CommandPalette::itemScore(const Item &item, const QString &query) const
{
    const QString q = query.trimmed();
    if (q.isEmpty())
        return 0;
    // 标题/分类/关键字拼接串打一次分；id 单独打一次，取较高值（对位 VSCode label 与 id 分别匹配）。
    const QString haystack = QStringLiteral("%1 %2 %3 %4").arg(item.title, item.id, item.category, item.keywords);
    // 对位基准 scoreFuzzy(target, query, queryLower, allowNonContiguousMatches)：
    // queryLower 由调用方预计算传入；命令面板沿用子序列跳字匹配（allowNonContiguousMatches=true）。
    const QString qLower = q.toLower();
    const int joined = base::scoreFuzzy(haystack, q, qLower, true);
    const int byId = base::scoreFuzzy(item.id, q, qLower, true);
    return qMax(joined, byId);
}

void CommandPalette::activateItem(const Item &item)
{
    if (item.action)
        item.action();
    m_mru.removeAll(item.id);
    m_mru.prepend(item.id);
    if (m_mru.size() > 24)
        m_mru = m_mru.mid(0, 24);
    if (m_activationHandler)
        m_activationHandler(item.id);
    closePalette();
}

bool CommandPalette::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_input && event->type() == QEvent::KeyPress)
    {
        auto *key = static_cast<QKeyEvent *>(event);
        if (key->key() == Qt::Key_Down || key->key() == Qt::Key_Up)
        {
            m_list->setFocus();
            const int count = m_list->topLevelItemCount();
            if (count <= 0)
                return true;
            int row = m_list->currentIndex().row();
            if (row < 0)
                row = key->key() == Qt::Key_Down ? -1 : count;
            row = key->key() == Qt::Key_Down ? qMin(row + 1, count - 1) : qMax(row - 1, 0);
            m_list->setCurrentItem(m_list->topLevelItem(row));
            return true;
        }
        if (key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter)
        {
            activateCurrent();
            return true;
        }
        if (key->key() == Qt::Key_Escape)
        {
            closePalette();
            return true;
        }
    }

    if (watched == m_list && event->type() == QEvent::KeyPress)
    {
        auto *key = static_cast<QKeyEvent *>(event);
        if (key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter)
        {
            activateCurrent();
            return true;
        }
        if (key->key() == Qt::Key_Escape)
        {
            closePalette();
            return true;
        }
    }

    if (watched == parentWidget() && event->type() == QEvent::MouseButtonPress && isVisible())
    {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (!geometry().contains(mouse->pos()))
            closePalette();
    }

    return QWidget::eventFilter(watched, event);
}

bool CommandPalette::event(QEvent *event)
{
    if (event->type() == QEvent::WindowDeactivate)
        closePalette();
    return QWidget::event(event);
}

// ---- QuickAccessRegistry（对位基准 quickAccess.ts:242）----

QuickAccessRegistry &QuickAccessRegistry::instance()
{
    static QuickAccessRegistry self;
    return self;
}

std::unique_ptr<IDisposable>
QuickAccessRegistry::registerQuickAccessProvider(const IQuickAccessProviderDescriptor &provider)
{
    if (provider.prefix.isEmpty())
    {
        m_defaultProvider = provider;
        m_hasDefault = true;
    }
    else
    {
        m_providers.push_back(provider);
        // 对位基准：前缀长的优先（'ext install' 胜过 'ext'）。
        std::stable_sort(m_providers.begin(), m_providers.end(),
                         [](const IQuickAccessProviderDescriptor &a, const IQuickAccessProviderDescriptor &b) {
                             return a.prefix.size() > b.prefix.size();
                         });
    }
    const QString prefix = provider.prefix;
    return nextpilot::plotscope::base::toDisposable([this, prefix]() {
        if (prefix.isEmpty())
        {
            m_defaultProvider = {};
            m_hasDefault = false;
        }
        else
        {
            // registry 是进程级：多个宿主可登记同前缀，撤销只收回本次登记的那一条（栈顶匹配）。
            for (int i = m_providers.size() - 1; i >= 0; --i)
                if (m_providers[i].prefix == prefix)
                {
                    m_providers.removeAt(i);
                    break;
                }
        }
    });
}

QList<IQuickAccessProviderDescriptor> QuickAccessRegistry::getQuickAccessProviders()
{
    QList<IQuickAccessProviderDescriptor> result;
    for (const auto &provider : m_providers)
        if (!provider.when || provider.when())
            result.push_back(provider);
    if (m_hasDefault && (!m_defaultProvider.when || m_defaultProvider.when()))
        result.push_front(m_defaultProvider);
    return result;
}

const IQuickAccessProviderDescriptor *QuickAccessRegistry::getQuickAccessProvider(const QString &prefix)
{
    if (!prefix.isEmpty())
        for (const auto &provider : m_providers)
            if (prefix.startsWith(provider.prefix) && (!provider.when || provider.when()))
                return &provider;
    return m_hasDefault ? &m_defaultProvider : nullptr;
}

void QuickAccessRegistry::clear()
{
    m_providers.clear();
    m_defaultProvider = {};
    m_hasDefault = false;
}

} // namespace nextpilot::plotscope::workbench
