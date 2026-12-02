#include "WorkbenchThemeService.h"
#include "platform/theme/common/ThemeTokens.h"

#include "platform/configuration/common/ConfigurationService.h"

#include <QApplication>
#include <QDebug>
#include <QHash>
#include <QList>
#include <QStyleFactory>

#include <utility>

using namespace nextpilot::plotscope::foundation;
using namespace nextpilot::plotscope::configuration;

namespace nextpilot::plotscope::workbench {

namespace {
// 当前实例登记：只供绘制委托的静态兼容入口转发，主题/token 状态都在实例里。
// 用列表而不是单指针，避免两个实例生命周期重叠时后建者析构把存活实例静默降级。
QList<WorkbenchThemeService *> s_instances;
WorkbenchThemeService *currentInstance() { return s_instances.isEmpty() ? nullptr : s_instances.constLast(); }
} // namespace

namespace {
// palette() 用到的内置 token 名（色表本体在 theme::ThemeTokens，这里只留取色键名）。
const QString kWindow = QStringLiteral("window");
const QString kPanel = QStringLiteral("panel");
const QString kBase = QStringLiteral("base");
const QString kText = QStringLiteral("text");
const QString kTextDim = QStringLiteral("textDim");
const QString kTextMuted = QStringLiteral("textMuted");
const QString kBorder = QStringLiteral("border");
const QString kAccent = QStringLiteral("accent");
const QString kAccentText = QStringLiteral("accentText");

// QSS 模板：颜色一律写成 $(token) 占位符，渲染时由 mapStyleSheet 替换。
// 遵守根 AGENTS §12.2：不给 QWidget 通配背景，只给顶层容器与明确命名的面板；
// 子控件默认透明，避免 QLabel 在 dock 选中行上盖出色块。
const QString kGlobalQss = QStringLiteral(R"(
QMainWindow, QDialog {
    background: $(window);
    color: $(text);
}
QWidget#dockPanel, QFrame#panel {
    background: $(panel);
    color: $(text);
}
QMenu, QToolTip {
    background: $(panel);
    color: $(text);
    border: 1px solid $(border);
}
QLabel, QCheckBox, QRadioButton, QGroupBox {
    color: $(text);
}
QLabel[secondary="true"], QLabel#textDim {
    color: $(textDim);
}
QLineEdit, QTextEdit, QPlainTextEdit, QSpinBox, QDoubleSpinBox, QComboBox {
    background: $(base);
    color: $(text);
    border: 1px solid $(border);
    border-radius: 3px;
    padding: 2px 4px;
    selection-background-color: $(selection);
    selection-color: $(selectionText);
}
QPushButton {
    background: $(panel);
    color: $(text);
    border: 1px solid $(border);
    border-radius: 3px;
    padding: 4px 10px;
}
QPushButton:hover { border-color: $(accent); }
QPushButton:checked, QPushButton:pressed {
    background: $(accent);
    color: $(accentText);
}
QTreeWidget, QTreeView, QTableView, QListView {
    background: $(base);
    color: $(text);
    border: 1px solid $(border);
    gridline-color: $(grid);
    selection-background-color: $(selection);
    selection-color: $(selectionText);
}
QHeaderView::section {
    background: $(panel);
    color: $(textDim);
    border: 0;
    border-bottom: 1px solid $(border);
    padding: 3px 6px;
}
QScrollBar:vertical, QScrollBar:horizontal {
    background: $(panel);
}
QScrollBar::handle {
    background: $(border);
    border-radius: 3px;
}
QScrollBar::handle:hover { background: $(textMuted); }
QScrollBar::add-line, QScrollBar::sub-line { height: 0; width: 0; }
QStatusBar { color: $(textDim); }
QSplitter::handle { background: $(border); }
)");

QString themeName(WorkbenchThemeService::Theme theme)
{
    return theme == WorkbenchThemeService::Theme::Dark ? QStringLiteral("dark") : QStringLiteral("light");
}

theme::ThemeTokens::Theme toTokensTheme(WorkbenchThemeService::Theme theme)
{
    return theme == WorkbenchThemeService::Theme::Dark ? theme::ThemeTokens::Theme::Dark
                                                       : theme::ThemeTokens::Theme::Light;
}

} // namespace

WorkbenchThemeService::WorkbenchThemeService(ConfigurationService &settings, QObject *parent)
    : QObject(parent), m_settings(settings)
{
    m_current = load();
    if (!s_instances.isEmpty())
        qWarning() << "[WorkbenchThemeService] multiple instances; static delegate follows the newest one";
    s_instances.append(this);
}

WorkbenchThemeService::~WorkbenchThemeService() { s_instances.removeAll(this); }

QString WorkbenchThemeService::currentTheme() const { return currentName(); }

void WorkbenchThemeService::setTheme(const QString &id)
{
    if (id == QStringLiteral("dark"))
        setTheme(Theme::Dark);
    else if (id == QStringLiteral("light"))
        setTheme(Theme::Light);
    else
        qWarning() << "[WorkbenchThemeService] unknown theme id" << id;
}

QMetaObject::Connection WorkbenchThemeService::onDidChangeTheme(std::function<void(const QString &themeId)> listener)
{
    return connect(this, &WorkbenchThemeService::themeChanged, this,
                   [listener = std::move(listener)](Theme theme) { listener(themeName(theme)); });
}

QString WorkbenchThemeService::currentName() const { return themeName(m_current); }

WorkbenchThemeService::Theme WorkbenchThemeService::load() const
{
    const QString name = m_settings.value(QString::fromLatin1(kThemeKey), QStringLiteral("light")).toString();
    return name == QStringLiteral("dark") ? Theme::Dark : Theme::Light;
}

void WorkbenchThemeService::persist() const
{
    m_settings.setValue(QString::fromLatin1(kThemeKey), themeName(m_current));
}

void WorkbenchThemeService::applyCurrent()
{
    apply();
    emit themeChanged(m_current);
}

void WorkbenchThemeService::setTheme(Theme theme)
{
    if (theme == m_current)
        return;
    m_current = theme;
    persist();
    applyCurrent();
}

void WorkbenchThemeService::toggle() { setTheme(m_current == Theme::Dark ? Theme::Light : Theme::Dark); }

WorkbenchThemeService::Theme WorkbenchThemeService::activeTheme()
{
    WorkbenchThemeService *instance = currentInstance();
    return instance ? instance->current() : Theme::Light;
}

QColor WorkbenchThemeService::themeColor(const QString &token)
{
    WorkbenchThemeService *instance = currentInstance();
    return instance ? instance->color(token) : color(Theme::Light, token);
}

QColor WorkbenchThemeService::resolvedColor(const QString &token)
{
    WorkbenchThemeService *instance = currentInstance();
    return instance ? instance->color(token) : color(Theme::Light, token);
}

void WorkbenchThemeService::setExtensionTokens(const QList<nextpilot::plotscope::workbench::ThemeTokenSpec> &tokens)
{
    // 基础表来自 IThemeTokensService；owner 表由 contributes.themeTokens 挂载。
    // 两者分开存，主题刷新只替换基础表，不冲掉扩展声明。
    m_baseExtTokens = tokens;
    rebuildExtensionTokens();
}

void WorkbenchThemeService::rebuildExtensionTokens()
{
    m_extTokens.clear();
    const auto insert = [this](const nextpilot::plotscope::workbench::ThemeTokenSpec &spec) {
        QColor c(spec.fallback);
        if (!c.isValid())
            return; // 兜底色非法就不登记：宁可不出现，也不登记一个洋红
        m_extTokens.insert(spec.id, c);
    };
    for (const auto &spec : m_baseExtTokens)
        insert(spec);
    for (const auto &declared : m_ownerExtTokens)
        for (const auto &spec : declared)
            insert(spec);
}

void WorkbenchThemeService::registerExtensionTokens(
    const QString &owner, const QList<nextpilot::plotscope::workbench::ThemeTokenSpec> &tokens)
{
    if (owner.isEmpty())
        return;
    m_ownerExtTokens.insert(owner, tokens);
    rebuildExtensionTokens();
}

void WorkbenchThemeService::registerExtensionColors(
    const QString &owner, const QList<nextpilot::plotscope::workbench::ContributedColor> &colors)
{
    if (owner.isEmpty())
        return;
    m_ownerExtColors.insert(owner, colors);
    rebuildExtensionColors();
}

void WorkbenchThemeService::rebuildExtensionColors()
{
    m_extColors.clear();
    for (const auto &declaredList : m_ownerExtColors)
        for (const auto &declared : declaredList)
        {
            const QColor light(declared.light);
            const QColor dark(declared.dark);
            if (light.isValid() && dark.isValid())
                m_extColors.insert(declared.id, qMakePair(light, dark));
        }
}

void WorkbenchThemeService::unregisterExtensionColors(const QString &owner)
{
    if (m_ownerExtColors.remove(owner) == 0)
        return;
    rebuildExtensionColors();
}

void WorkbenchThemeService::unregisterExtensionTokens(const QString &owner)
{
    if (m_ownerExtTokens.remove(owner) == 0)
        return;
    rebuildExtensionTokens();
}

QColor WorkbenchThemeService::color(const QString &token) const
{
    const QColor base = color(m_current, token);
    // 内置色优先：table() 命中即返回；没命中才看包声明的兜底色。
    if (base != QColor(QStringLiteral("#FF00FF")))
        return base;
    auto tokenIt = m_extTokens.constFind(token);
    if (tokenIt != m_extTokens.constEnd())
        return tokenIt.value();
    auto colorIt = m_extColors.constFind(token);
    if (colorIt != m_extColors.constEnd())
        return m_current == Theme::Dark ? colorIt.value().second : colorIt.value().first;
    return base;
}

QColor WorkbenchThemeService::color(Theme theme, const QString &token)
{
    return theme::ThemeTokens::color(toTokensTheme(theme), token);
}

QColor WorkbenchThemeService::seriesColor(int index, Theme theme)
{
    return theme::ThemeTokens::seriesColor(index, toTokensTheme(theme));
}

QColor WorkbenchThemeService::adaptColor(const QColor &c, Theme theme)
{
    return theme::ThemeTokens::adaptColor(c, toTokensTheme(theme));
}

QString WorkbenchThemeService::mapStyleSheet(const QString &fragment) const
{
    QString out = fragment;
    // 遍历整套色表，把 $(token) 换成当前主题实色。
    const auto &t = theme::ThemeTokens::table(toTokensTheme(m_current));
    for (auto it = t.constBegin(); it != t.constEnd(); ++it)
        out.replace(QStringLiteral("$(") + it.key() + QStringLiteral(")"), it.value().name());
    return out;
}

QString WorkbenchThemeService::styleSheet() const { return mapStyleSheet(kGlobalQss); }

QPalette WorkbenchThemeService::palette() const
{
    // Fusion 风格完全服从 palette，故画布/SARibbon 等吃 palette 的控件靠它换肤。
    QPalette p;
    p.setColor(QPalette::Window, color(kWindow));
    p.setColor(QPalette::WindowText, color(kText));
    p.setColor(QPalette::Base, color(kBase));
    p.setColor(QPalette::AlternateBase, color(kPanel));
    p.setColor(QPalette::Text, color(kText));
    p.setColor(QPalette::Button, color(kPanel));
    p.setColor(QPalette::ButtonText, color(kText));
    p.setColor(QPalette::Light, color(kTextDim));
    p.setColor(QPalette::Midlight, color(kPanel));
    p.setColor(QPalette::Mid, color(kBorder));
    p.setColor(QPalette::Dark, color(kWindow));
    p.setColor(QPalette::Highlight, color(kAccent));
    p.setColor(QPalette::HighlightedText, color(kAccentText));
    p.setColor(QPalette::ToolTipBase, color(kPanel));
    p.setColor(QPalette::ToolTipText, color(kText));
    p.setColor(QPalette::PlaceholderText, color(kTextMuted));
    p.setColor(QPalette::Disabled, QPalette::Text, color(kTextMuted));
    p.setColor(QPalette::Disabled, QPalette::ButtonText, color(kTextMuted));
    p.setColor(QPalette::Disabled, QPalette::WindowText, color(kTextMuted));
    return p;
}

void WorkbenchThemeService::apply()
{
    auto *app = qobject_cast<QApplication *>(QCoreApplication::instance());
    if (!app)
        return;
    // Fusion：完全服从 palette 的风格，避免原生风格残留浅色；配色全部走 token。
    if (auto *fusion = QStyleFactory::create(QStringLiteral("Fusion")))
        app->setStyle(fusion);
    app->setPalette(palette());
    app->setStyleSheet(styleSheet());
}

} // namespace nextpilot::plotscope::workbench
