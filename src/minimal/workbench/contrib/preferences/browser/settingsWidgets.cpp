// 内置 Settings editor（控件 + provider）。
// provider 是工作台内置 owner core.settings 的编辑器实现，经 registerEditorProvider
// 注册（无第二注册面）；控件只依赖 IConfigurationService（职责边界：owner 不读写配置文件，
// 持久化归壳的 ConfigurationService）。

#include "workbench/contrib/preferences/browser/settingsWidgets.h"

#include "platform/configuration/common/configurationRegistry.h"         // parseScope / storageLayerFor
#include "workbench/services/preferences/common/preferencesValidation.h" // PreferenceValidator（A 校验）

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

// 显示名由账本层 settingsTreeModels.h 的 displayNameForRow 统一生成（对位 VSCode
// setting-item label 的 "组: 可读名"），此处不再重复定义。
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
    const int layers = (ins.userLayer.set ? 1 : 0) + (ins.workspaceLayer.set ? 1 : 0) + (ins.documentLayer.set ? 1 : 0);
    if (layers <= 1)
        return false;
    const bool currentSet = current == ConfigurationTarget::Workspace ? ins.workspaceLayer.set : ins.userLayer.set;
    return !currentSet || layers > 1;
}
} // namespace

// ================= SettingsEditorWidget =================

SettingsEditorWidget::ParsedQuery SettingsEditorWidget::parseSearchQuery(const QString &raw)
{
    // 委托 settingsTreeModels.h 的 parseSettingsQuery：逐字对位 VSCode parseQuery 五前缀正则 +
    // 引号包裹 + 逗号分隔 + @modified。UI 与逻辑共用同一实现，逻辑层可 headless 单测。
    return parseSettingsQuery(raw);
}

SettingsEditorWidget::SettingsEditorWidget(std::shared_ptr<Settings2EditorModel> model, QWidget *parent)
    : QWidget(parent), m_editorModel(std::move(model)), m_svc(&m_editorModel->configurationService())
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

    // 顶栏第二行：User / 工作区分段 tab（对位 VSCode SettingsTargetsWidget）。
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

    // 对位基准 SettingsEditor2：订阅 model.onDidChangeGroups → 分组数据变化时重建。
    m_groupsChangedSub = m_editorModel->onDidChangeGroups([this]() { refresh(); });
    // 订阅配置变更（含 settings.json 外部保存后的全量重载），刷新生效值。
    m_configChangeSub = m_svc->onDidChangeConfiguration([this](const IConfigurationChangeEvent &) { refresh(); });
}

SettingsEditorWidget::SettingsEditorWidget(wb::IConfigurationService &svc, QWidget *parent)
    : SettingsEditorWidget(std::make_shared<Settings2EditorModel>(svc), parent)
{
}

SettingsEditorWidget::~SettingsEditorWidget()
{
    // IDisposable 须显式 dispose()：unique_ptr 析构不会调用订阅的 dispose，
    // 否则 widget 销毁后配置变更回调仍引用 this（悬挂）。
    if (m_groupsChangedSub)
        m_groupsChangedSub->dispose();
    if (m_configChangeSub)
        m_configChangeSub->dispose();
}

void SettingsEditorWidget::buildToc()
{
    m_toc->clear();
    // 根节点「全部」：UserRole 留空字符串列表 = 不过滤。
    auto *all = new QTreeWidgetItem(m_toc, QStringList(QStringLiteral("全部")));
    all->setData(0, Qt::UserRole, QStringList());
    m_toc->setCurrentItem(all);

    for (const auto &cfg : m_editorModel->settingsGroups())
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

QString SettingsEditorWidget::searchText() const { return m_search ? m_search->text() : QString(); }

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
    // F：行数来自账本（过滤后可见的 Setting 行），不再数 QWidget——
    // 行控件实例数随可见行变化，但计数语义与是否实例化解耦；GroupHeader 不计入。
    return m_model.visibleSettingCount();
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
        if (row.keyLabel)
            row.keyLabel->setText(rowTitle(row.displayName, row.modifiedMarked));
        if (row.sourceLabel)
            row.sourceLabel->setText(firstSetLayer(key));
        if (row.widget)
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
    for (const auto &cfg : m_editorModel->settingsGroups())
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
    // 用基准 7 值 scope 的落盘层判断——落到 app 层的（application/machine/
    // application-machine）只看 user；落到 ws/doc 的才是任一层显式设置过。
    using namespace nextpilot::plotscope::configuration;
    if (storageLayerFor(parseScope(ins.scope)) == ConfigurationStorageLayer::App)
        return ins.userLayer.set;
    return ins.userLayer.set || ins.workspaceLayer.set || ins.documentLayer.set;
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
        if (ins.documentLayer.set)
            return QStringLiteral("document");
        if (ins.workspaceLayer.set)
            return QStringLiteral("workspace");
    }
    if (ins.userLayer.set)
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

QWidget *SettingsEditorWidget::wrapWithValidation(const IConfigurationPropertySchema &prop, QWidget *ctl, QWidget *row,
                                                  std::function<void()> *refreshOut)
{
    // 对位 VSCode settingsTree.ts renderValidations：仅 string/number 需要值校验（bool/enum
    // 由控件自身约束）。用容器把控件与行内错误标签竖排；错误标签初始隐藏。
    const bool needValidation = prop.type == QLatin1String("string") || prop.type == QLatin1String("number");
    if (!needValidation)
    {
        if (refreshOut)
            *refreshOut = []() {};
        return ctl;
    }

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

    const nextpilot::plotscope::workbench::PreferenceValidator validator(prop);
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
    // 暴露"用控件当前值重新校验"的闭包，供行复用后刷新（滚动/搜索复用同一控件）。
    if (refreshOut)
    {
        if (auto *edit = qobject_cast<QLineEdit *>(ctl))
            *refreshOut = [edit, apply]() { apply(QJsonValue(edit->text())); };
        else if (auto *spin = qobject_cast<QDoubleSpinBox *>(ctl))
            *refreshOut = [spin, apply]() { apply(QJsonValue(spin->value())); };
        else
            *refreshOut = []() {};
    }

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

    // @tag: → category（本仓无独立 tags 声明面，category 即 tag 位）。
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

    // @ext: → owner 扩展 id（无扩展 id 时按 owner 名）；本仓 owner title 承载。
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

    // @feature: → key 前缀 feature.（本仓无 feature 声明面）；无命中即空集。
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

    // ---- 账本构建（F 虚拟化前置：数据行数随配置增长，与控件实例解耦）----
    const auto configs = m_editorModel->settingsGroups();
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
    m_totalSettingCount = 0;
    for (const auto &cfg : configs)
        for (const auto &prop : cfg.properties)
        {
            m_ownerTitleByKey.insert(prop.key, cfg.title);
            m_modifiedByKey.insert(prop.key, isModified(prop.key));
            ++m_totalSettingCount;
        }

    // 账本：buildSettingsTreeModel 按 category 分组插入 GroupHeader，include 谓词 = matchesFilter。
    // 只有 visible 的账本行会被实例化为控件（实例数 = 可见行数，非配置总数）。
    m_model = buildSettingsTreeModel(
        configs, [this, &query](const IConfigurationPropertySchema &prop) { return matchesFilter(prop, query); });

    // 容器宿主只建一次：F 禁止搜索时 takeWidget + deleteLater 整表换宿主。
    QWidget *formHost = qobject_cast<QWidget *>(m_scroll->widget());
    if (!formHost)
    {
        formHost = new QWidget(m_scroll);
        m_scroll->setWidget(formHost);
    }
    QFormLayout *form = qobject_cast<QFormLayout *>(formHost->layout());
    if (!form)
    {
        form = new QFormLayout(formHost);
        form->setContentsMargins(4, 4, 4, 4);
    }

    // 复用池：把当前已实例化的旧行按锚点收集；bindRow 逐行取用，剩余的在末尾统一回收。
    // 先全部从布局摘下（不删除），再按账本顺序重新 addRow——保证顺序正确、无重复挂载。
    // 这是 F 的关键：宿主 formHost 与其 QFormLayout 只建一次，搜索/过滤不整表 deleteLater。
    QList<Row> reusable = m_rows;
    m_rows.clear();
    for (const Row &old : reusable)
        if (old.widget)
            form->removeWidget(old.widget);
    for (const SettingsTreeRow &data : m_model.rows())
    {
        if (!data.visible)
            continue;
        bindRow(data, reusable);
    }
    // 回收未被复用的旧行控件（逐个 deleteLater，非整表 takeWidget）。
    for (Row &old : reusable)
    {
        if (!old.widget)
            continue;
        const auto children = old.widget->findChildren<QObject *>();
        for (QObject *child : children)
            QObject::disconnect(child, nullptr, this, nullptr);
        QObject::disconnect(old.widget, nullptr, this, nullptr);
        old.widget->deleteLater();
    }

    // 结果计数徽章（对位 VSCode countElement / CSS :empty visibility:hidden）：
    // 过滤后可见行数；无可显示项时置空并隐藏，而非平铺一个"0 项设置"标签。
    const int visibleCount = m_model.visibleSettingCount();
    m_countLabel->setText(visibleCount > 0 ? QStringLiteral("%1 项设置").arg(visibleCount) : QString());
    m_countLabel->setVisible(visibleCount > 0);
    // 无结果提示（对位 VSCode noResultsMessage）：仅在属性表模式、有声明但零匹配时显示。
    m_noResults->setVisible(!m_jsonMode && m_totalSettingCount > 0 && visibleCount == 0);
    m_rebuilding = false;
}

void SettingsEditorWidget::rebuildGearMenu(QToolButton *gear, const QString &key)
{
    // 行工具栏（严格对位 VSCode settingsTree.ts 的 settingActions + More Actions 菜单）：
    // 一个齿轮按钮（settingsMoreActionIcon = Codicon.gear），点击弹菜单，顺序与基准一致：
    //   Reset Setting ───────── Copy Setting ID / as JSON / as URL
    // 行复用时 key 会变，所以每次清空重建，确保动作捕获的是当前行 key。
    QMenu *menu = gear->menu();
    if (!menu)
    {
        menu = new QMenu(gear);
        gear->setMenu(menu);
    }
    menu->clear();

    // Reset Setting（基准 settingActions 第 0 项）。
    auto *resetAction = menu->addAction(QStringLiteral("重置设置"));
    resetAction->setToolTip(QStringLiteral("恢复 %1 的默认值（Reset Setting）").arg(key));
    connect(resetAction, &QAction::triggered, this, [this, key]() {
        m_svc->updateValue(key, QJsonValue::Undefined);
        // 只就地刷新该行；Modified 过滤下已回默认的行直接隐藏。
        for (Row &row : m_rows)
        {
            if (row.key != key)
                continue;
            row.modifiedMarked = m_modifiedByKey.value(key, isModified(key));
            if (row.keyLabel)
                row.keyLabel->setText(rowTitle(row.displayName, row.modifiedMarked));
            if (row.sourceLabel)
                row.sourceLabel->setText(firstSetLayer(key));
            if (row.widget)
            {
                applyRowModifiedStyle(row.widget, row.modifiedMarked);
                if (m_modifiedOnly)
                    row.widget->setVisible(false);
            }
            break;
        }
        if (m_jsonMode)
            rebuildJson();
    });
    menu->addSeparator(); // 对位基准 Reset 与 Copy* 之间的 Separator

    // Copy Setting ID：复制 key 原文。
    auto *copyIdAction = menu->addAction(QStringLiteral("复制设置 ID"));
    copyIdAction->setToolTip(QStringLiteral("复制 %1 的键名（Copy Setting ID）").arg(key));
    connect(copyIdAction, &QAction::triggered, this, [key]() { QApplication::clipboard()->setText(key); });

    // Copy Setting as JSON：VSCode 格式为 `"key": <value JSON>`。
    auto *copyJsonAction = menu->addAction(QStringLiteral("将设置复制为 JSON"));
    copyJsonAction->setToolTip(QStringLiteral("复制 %1 的 JSON 值（Copy Setting as JSON）").arg(key));
    connect(copyJsonAction, &QAction::triggered, this, [this, key]() {
        QJsonObject one;
        one.insert(key, m_svc->getValue(key));
        QString json = QString::fromUtf8(QJsonDocument(one).toJson(QJsonDocument::Compact));
        if (json.size() >= 2 && json.startsWith(QLatin1Char('{')) && json.endsWith(QLatin1Char('}')))
            json = json.mid(1, json.size() - 2).trimmed();
        QApplication::clipboard()->setText(json);
    });

    // Copy Setting as URL：VSCode 格式为 `<product>://settings/<key>`。
    auto *copyUrlAction = menu->addAction(QStringLiteral("将设置复制为 URL"));
    copyUrlAction->setToolTip(QStringLiteral("复制 %1 的设置链接（Copy Setting as URL）").arg(key));
    connect(copyUrlAction, &QAction::triggered, this,
            [key]() { QApplication::clipboard()->setText(QStringLiteral("plotscope://settings/%1").arg(key)); });
}

void SettingsEditorWidget::bindRow(const SettingsTreeRow &data, QList<Row> &reusable)
{
    auto *formHost = qobject_cast<QWidget *>(m_scroll->widget());
    auto *form = qobject_cast<QFormLayout *>(formHost->layout());

    // 复用锚点：GroupHeader 用 category，Setting 用 key（含 kind 区分，防同名碰撞）。
    const QString anchor = data.kind == SettingsTreeRowKind::GroupHeader ? QStringLiteral("H:") + data.category
                                                                         : QStringLiteral("S:") + data.key;
    int reused = -1;
    for (int i = 0; i < reusable.size(); ++i)
    {
        const Row &cand = reusable.at(i);
        const QString candAnchor = cand.kind == SettingsTreeRowKind::GroupHeader ? QStringLiteral("H:") + cand.category
                                                                                 : QStringLiteral("S:") + cand.key;
        if (candAnchor == anchor)
        {
            reused = i;
            break;
        }
    }

    // ---- 分组标题行（不可编辑的分段行）----
    if (data.kind == SettingsTreeRowKind::GroupHeader)
    {
        QLabel *header = nullptr;
        if (reused >= 0)
        {
            auto old = reusable.takeAt(reused);
            header = qobject_cast<QLabel *>(old.widget);
        }
        if (!header)
        {
            header = new QLabel(formHost);
            // VSCode 分组标题（.settings-group-title）：大字号加粗，作为该类的视觉锚点。
            header->setStyleSheet(QStringLiteral("font-size: 18px; font-weight: 700; padding: 10px 0 6px 0;"));
        }
        header->setText(data.category);
        header->setVisible(true);
        form->addRow(header);
        m_rows.append(Row{SettingsTreeRowKind::GroupHeader,
                          QString(),
                          data.category,
                          QString(),
                          header,
                          nullptr,
                          nullptr,
                          false,
                          {}});
        return;
    }

    const auto &prop = data.prop;
    const QString displayName = data.displayName;
    // ---- 设置行：能复用则复用旧行容器，否则新建 ----
    QWidget *row = nullptr;
    QLabel *src = nullptr;
    QLabel *keyLabel = nullptr;
    std::function<void()> refreshValidation;
    if (reused >= 0)
    {
        Row old = reusable.takeAt(reused);
        row = old.widget;
        src = old.sourceLabel;
        keyLabel = old.keyLabel;
        refreshValidation = old.refreshValues;
    }
    {
        if (!row)
            row = new QWidget(formHost);
        applyRowModifiedStyle(row, m_modifiedByKey.value(prop.key, false)); // VSCode 已修改左侧竖线
        auto *lay = qobject_cast<QHBoxLayout *>(row->layout());
        if (!lay)
        {
            lay = new QHBoxLayout(row);
            lay->setContentsMargins(0, 0, 0, 0);
        }
        // ---- 左列标题容器 ----
        QWidget *titleBox = row->findChild<QWidget *>(QStringLiteral("settings.titleBox"));
        if (!titleBox)
        {
            titleBox = new QWidget(row);
            titleBox->setObjectName(QStringLiteral("settings.titleBox"));
            new QVBoxLayout(titleBox);
        }
        auto *titleLay = qobject_cast<QVBoxLayout *>(titleBox->layout());
        titleLay->setContentsMargins(0, 0, 0, 0);
        titleLay->setSpacing(0);

        if (!keyLabel)
        {
            keyLabel = new QLabel(titleBox);
            keyLabel->setStyleSheet(QStringLiteral("font-weight: bold;"));
            titleLay->addWidget(keyLabel);
        }
        keyLabel->setText(rowTitle(displayName, m_modifiedByKey.value(prop.key, false)));

        // VSCode setting-item-overrides：当前作用域之外还有别处设过值时附"（已在其他位置修改）"。
        auto *overrideLabel = titleBox->findChild<QLabel *>(QStringLiteral("settings.override"));
        if (hasOverrideElsewhere(m_svc, prop.key, m_target))
        {
            if (!overrideLabel)
            {
                overrideLabel = new QLabel(titleBox);
                overrideLabel->setObjectName(QStringLiteral("settings.override"));
                overrideLabel->setStyleSheet(QStringLiteral("color: palette(mid); font-size: 11px;"));
                titleLay->insertWidget(1, overrideLabel);
            }
            overrideLabel->setVisible(true);
        }
        else if (overrideLabel)
            overrideLabel->setVisible(false);

        auto *idLabel = titleBox->findChild<QLabel *>(QStringLiteral("settings.id"));
        if (!idLabel)
        {
            idLabel = new QLabel(titleBox);
            idLabel->setObjectName(QStringLiteral("settings.id"));
            idLabel->setStyleSheet(QStringLiteral("color: palette(mid);"));
            idLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
            titleLay->addWidget(idLabel);
        }
        idLabel->setText(prop.key);

        const QString desc = displayName != prop.key ? prop.markdownDescription : prop.description;
        auto *descLabel = titleBox->findChild<QLabel *>(QStringLiteral("settings.desc"));
        if (!desc.isEmpty())
        {
            if (!descLabel)
            {
                descLabel = new QLabel(titleBox);
                descLabel->setObjectName(QStringLiteral("settings.desc"));
                descLabel->setStyleSheet(QStringLiteral("color: palette(mid);"));
                descLabel->setWordWrap(true);
                titleLay->addWidget(descLabel);
            }
            descLabel->setText(desc);
            descLabel->setVisible(true);
        }
        else if (descLabel)
            descLabel->setVisible(false);

        if (lay->indexOf(titleBox) < 0)
            lay->addWidget(titleBox, 0);

        // ---- 右列：控件按元数据生成（复用时只更新值，不重建控件类型）----
        const QJsonValue cur = m_svc->getValue(prop.key);
        QWidget *ctlHost = row->findChild<QWidget *>(QStringLiteral("settings.ctlHost"));
        QWidget *ctl = nullptr;
        const QString ctlKind = prop.type == QLatin1String("boolean")                       ? QStringLiteral("bool")
                                : !prop.enumValues.isEmpty()                                ? QStringLiteral("enum")
                                : prop.type == QLatin1String("number")                      ? QStringLiteral("number")
                                : prop.editPresentation == EditPresentationTypes::Multiline ? QStringLiteral("multi")
                                                                                            : QStringLiteral("string");
        const bool ctlReusable = ctlHost && ctlHost->property("ctlKind").toString() == ctlKind;
        if (!ctlReusable)
        {
            if (ctlHost)
            {
                lay->removeWidget(ctlHost);
                ctlHost->deleteLater();
            }
            ctlHost = new QWidget(row);
            ctlHost->setObjectName(QStringLiteral("settings.ctlHost"));
            ctlHost->setProperty("ctlKind", ctlKind);
            auto *ctlLay = new QVBoxLayout(ctlHost);
            ctlLay->setContentsMargins(0, 0, 0, 0);
            ctlLay->setSpacing(0);
            if (ctlKind == QStringLiteral("bool"))
            {
                auto *cb = new QCheckBox(ctlHost);
                connect(cb, &QCheckBox::toggled, this,
                        [this, key = prop.key](bool v) { setSettingValue(key, QJsonValue(v)); });
                ctl = cb;
            }
            else if (ctlKind == QStringLiteral("enum"))
            {
                auto *box = new QComboBox(ctlHost);
                connect(box, &QComboBox::currentIndexChanged, this, [this, key = prop.key, box](int) {
                    setSettingValue(key, QJsonValue(box->currentData().toString()));
                });
                ctl = box;
            }
            else if (ctlKind == QStringLiteral("number"))
            {
                auto *spin = new QDoubleSpinBox(ctlHost);
                connect(spin, &QDoubleSpinBox::valueChanged, this,
                        [this, key = prop.key](double v) { setSettingValue(key, QJsonValue(v)); });
                ctl = spin;
            }
            else if (ctlKind == QStringLiteral("multi"))
            {
                auto *multi = new QPlainTextEdit(ctlHost);
                multi->setMaximumHeight(72);
                connect(multi, &QPlainTextEdit::textChanged, this,
                        [this, key = prop.key, multi] { setSettingValue(key, QJsonValue(multi->toPlainText())); });
                ctl = multi;
            }
            else
            {
                auto *edit = new QLineEdit(ctlHost);
                edit->setObjectName(QStringLiteral("settings.rowEdit"));
                connect(edit, &QLineEdit::textChanged, this,
                        [this, key = prop.key](const QString &v) { setSettingValue(key, QJsonValue(v)); });
                ctl = edit;
            }
            ctl->setProperty("isCtl", true); // 复用锚点：从 ctlHost 找回实际输入控件（不动原 objectName）
            QWidget *wrapped = wrapWithValidation(prop, ctl, ctlHost, &refreshValidation);
            if (wrapped != ctl)
                ctlLay->addWidget(wrapped);
            else
                ctlLay->addWidget(ctl);
            if (lay->indexOf(ctlHost) < 0)
                lay->insertWidget(1, ctlHost);
        }
        else
        {
            for (QWidget *w : ctlHost->findChildren<QWidget *>())
                if (w->property("isCtl").toBool())
                {
                    ctl = w;
                    break;
                }
            // 复用校验 apply 闭包（从旧 Row 继承）。
        }

        // 更新控件值（H：未显式设置时 string 显示默认值占位、text 留空）。
        const bool explicitlySet = isExplicitlySet(prop.key);
        if (auto *cb = qobject_cast<QCheckBox *>(ctl))
        {
            const QSignalBlocker block(cb);
            cb->setChecked(cur.toBool());
        }
        else if (auto *box = qobject_cast<QComboBox *>(ctl))
        {
            const QSignalBlocker block(box);
            if (box->count() == 0)
            {
                for (int i = 0; i < prop.enumValues.size(); ++i)
                {
                    const QString d =
                        i < prop.enumDescriptions.size() ? prop.enumDescriptions.at(i) : prop.enumValues.at(i);
                    box->addItem(d, prop.enumValues.at(i));
                }
            }
            int idx = box->findData(cur.toString());
            if (idx < 0 && !cur.toString().isEmpty())
            {
                box->addItem(cur.toString(), cur.toString());
                idx = box->count() - 1;
            }
            box->setCurrentIndex(idx >= 0 ? idx : 0);
        }
        else if (auto *spin = qobject_cast<QDoubleSpinBox *>(ctl))
        {
            const QSignalBlocker block(spin);
            if (prop.hasMinimum)
                spin->setMinimum(prop.minimum);
            if (prop.hasMaximum)
                spin->setMaximum(prop.maximum);
            spin->setValue(cur.toDouble());
        }
        else if (auto *multi = qobject_cast<QPlainTextEdit *>(ctl))
        {
            const QSignalBlocker block(multi);
            multi->setPlainText(cur.toString());
        }
        else if (auto *edit = qobject_cast<QLineEdit *>(ctl))
        {
            const QSignalBlocker block(edit);
            if (!explicitlySet && !prop.defaultValue.isUndefined() && !prop.defaultValue.isNull())
            {
                edit->setText(QString());
                edit->setPlaceholderText(prop.defaultValue.toString());
            }
            else
            {
                edit->setPlaceholderText(QString());
                edit->setText(cur.toString());
            }
        }
        if (refreshValidation)
            refreshValidation();

        // 层级提示（来源层）。
        if (!src)
        {
            src = new QLabel(row);
            lay->addWidget(src);
        }
        src->setText(firstSetLayer(prop.key));

        // 行工具栏齿轮 + More Actions 菜单（复用则只更新 key 捕获）。
        auto *gear = row->findChild<QToolButton *>(QStringLiteral("settings.moreActions"));
        if (!gear)
        {
            gear = new QToolButton(row);
            gear->setObjectName(QStringLiteral("settings.moreActions"));
            gear->setIcon(QIcon(QStringLiteral(":/icons/settings.svg")));
            gear->setToolTip(QStringLiteral("更多操作（More Actions…）"));
            gear->setPopupMode(QToolButton::InstantPopup);
            auto *gearMenu = new QMenu(gear);
            gear->setMenu(gearMenu);
            gear->setVisible(false);
            row->installEventFilter(new RowHoverFilter(gear, row));
            lay->addWidget(gear);
        }
        rebuildGearMenu(gear, prop.key);
    }

    form->addRow(row);
    m_rows.append(Row{SettingsTreeRowKind::Setting, prop.key, prop.category, displayName, row, src, keyLabel,
                      m_modifiedByKey.value(prop.key, false), [this, refreshValidation]() {
                          if (refreshValidation)
                              refreshValidation();
                      }});
}

void SettingsEditorWidget::rebuildJson()
{
    QJsonObject obj;
    for (const auto &cfg : m_editorModel->settingsGroups())
        for (const auto &prop : cfg.properties)
            obj.insert(prop.key, m_svc->getValue(prop.key));
    m_jsonView->setPlainText(QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Indented)));
}
} // namespace nextpilot::plotscope::workbench::settings
