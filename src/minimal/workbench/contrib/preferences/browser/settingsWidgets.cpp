// 内置 Settings editor（控件 + provider）。
// provider 是工作台内置 owner core.settings 的编辑器实现，经 registerEditorProvider
// 注册（无第二注册面）；控件只依赖 IConfigurationService（职责边界：owner 不读写配置文件，
// 持久化归壳的 ConfigurationService）。

#include "workbench/contrib/preferences/browser/settingsWidgets.h"

#include "platform/configuration/common/configurationRegistry.h" // parseScope / storageLayerFor
#include "platform/configuration/common/preferencesValidation.h" // PreferenceValidator（A 校验）

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPlainTextEdit>
#include <QTreeWidget>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

namespace nextpilot::plotscope::workbench::settings {

namespace {
using nextpilot::plotscope::workbench::IConfigurationPropertySchema;
namespace wb = nextpilot::plotscope::workbench;

// 人类可读名：对位 VSCode setting-item label 的 "组: 可读名" 格式（如 "Editor: Font Size"）。
// 组名取 category（本仓"外观"/"启动与恢复"，对位 VSCode 的 Editor/Files），
// 可读名取 description；无 category 时退回 description，无 description 退回 key。
QString displayNameOf(const IConfigurationPropertySchema &prop)
{
    const QString name = prop.description.isEmpty() ? prop.key : prop.description;
    return prop.category.isEmpty() ? name : prop.category + QStringLiteral(": ") + name;
}
// 行标题：VSCode 的已修改标记是标题左侧竖线（CSS .is-configured .setting-item-modified-indicator），
// 由行容器的样式承载，不再往标题文字里塞 "●"。
QString rowTitle(const QString &name, bool) { return name; }
// 已修改行的左侧竖线（对位 VSCode .setting-item-contents.is-configured 的左边框）。
void applyRowModifiedStyle(QWidget *row, bool modified)
{
    row->setObjectName(QStringLiteral("psSettingRow")); // 必须在 stylesheet 之前
    row->setStyleSheet(modified ? QStringLiteral("QWidget#psSettingRow{border-left:2px solid palette(highlight);"
                                                 "padding-left:6px;}")
                                : QString());
}
// VSCode 行工具栏 CSS：.setting-toolbar-container .codicon{opacity:0}，hover/focus 行才 opacity:1。
// Qt stylesheet 无 opacity 动画，用事件过滤器在 Enter/Leave 时显隐齿轮按钮等价实现。
class RowHoverFilter : public QObject
{
public:
    explicit RowHoverFilter(QToolButton *gear, QObject *parent = nullptr) : QObject(parent), m_gear(gear) {}
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() == QEvent::Enter)
            m_gear->setVisible(true);
        else if (event->type() == QEvent::Leave)
            m_gear->setVisible(false);
        return QObject::eventFilter(watched, event);
    }

private:
    QToolButton *m_gear = nullptr;
};

// VSCode setting-item-overrides「已在其他位置修改」：当前作用域之外还有别的层显式设过值。
// 只统计 user/workspace/document 三层里 set 的个数 > 1。
bool hasOverrideElsewhere(IConfigurationService *svc, const QString &key, ConfigurationTarget current)
{
    if (!svc)
        return false;
    const auto ins = svc->inspect(key);
    const int layers = (ins.user.set ? 1 : 0) + (ins.workspace.set ? 1 : 0) + (ins.document.set ? 1 : 0);
    if (layers <= 1)
        return false;
    const bool currentSet = current == ConfigurationTarget::Workspace ? ins.workspace.set : ins.user.set;
    return !currentSet || layers > 1;
}
} // namespace

// ================= SettingsEditorWidget =================

SettingsEditorWidget::ParsedQuery SettingsEditorWidget::parseSearchQuery(const QString &raw)
{
    // 委托纯逻辑层（settingsSearchQuery.h）：逐字对位 VSCode parseQuery 五前缀正则 +
    // 引号包裹 + 逗号分隔 + @modified。UI 与逻辑共用同一实现，逻辑层可 headless 单测。
    return parseSettingsQuery(raw);
}

SettingsEditorWidget::SettingsEditorWidget(wb::IConfigurationService &svc, QWidget *parent)
    : QWidget(parent), m_svc(&svc)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);

    // ---- 顶部搜索框（对位 VSCode .settings-header > .search-container）----
    // 搜索框右侧内嵌：filter 漏斗下拉 + 打开 JSON 图标按钮 + 结果计数徽章。
    // 具体形态逐项对位 1.148.0：
    //   · clearInputAction → QLineEdit 自带 clear button；
    //   · filterAction（preferencesFilterIcon / settingsSearchMenu.ts）→ 漏斗 QToolButton，
    //     菜单项 Modified / Setting ID / Tag 点选后往搜索框追加 @modified/@id:/@tag:；
    //   · Open Settings (JSON)（preferencesOpenSettingsIcon / goToFile）→ 图标按钮；
    //   · countElement（.settings-count-widget，"N Settings Found"，空时隐藏）→ 徽章 QLabel。
    auto *top = new QHBoxLayout;
    m_search = new QLineEdit(this);
    m_search->setPlaceholderText(QStringLiteral("搜索设置（键名 / 描述 / @modified / @id: / @tag:）"));
    m_search->setClearButtonEnabled(true);
    top->addWidget(m_search, 1);

    auto *filterBtn = new QToolButton(this);
    filterBtn->setObjectName(QStringLiteral("settings.filterButton"));
    filterBtn->setText(QStringLiteral("⚑")); // 漏斗/过滤标记，图标字体缺席时的可见字形
    filterBtn->setToolTip(QStringLiteral("筛选设置（Filter Settings）"));
    filterBtn->setPopupMode(QToolButton::InstantPopup);
    auto *filterMenu = new QMenu(filterBtn);
    auto *modifiedAction = filterMenu->addAction(QStringLiteral("Modified"));
    modifiedAction->setCheckable(true);
    modifiedAction->setToolTip(QStringLiteral("添加或移除 Modified 过滤"));
    connect(modifiedAction, &QAction::toggled, this, [this](bool on) {
        m_modifiedOnly = on;
        rebuild();
    });
    connect(filterMenu->addAction(QStringLiteral("Setting ID…")), &QAction::triggered, this, [this]() {
        m_search->setText(m_search->text() + QStringLiteral(" @id:"));
        m_search->setFocus();
    });
    connect(filterMenu->addAction(QStringLiteral("Tag…")), &QAction::triggered, this, [this]() {
        m_search->setText(m_search->text() + QStringLiteral(" @tag:"));
        m_search->setFocus();
    });
    filterBtn->setMenu(filterMenu);
    top->addWidget(filterBtn);

    m_viewToggle = new QPushButton(this);
    m_viewToggle->setObjectName(QStringLiteral("settings.openJsonButton"));
    // 对位 VSCode preferencesOpenSettingsIcon = Codicon.goToFile（文件 + 箭头形态）。
    m_viewToggle->setIcon(QIcon(QStringLiteral(":/icons/open.svg")));
    m_viewToggle->setToolTip(QStringLiteral("打开设置 JSON（Open Settings (JSON)）"));
    m_viewToggle->setCheckable(true);
    top->addWidget(m_viewToggle);

    m_countLabel = new QLabel(this); // countElement：N Settings Found，空时隐藏
    m_countLabel->setObjectName(QStringLiteral("settings.countBadge"));
    top->addWidget(m_countLabel);
    root->addLayout(top);

    // 顶栏第二行：User / 工作区 分段 tab（对位 VSCode SettingsTargetsWidget）。
    // VSCode 用 ActionBar 渲染两个 .settings-tab action，选中态由 checked 承载。
    // 选中的是"改动写到哪一层"——与 VSCode 一致的真实语义，非空壳按钮。
    auto *targetBar = new QHBoxLayout;
    targetBar->setContentsMargins(0, 0, 0, 0);
    targetBar->setSpacing(0);
    m_userTab = new QPushButton(QStringLiteral("用户"), this);
    m_workspaceTab = new QPushButton(QStringLiteral("工作区"), this);
    m_userTab->setObjectName(QStringLiteral("settings.targetUser"));
    m_workspaceTab->setObjectName(QStringLiteral("settings.targetWorkspace"));
    for (QPushButton *tab : {m_userTab, m_workspaceTab})
    {
        tab->setCheckable(true);
        tab->setFlat(true);
        tab->setStyleSheet(QStringLiteral(
            "QPushButton{border:0;border-bottom:2px solid transparent;padding:4px 10px;color:palette(mid);}"
            "QPushButton:checked{border-bottom:2px solid palette(highlight);color:palette(windowText);}"));
    }
    m_userTab->setChecked(true); // VSCode 默认 ConfigurationTarget.USER_LOCAL
    connect(m_userTab, &QPushButton::clicked, this, [this]() { setSettingsTarget(wb::ConfigurationTarget::User); });
    connect(m_workspaceTab, &QPushButton::clicked, this,
            [this]() { setSettingsTarget(wb::ConfigurationTarget::Workspace); });
    targetBar->addWidget(m_userTab);
    targetBar->addWidget(m_workspaceTab);
    targetBar->addStretch(1);
    root->addLayout(targetBar);

    // ---- 中部：左分层目录 + 右内容（属性表 / JSON 视图）----
    // 对位 VSCode 的 TOCTree：全部 → 配置组 → category 子节点。每个节点在 UserRole
    // 里带自身覆盖的 key 集合，选中即按集合过滤；新增组/分类自动分层，无需改控件。
    auto *body = new QHBoxLayout;
    m_toc = new QTreeWidget(this);
    m_toc->setMaximumWidth(200);
    m_toc->setHeaderHidden(true);
    m_toc->setIndentation(14);
    buildToc();
    body->addWidget(m_toc);

    m_jsonView = new QPlainTextEdit(this);
    m_jsonView->setReadOnly(true);
    m_jsonView->setVisible(false);
    body->addWidget(m_jsonView, 1);

    m_scroll = new QScrollArea(this);
    m_scroll->setWidgetResizable(true);
    auto *formHost = new QWidget(m_scroll);
    m_scroll->setWidget(formHost);
    body->addWidget(m_scroll, 1);

    // 无结果提示（对位 VSCode noResultsMessage + Clear Filters）：过滤后零行时显示。
    m_noResults = new QWidget(this);
    auto *noResLay = new QVBoxLayout(m_noResults);
    noResLay->setAlignment(Qt::AlignCenter);
    auto *noResLabel = new QLabel(QStringLiteral("未找到设置"), m_noResults);
    noResLabel->setAlignment(Qt::AlignCenter);
    auto *clearFiltersBtn = new QPushButton(QStringLiteral("清除过滤器"), m_noResults);
    clearFiltersBtn->setToolTip(QStringLiteral("清除搜索与全部过滤条件"));
    connect(clearFiltersBtn, &QPushButton::clicked, this, [this]() { clearFilters(); });
    noResLay->addWidget(noResLabel);
    noResLay->addWidget(clearFiltersBtn);
    m_noResults->setVisible(false);
    body->addWidget(m_noResults, 1);
    root->addLayout(body);

    // 信号接线（PIMPL 无关，直接 lambda）。
    connect(m_search, &QLineEdit::textChanged, this, [this](const QString &) { rebuild(); });
    connect(m_toc, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem *, QTreeWidgetItem *) { rebuild(); });
    connect(m_viewToggle, &QPushButton::toggled, this, [this](bool on) { setJsonView(on); });

    rebuild();
    rebuildJson();

    // W53-E：订阅配置变更（含 settings.json 外部保存后的全量重载），刷新生效值。
    m_configChangeSub = m_svc->onDidChangeConfiguration([this](const ConfigurationChangeEvent &) { refresh(); });
}

SettingsEditorWidget::~SettingsEditorWidget() = default;

void SettingsEditorWidget::buildToc()
{
    m_toc->clear();
    // 根节点「全部」：UserRole 留空字符串列表 = 不过滤。
    auto *all = new QTreeWidgetItem(m_toc, QStringList(QStringLiteral("全部")));
    all->setData(0, Qt::UserRole, QStringList());
    m_toc->setCurrentItem(all);

    for (const auto &cfg : m_svc->configurations())
    {
        QStringList groupKeys;
        for (const auto &prop : cfg.properties)
            groupKeys.append(prop.key);
        const QString groupTitle = cfg.title.isEmpty() ? cfg.id : cfg.title;
        auto *group = new QTreeWidgetItem(m_toc, QStringList(groupTitle));
        group->setData(0, Qt::UserRole, groupKeys);

        // 组内按 property.category 建子节点（对位 VSCode tocData.children 的细分）。
        // 未声明 category 的属性归到「常规」子节点，保证组内每一项都能被树节点精确选中。
        QHash<QString, QStringList> byCategory;
        for (const auto &prop : cfg.properties)
        {
            const QString cat = prop.category.isEmpty() ? QStringLiteral("常规") : prop.category;
            byCategory[cat].append(prop.key);
        }
        for (auto it = byCategory.constBegin(); it != byCategory.constEnd(); ++it)
        {
            auto *child = new QTreeWidgetItem(group, QStringList(it.key()));
            child->setData(0, Qt::UserRole, it.value());
        }
        group->setExpanded(true);
    }
}

void SettingsEditorWidget::setSearch(const QString &text)
{
    m_search->setText(text); // 触发 textChanged → rebuild
}

void SettingsEditorWidget::setModifiedFilter(bool on)
{
    if (m_modifiedOnly == on)
        return;
    m_modifiedOnly = on;
    // 同步 filter 下拉里的 Modified 勾态（对位 @modified toggle）。
    if (auto *filterBtn = findChild<QToolButton *>(QStringLiteral("settings.filterButton")))
        if (QMenu *menu = filterBtn->menu())
            if (!menu->actions().isEmpty())
                menu->actions().first()->setChecked(on); // 第 0 项 = Modified
    rebuild();
}

void SettingsEditorWidget::setJsonView(bool on)
{
    m_jsonMode = on;
    m_jsonView->setVisible(on);
    m_scroll->setVisible(!on);
    if (on && m_noResults)
        m_noResults->setVisible(false); // JSON 模式不显示空态提示
    if (m_viewToggle->isChecked() != on)
    {
        const QSignalBlocker block(m_viewToggle);
        m_viewToggle->setChecked(on);
    }
    if (on)
        rebuildJson();
    else
        rebuild(); // 回到属性表时按当前过滤重算无结果提示
}

QString SettingsEditorWidget::jsonText() const { return m_jsonView->toPlainText(); }

QString SettingsEditorWidget::resultCountText() const { return m_countLabel ? m_countLabel->text() : QString(); }

void SettingsEditorWidget::clearFilters()
{
    // 清搜索 + Modified + 目录 + 聚焦，最后统一重建一次（对位 VSCode Clear Filters）。
    const QSignalBlocker blockSearch(m_search);
    const QSignalBlocker blockToc(m_toc);
    m_search->clear();
    m_modifiedOnly = false;
    if (auto *filterBtn = findChild<QToolButton *>(QStringLiteral("settings.filterButton")))
        if (QMenu *menu = filterBtn->menu())
            if (!menu->actions().isEmpty())
                menu->actions().first()->setChecked(false);
    if (m_toc->topLevelItemCount() > 0)
        m_toc->setCurrentItem(m_toc->topLevelItem(0));
    m_focusCategory.clear();
    m_focusKeys.clear();
    m_focusDiagnostic.clear();
    rebuild();
}

bool SettingsEditorWidget::hasNoResults() const { return m_totalSettingCount > 0 && visibleSettingCount() == 0; }

bool SettingsEditorWidget::isTocVisibleForTest() const { return m_toc && !m_toc->isHidden(); }

SettingsEditorWidget::ValidationStateForTest SettingsEditorWidget::validationStateForTest(const QString &key) const
{
    ValidationStateForTest out;
    for (const Row &r : m_rows)
    {
        if (r.key != key || !r.widget)
            continue;
        // 错误标签是 validationError objectName；invalid 标志在输入控件 property("invalid")。
        if (auto *err = r.widget->findChild<QLabel *>(QStringLiteral("settings.validationError")))
            out.message = err->text();
        const auto edits = r.widget->findChildren<QWidget *>();
        for (QWidget *w : edits)
            if (w->property("invalid").toBool())
            {
                out.invalid = true;
                break;
            }
        break;
    }
    return out;
}

int SettingsEditorWidget::visibleSettingCount() const
{
    int n = 0;
    // 用 isHidden（显式隐藏位）：控件可能未 show，isVisible 会把全部行算成不可见。
    for (const Row &r : m_rows)
        if (r.widget && !r.widget->isHidden())
            ++n;
    return n;
}

void SettingsEditorWidget::setSettingValue(const QString &key, const QJsonValue &value)
{
    // 写入当前选中的作用域（对位 VSCode SettingsTargetsWidget.settingsTarget）。
    m_svc->updateValue(key, value, m_target);
    // 只就地刷新该行的标记与来源层：控件写回发生在自己的信号回调里，
    // 此时整表重建会 delete sender，Qt 明令禁止。行外的 refresh() 才走全量重建。
    for (Row &row : m_rows)
    {
        if (row.key != key)
            continue;
        row.modifiedMarked = isModified(key);
        row.keyLabel->setText(rowTitle(row.displayName, row.modifiedMarked));
        row.sourceLabel->setText(firstSetLayer(key));
        applyRowModifiedStyle(row.widget, row.modifiedMarked);
        break;
    }
    if (m_jsonMode)
        rebuildJson();
}

void SettingsEditorWidget::setSettingsTarget(ConfigurationTarget target)
{
    // 对位 VSCode SettingsTargetsWidget：切换写入层后整表重建——
    // 控件值取自 effective（合并后），来源层标记随 target 变化需重算。
    if (target != ConfigurationTarget::User && target != ConfigurationTarget::Workspace)
        return;
    m_target = target;
    if (m_userTab)
        m_userTab->setChecked(target == ConfigurationTarget::User);
    if (m_workspaceTab)
        m_workspaceTab->setChecked(target == ConfigurationTarget::Workspace);
    refresh();
}

QString SettingsEditorWidget::layerHintOf(const QString &key) const { return firstSetLayer(key); }

void SettingsEditorWidget::refresh()
{
    rebuild();
    if (m_jsonMode)
        rebuildJson();
}

void SettingsEditorWidget::resetFiltersWithoutRebuild()
{
    const QSignalBlocker blockSearch(m_search);
    const QSignalBlocker blockToc(m_toc);
    m_search->clear();
    if (m_toc->topLevelItemCount() > 0)
        m_toc->setCurrentItem(m_toc->topLevelItem(0)); // 「全部」根节点
}

bool SettingsEditorWidget::focusSection(const QString &section)
{
    const QString group = section.trimmed();
    if (group.isEmpty())
    {
        m_focusCategory.clear();
        m_focusKeys.clear();
        m_focusDiagnostic.clear();
        rebuild();
        return false;
    }

    // section 是 IConfigurationNode.id（基准 TOC anchorId），
    // 不是 category 显示标题——按 id 精确匹配 spec，命中后聚焦该组（用其属性 category 过滤行）。
    bool hit = false;
    QString matchedCategory;
    QString matchedTitle;
    QStringList matchedKeys;
    for (const auto &cfg : m_svc->configurations())
    {
        if (cfg.id.compare(group, Qt::CaseInsensitive) != 0)
            continue;
        hit = true;
        matchedTitle = cfg.title.isEmpty() ? cfg.id : cfg.title;
        // 该组属性的 category（设置目录分组标题）即过滤键；无 category 时按 key 集合过滤。
        for (const auto &prop : cfg.properties)
        {
            matchedKeys.append(prop.key);
            if (matchedCategory.isEmpty() && !prop.category.isEmpty())
                matchedCategory = prop.category;
        }
        break;
    }

    if (hit)
    {
        m_focusCategory = matchedCategory;
        m_focusKeys = matchedKeys;
        // 聚焦时清掉搜索框，避免旧的 key 子串把分组内的项也滤掉；目录回「全部」。
        // 两个控件都会触发 rebuild，屏蔽信号后只保留末尾一次全量重建。
        resetFiltersWithoutRebuild();
        m_focusDiagnostic = QStringLiteral("已聚焦分组：%1").arg(matchedTitle);
    }
    else
    {
        // 无命中：退回全屏列表，并给出诊断——绝不静默吞掉 section。
        m_focusCategory.clear();
        m_focusKeys.clear();
        resetFiltersWithoutRebuild();
        m_focusDiagnostic = QStringLiteral("未找到设置分组「%1」，已显示全部").arg(group);
    }
    rebuild();
    return hit;
}

bool SettingsEditorWidget::isModified(const QString &key) const
{
    const auto ins = m_svc->inspect(key);
    if (!ins.declared)
        return false;
    // E9：用基准 7 值 scope 的落盘层判断——落到 app 层的（application/machine/
    // application-machine）只看 user；落到 ws/doc 的才是任一层显式设置过。
    using namespace nextpilot::plotscope::configuration;
    if (storageLayerFor(parseScope(ins.scope)) == ConfigurationStorageLayer::App)
        return ins.user.set;
    return ins.user.set || ins.workspace.set || ins.document.set;
}

bool SettingsEditorWidget::isExplicitlySet(const QString &key) const
{
    // 与 isModified 同一语义（任一层显式设值）；H 用它决定控件填生效值还是默认值占位。
    return isModified(key);
}

QString SettingsEditorWidget::firstSetLayer(const QString &key) const
{
    const auto ins = m_svc->inspect(key);
    using namespace nextpilot::plotscope::configuration;
    if (storageLayerFor(parseScope(ins.scope)) != ConfigurationStorageLayer::App)
    {
        if (ins.document.set)
            return QStringLiteral("document");
        if (ins.workspace.set)
            return QStringLiteral("workspace");
    }
    if (ins.user.set)
        return QStringLiteral("user");
    return QStringLiteral("默认");
}

namespace {

// 对位 settingsTreeModels.ts matchesAnyId：精确命中或以 '.' 通配结尾的前缀命中。
// 基准是精确匹配（非子串），本仓逐字对位。
bool idFilterMatches(const QStringList &filters, const QString &key)
{
    if (filters.isEmpty())
        return true;
    if (filters.contains(key))
        return true;
    for (const QString &filter : filters)
        if (filter.endsWith(QLatin1Char('*')) && key.startsWith(filter.chopped(1)))
            return true;
    return false;
}

// 自由文本按整词子串匹配（对位 settingMatches 的 escapeRegExp + '*'→'.*'，本仓用 contains 承载）。
bool anyContains(const QStringList &fields, const QString &needle)
{
    for (const QString &f : fields)
        if (f.contains(needle, Qt::CaseInsensitive))
            return true;
    return false;
}

} // namespace

QWidget *SettingsEditorWidget::wrapWithValidation(const IConfigurationPropertySchema &prop, QWidget *ctl, QWidget *row)
{
    // 对位 VSCode settingsTree.ts renderValidations：仅 string/number 需要值校验（bool/enum
    // 由控件自身约束）。用容器把控件与行内错误标签竖排；错误标签初始隐藏。
    const bool needValidation = prop.type == QLatin1String("string") || prop.type == QLatin1String("number");
    if (!needValidation)
        return ctl;

    auto *host = new QWidget(row);
    auto *lay = new QVBoxLayout(host);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(2);
    lay->addWidget(ctl);

    auto *errLabel = new QLabel(host);
    errLabel->setObjectName(QStringLiteral("settings.validationError"));
    errLabel->setStyleSheet(QStringLiteral("color: #f14c4c; font-size: 11px;"));
    errLabel->setWordWrap(true);
    errLabel->setVisible(false);
    lay->addWidget(errLabel);

    const nextpilot::plotscope::configuration::PreferenceValidator validator(prop);
    // 对位 invalid-input 语义：property("invalid") 驱动红框 QSS。
    ctl->setStyleSheet(QStringLiteral("[invalid=\"true\"]{border:1px solid #f14c4c;}"));
    auto apply = [ctl, errLabel, validator](const QJsonValue &value) {
        const QString err = validator.validate(value);
        ctl->setProperty("invalid", err.isEmpty() ? false : true);
        ctl->style()->unpolish(ctl);
        ctl->style()->polish(ctl);
        errLabel->setText(err);
        errLabel->setVisible(!err.isEmpty());
    };

    if (auto *edit = qobject_cast<QLineEdit *>(ctl))
    {
        connect(edit, &QLineEdit::textEdited, this, [apply](const QString &v) { apply(QJsonValue(v)); });
        // 代码写入的初值（可能越界/不合 pattern）也要显示错误，而非静默。
        apply(QJsonValue(edit->text()));
    }
    else if (auto *spin = qobject_cast<QDoubleSpinBox *>(ctl))
    {
        // QDoubleSpinBox 的 min/max 会钳制用户输入：此处校验的是当前生效值，
        // 覆盖"代码写入超范围值"路径（基准要求显示错误、不静默钳制）。
        apply(QJsonValue(spin->value()));
    }
    return host;
}

bool SettingsEditorWidget::matchesFilter(const IConfigurationPropertySchema &prop, const ParsedQuery &query) const
{
    // 对位 VSCode：搜索生效时 TOC/分组选择不再与搜索叠加取交集（settingsEditor2.ts:2263
    // hideTocForSearch 语义）。无搜索时才按目录树 / focus 节点过滤。
    if (!m_searchActive)
    {
        if (QTreeWidgetItem *sel = m_toc->currentItem())
        {
            const QStringList keys = sel->data(0, Qt::UserRole).toStringList();
            if (!keys.isEmpty() && !keys.contains(prop.key))
                return false;
        }
        if (!m_focusKeys.isEmpty())
        {
            if (!m_focusKeys.contains(prop.key))
                return false;
        }
        else if (!m_focusCategory.isEmpty() && prop.category != m_focusCategory)
            return false;
    }

    // @id: 精确 / 通配（对位 matchesAnyId）。
    if (!idFilterMatches(query.idFilters, prop.key))
        return false;

    // @tag: → category（本仓无独立 tags 声明面，category 即 tag 位，issue §④-B）。
    // 逐 tag 独立匹配：任一 tag 命中即可（对位基准 .some）。
    if (!query.tags.isEmpty())
    {
        bool hit = false;
        for (const QString &tag : query.tags)
            if (prop.category.contains(tag, Qt::CaseInsensitive))
            {
                hit = true;
                break;
            }
        if (!hit)
            return false;
    }

    // @ext: → owner 扩展 id（无扩展 id 时按 owner 名，issue §④-B）；本仓 owner title 承载。
    if (!query.extensionFilters.isEmpty())
    {
        const QString owner = m_ownerTitleByKey.value(prop.key);
        bool hit = false;
        for (const QString &ext : query.extensionFilters)
            if (!owner.isEmpty() && owner.contains(ext, Qt::CaseInsensitive))
            {
                hit = true;
                break;
            }
        if (!hit)
            return false;
    }

    // @feature: → key 前缀 feature.（本仓无 feature 声明面，issue §④-B）；无命中即空集。
    if (!query.featureFilters.isEmpty())
    {
        bool hit = false;
        for (const QString &feat : query.featureFilters)
            if (prop.key.startsWith(QStringLiteral("feature.") + feat, Qt::CaseInsensitive))
            {
                hit = true;
                break;
            }
        if (!hit)
            return false;
    }

    // @lang: → languageId。设置项非文件，本仓以 key 中的语言 id 子串承载（如 editor.*.python），
    // 无对应语言设置即空集——如实按 key 匹配，不静默忽略前缀。
    if (!query.languageFilter.isEmpty() && !prop.key.contains(query.languageFilter, Qt::CaseInsensitive))
        return false;

    // @modified 只看改过的项。
    if (query.modified && !m_modifiedByKey.value(prop.key, false))
        return false;

    // 自由文本：扩展匹配面（D）—— key / category / description / markdownDescription /
    // enumValues / enumDescriptions / owner title；布尔语义 true/false + on/off。
    if (!query.query.isEmpty())
    {
        QStringList hay = {prop.key, prop.category, prop.description, prop.markdownDescription};
        hay.append(prop.enumValues);
        hay.append(prop.enumDescriptions);
        hay.append(m_ownerTitleByKey.value(prop.key));
        if (prop.type == QLatin1String("boolean"))
            hay.append({QStringLiteral("true"), QStringLiteral("false"), QStringLiteral("on"), QStringLiteral("off")});
        if (!anyContains(hay, query.query))
            return false;
    }

    // Modified 过滤（filter 下拉的 Modified 项，与 @modified 语法叠加取交集）。
    if (m_modifiedOnly && !m_modifiedByKey.value(prop.key, false))
        return false;
    return true;
}

void SettingsEditorWidget::rebuild()
{
    if (m_rebuilding)
        return;
    m_rebuilding = true;
    // 整表重建用 takeWidget 一次性换掉宿主：旧宿主连同全部行控件一起 deleteLater。
    // 先断开旧行到本控件的信号，避免 deleteLater 前仍有排队回调打到新表。
    if (auto *oldHost = m_scroll->takeWidget())
    {
        const auto children = oldHost->findChildren<QObject *>();
        for (QObject *child : children)
            QObject::disconnect(child, nullptr, this, nullptr);
        oldHost->deleteLater();
    }
    auto *formHost = new QWidget;
    m_scroll->setWidget(formHost);
    auto *form = new QFormLayout(formHost);
    form->setContentsMargins(4, 4, 4, 4);
    m_rows.clear();

    // 属性按 category 分组渲染（§4.1：category = 设置目录分组标题）：
    // 同一 category 的行连续显示，切换 category 时插入一条分组标题；
    // 无 category 的属性散排在最后（保持声明序）。标题行不进 m_rows（不计可见行数）。
    struct Entry
    {
        IConfigurationPropertySchema prop;
    };
    const auto configs = m_svc->configurations();
    const ParsedQuery query = parseSearchQuery(m_search->text()); // 一次解析，逐行复用
    // 搜索是否生效（自由文本或任一前缀）：对位 settingsEditor2.ts hideTocForSearch。
    const bool hasSearch = !query.query.isEmpty() || !query.idFilters.isEmpty() || !query.tags.isEmpty() ||
                           !query.extensionFilters.isEmpty() || !query.featureFilters.isEmpty() ||
                           !query.languageFilter.isEmpty() || query.modified;
    m_searchActive = hasSearch;
    // 读 TOC 行为配置（对位 SEARCH_TOC_BEHAVIOR_KEY，默认 hide）。
    const QJsonValue tocCfg = m_svc->getValue(QStringLiteral("workbench.settings.settingsSearchTocBehavior"));
    m_tocBehavior = tocCfg.isString() ? tocCfg.toString() : QStringLiteral("hide");
    // hide：搜索时隐藏 TOC；filter：保留 TOC（节点裁剪由 buildToc 的搜索态承载）。
    m_toc->setVisible(!(hasSearch && m_tocBehavior == QLatin1String("hide")));
    m_ownerTitleByKey.clear();
    m_modifiedByKey.clear();
    QList<Entry> entries;
    for (const auto &cfg : configs)
    {
        for (const auto &prop : cfg.properties)
        {
            entries.append(Entry{prop});
            m_ownerTitleByKey.insert(prop.key, cfg.title);
            m_modifiedByKey.insert(prop.key, isModified(prop.key));
        }
    }
    m_totalSettingCount = entries.size();
    std::stable_sort(entries.begin(), entries.end(), [](const Entry &a, const Entry &b) {
        if (a.prop.category.isEmpty() != b.prop.category.isEmpty())
            return !a.prop.category.isEmpty(); // 非空 category 在前，空 category 散排在最后
        return a.prop.category < b.prop.category;
    });

    QString currentCategory;
    QLabel *currentHeader = nullptr; // 分组标题随组内行显隐（搜索过滤后组空则藏标题）
    for (const auto &entry : entries)
    {
        const auto &prop = entry.prop;
        if (!prop.category.isEmpty() && prop.category != currentCategory)
        {
            currentCategory = prop.category;
            currentHeader = new QLabel(prop.category, formHost);
            // VSCode 分组标题（.settings-group-title）：大字号加粗，作为该类的视觉锚点。
            currentHeader->setStyleSheet(QStringLiteral("font-size: 18px; font-weight: 700; padding: 10px 0 6px 0;"));
            currentHeader->setHidden(true); // 等组内首个可见行点亮
            form->addRow(currentHeader);
        }
        {
            const bool visible = matchesFilter(prop, query);
            auto *row = new QWidget(formHost);
            applyRowModifiedStyle(row, m_modifiedByKey.value(prop.key, false)); // VSCode 已修改左侧竖线
            auto *lay = new QHBoxLayout(row);
            lay->setContentsMargins(0, 0, 0, 0);

            // 左列：对位 VSCode 的 setting-item —— 人类可读标题 + key 副标题 + 描述句。
            // 三者竖排在标题容器里，控件/来源/工具按钮仍在右侧同行。
            const QString displayName = displayNameOf(prop);
            auto *titleBox = new QWidget(row);
            auto *titleLay = new QVBoxLayout(titleBox);
            titleLay->setContentsMargins(0, 0, 0, 0);
            titleLay->setSpacing(0);

            auto *keyLabel = new QLabel(rowTitle(displayName, m_modifiedByKey.value(prop.key, false)), titleBox);
            keyLabel->setStyleSheet(QStringLiteral("font-weight: bold;"));
            titleLay->addWidget(keyLabel);

            // VSCode setting-item-overrides：当前作用域之外还有别处设过值时，标题后附"（已在其他位置修改）"。
            if (hasOverrideElsewhere(m_svc, prop.key, m_target))
            {
                auto *overrideLabel = new QLabel(QStringLiteral("（已在其他位置修改）"), titleBox);
                overrideLabel->setStyleSheet(QStringLiteral("color: palette(mid); font-size: 11px;"));
                titleLay->addWidget(overrideLabel);
            }

            auto *idLabel = new QLabel(prop.key, titleBox);
            idLabel->setStyleSheet(QStringLiteral("color: palette(mid);"));
            idLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
            titleLay->addWidget(idLabel);

            // 描述句：markdownDescription 优先，否则 description；标题已用 description 时改用 key 作标题的
            // 场合才复用 description 作描述，避免标题与描述显示同一句。
            const QString desc = displayName != prop.key ? prop.markdownDescription : prop.description;
            if (!desc.isEmpty())
            {
                auto *descLabel = new QLabel(desc, titleBox);
                descLabel->setStyleSheet(QStringLiteral("color: palette(mid);"));
                descLabel->setWordWrap(true);
                titleLay->addWidget(descLabel);
            }
            lay->addWidget(titleBox, 0);

            // 控件按元数据生成（§5）。
            const QJsonValue cur = m_svc->getValue(prop.key);
            QWidget *ctl = nullptr;
            if (prop.type == QLatin1String("boolean"))
            {
                auto *cb = new QCheckBox(row);
                cb->setChecked(cur.toBool());
                connect(cb, &QCheckBox::toggled, this,
                        [this, key = prop.key](bool v) { setSettingValue(key, QJsonValue(v)); });
                ctl = cb;
            }
            else if (!prop.enumValues.isEmpty())
            {
                auto *box = new QComboBox(row);
                for (int i = 0; i < prop.enumValues.size(); ++i)
                {
                    const QString desc =
                        i < prop.enumDescriptions.size() ? prop.enumDescriptions.at(i) : prop.enumValues.at(i);
                    box->addItem(desc, prop.enumValues.at(i));
                }
                const int idx = box->findData(cur.toString());
                if (idx >= 0)
                    box->setCurrentIndex(idx);
                else
                {
                    // 生效值不在声明枚举里时不能静默落到第一项：把它作为临时项显示，
                    // 让 UI 与实际生效值保持一致。
                    box->addItem(cur.toString(), cur.toString());
                    box->setCurrentIndex(box->count() - 1);
                }
                connect(box, &QComboBox::currentIndexChanged, this, [this, key = prop.key, box](int) {
                    setSettingValue(key, QJsonValue(box->currentData().toString()));
                });
                ctl = box;
            }
            else if (prop.type == QLatin1String("number"))
            {
                auto *spin = new QDoubleSpinBox(row);
                if (prop.hasMinimum)
                    spin->setMinimum(prop.minimum);
                if (prop.hasMaximum)
                    spin->setMaximum(prop.maximum);
                spin->setValue(cur.toDouble());
                connect(spin, &QDoubleSpinBox::valueChanged, this,
                        [this, key = prop.key](double v) { setSettingValue(key, QJsonValue(v)); });
                ctl = spin;
            }
            else if (prop.editPresentation == QLatin1String("multiline"))
            {
                auto *multi = new QPlainTextEdit(row);
                multi->setPlainText(cur.toString());
                multi->setMaximumHeight(72);
                connect(multi, &QPlainTextEdit::textChanged, this,
                        [this, key = prop.key, multi] { setSettingValue(key, QJsonValue(multi->toPlainText())); });
                ctl = multi;
            }
            else // string（含缺省类型）→ 输入框
            {
                auto *edit = new QLineEdit(row);
                edit->setObjectName(QStringLiteral("settings.rowEdit"));
                // H 默认值表达：未显式设置时把 defaultValue 作为占位灰显，text 留空；
                // 用户一旦输入才成为显式值（对位 settingsTree.ts defaultValue 渲染）。
                const bool explicitlySet = isExplicitlySet(prop.key);
                if (!explicitlySet && !prop.defaultValue.isUndefined() && !prop.defaultValue.isNull())
                    edit->setPlaceholderText(prop.defaultValue.toString());
                else
                    edit->setText(cur.toString());
                connect(edit, &QLineEdit::textChanged, this,
                        [this, key = prop.key](const QString &v) { setSettingValue(key, QJsonValue(v)); });
                ctl = edit;
            }
            // A 值校验：string/number 包一层（控件 + 行内错误文案），对位 renderValidations。
            lay->addWidget(wrapWithValidation(prop, ctl, row), 1);

            // 层级提示（来源层，轻提示；VSCode 在行尾用 modified 标记承载，本仓保留来源层文字）。
            auto *src = new QLabel(firstSetLayer(prop.key), row);
            lay->addWidget(src);

            // 行工具栏（严格对位 VSCode settingsTree.ts 的 settingActions + More Actions 菜单）：
            // 一个齿轮按钮（settingsMoreActionIcon = Codicon.gear），点击弹菜单，顺序与基准一致：
            //   Reset Setting ───────── Copy Setting ID / as JSON / as URL
            // 不把这四个动作平铺成按钮（那是自造形态，VSCode 全部收在这个 ... 菜单里）。
            auto *gear = new QToolButton(row);
            gear->setObjectName(QStringLiteral("settings.moreActions"));
            gear->setIcon(QIcon(QStringLiteral(":/icons/settings.svg")));
            gear->setToolTip(QStringLiteral("更多操作（More Actions…）"));
            gear->setPopupMode(QToolButton::InstantPopup);
            auto *gearMenu = new QMenu(gear);

            // Reset Setting（基准 settingActions 第 0 项）。
            auto *resetAction = gearMenu->addAction(QStringLiteral("重置设置"));
            resetAction->setToolTip(QStringLiteral("恢复 %1 的默认值（Reset Setting）").arg(prop.key));
            connect(resetAction, &QAction::triggered, this, [this, key = prop.key]() {
                m_svc->updateValue(key, QJsonValue::Undefined);
                // 只更新该行；Modified 过滤下已回默认的行直接隐藏。
                for (Row &row : m_rows)
                {
                    if (row.key != key)
                        continue;
                    row.modifiedMarked = m_modifiedByKey.value(key, isModified(key));
                    row.keyLabel->setText(rowTitle(row.displayName, row.modifiedMarked));
                    row.sourceLabel->setText(firstSetLayer(key));
                    applyRowModifiedStyle(row.widget, row.modifiedMarked);
                    if (m_modifiedOnly)
                        row.widget->setVisible(false);
                    break;
                }
                if (m_jsonMode)
                    rebuildJson();
            });
            gearMenu->addSeparator(); // 对位基准 Reset 与 Copy* 之间的 Separator

            // Copy Setting ID：复制 key 原文。
            auto *copyIdAction = gearMenu->addAction(QStringLiteral("复制设置 ID"));
            copyIdAction->setToolTip(QStringLiteral("复制 %1 的键名（Copy Setting ID）").arg(prop.key));
            connect(copyIdAction, &QAction::triggered, this,
                    [key = prop.key]() { QApplication::clipboard()->setText(key); });

            // Copy Setting as JSON：VSCode 格式为 `"key": <value JSON>`。
            auto *copyJsonAction = gearMenu->addAction(QStringLiteral("将设置复制为 JSON"));
            copyJsonAction->setToolTip(QStringLiteral("复制 %1 的 JSON 值（Copy Setting as JSON）").arg(prop.key));
            connect(copyJsonAction, &QAction::triggered, this, [this, key = prop.key]() {
                QJsonObject one;
                one.insert(key, m_svc->getValue(key));
                QString json = QString::fromUtf8(QJsonDocument(one).toJson(QJsonDocument::Compact));
                if (json.size() >= 2 && json.startsWith(QLatin1Char('{')) && json.endsWith(QLatin1Char('}')))
                    json = json.mid(1, json.size() - 2).trimmed();
                QApplication::clipboard()->setText(json);
            });

            // Copy Setting as URL：VSCode 格式为 `<product>://settings/<key>`。
            auto *copyUrlAction = gearMenu->addAction(QStringLiteral("将设置复制为 URL"));
            copyUrlAction->setToolTip(QStringLiteral("复制 %1 的设置链接（Copy Setting as URL）").arg(prop.key));
            connect(copyUrlAction, &QAction::triggered, this, [key = prop.key]() {
                QApplication::clipboard()->setText(QStringLiteral("plotscope://settings/%1").arg(key));
            });

            gear->setMenu(gearMenu);
            gear->setVisible(false); // VSCode 默认 opacity:0，hover 行时才显
            row->installEventFilter(new RowHoverFilter(gear, row));
            lay->addWidget(gear);

            form->addRow(row);
            m_rows.append(Row{prop.key, displayName, row, src, keyLabel, m_modifiedByKey.value(prop.key, false)});
            row->setVisible(visible);
            if (visible && currentHeader)
                currentHeader->setHidden(false);
        }
    }
    // 结果计数徽章（对位 VSCode countElement / CSS :empty visibility:hidden）：
    // 过滤后可见行数；无可显示项时置空并隐藏，而非平铺一个"0 项设置"标签。
    const int visibleCount = visibleSettingCount();
    m_countLabel->setText(visibleCount > 0 ? QStringLiteral("%1 项设置").arg(visibleCount) : QString());
    m_countLabel->setVisible(visibleCount > 0);
    // 无结果提示（对位 VSCode noResultsMessage）：仅在属性表模式、有声明但零匹配时显示。
    m_noResults->setVisible(!m_jsonMode && m_totalSettingCount > 0 && visibleCount == 0);
    m_rebuilding = false;
}

void SettingsEditorWidget::rebuildJson()
{
    QJsonObject obj;
    for (const auto &cfg : m_svc->configurations())
        for (const auto &prop : cfg.properties)
            obj.insert(prop.key, m_svc->getValue(prop.key));
    m_jsonView->setPlainText(QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Indented)));
}
} // namespace nextpilot::plotscope::workbench::settings
