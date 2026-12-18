#include "workbench/browser/parts/editor/breadcrumbsControl.h"

#include "editor/browser/editorBrowser.h"
#include "editor/contrib/documentSymbols/browser/outlineModel.h"
#include "platform/configuration/common/configuration.h"
#include "platform/quickinput/browser/quickAccess.h"
#include "platform/quickinput/common/quickInput.h"

#include <QClipboard>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJsonValue>
#include <QVBoxLayout>
#include <QWidget>

namespace nextpilot::plotscope::workbench {

BreadcrumbsControl::BreadcrumbsControl(QWidget *container, ::nextpilot::plotscope::editor::ICodeEditor *editor,
                                       ::nextpilot::plotscope::editor::OutlineModelService *outlineService,
                                       IConfigurationService *configuration, ColorProvider colorProvider,
                                       ::nextpilot::plotscope::quickinput::IQuickInputService *quickInput)
    : m_container(container), m_editor(editor), m_outlineService(outlineService), m_configuration(configuration),
      m_quickInput(quickInput)
{
    if (!m_container)
        return;
    auto *layout = new QVBoxLayout(m_container);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    m_widget = new scintillaeditor::BreadcrumbsWidget(m_container, std::move(colorProvider));
    m_widget->setFixedHeight(HEIGHT);
    layout->addWidget(m_widget);
    m_connections.append(connect(m_widget, &scintillaeditor::BreadcrumbsWidget::segmentPicked, this,
                                 &BreadcrumbsControl::onSegmentPicked));
    m_connections.append(
        connect(m_widget, &scintillaeditor::BreadcrumbsWidget::copyPathRequested, this, &BreadcrumbsControl::copyPath));
    hideBreadcrumbs();
}

BreadcrumbsControl::~BreadcrumbsControl()
{
    for (const QMetaObject::Connection &connection : m_connections)
        disconnect(connection);
    m_connections.clear();
}

QString BreadcrumbsControl::configString(const QString &key, const QString &fallback) const
{
    if (!m_configuration)
        return fallback;
    const QString value = m_configuration->getValue(key).toString();
    return value.isEmpty() ? fallback : value;
}

QString BreadcrumbsControl::separator() const
{
    return configString(QStringLiteral("breadcrumbs.symbolPathSeparator"), QStringLiteral("/"));
}

bool BreadcrumbsControl::update()
{
    if (!m_editor || !m_widget)
    {
        hideBreadcrumbs();
        return false;
    }
    // 对位 update()：每次重算都换一个新 model（基准 `_model.value = new BreadcrumbsModel(...)`）。
    m_model = std::make_unique<scintillaeditor::BreadcrumbsModel>(m_editor, m_configuration, m_outlineService);
    const QString fileName = m_model->fileName();
    const QList<scintillaeditor::BreadcrumbsItem> elements = m_model->getElements();
    if (fileName.isEmpty() && elements.isEmpty())
    {
        hideBreadcrumbs();
        return false;
    }
    // 对位 breadcrumbs.icons：未注册时按基准默认 true。
    bool icons = true;
    if (m_configuration)
    {
        const QJsonValue value = m_configuration->getValue(QStringLiteral("breadcrumbs.icons"));
        if (!value.isUndefined())
            icons = value.toBool();
    }
    const QString sortOrder = configString(QStringLiteral("breadcrumbs.symbolSortOrder"), QStringLiteral("position"));
    m_widget->setPath(fileName, elements, icons, sortOrder, [this](int line) {
        if (m_editor)
            m_editor->revealLine(line);
    });
    showBreadcrumbs();
    return true;
}

void BreadcrumbsControl::refreshTheme()
{
    if (m_widget)
        m_widget->refreshTheme();
}

void BreadcrumbsControl::showBreadcrumbs()
{
    const bool wasHidden = m_hidden;
    m_hidden = false;
    if (m_container)
    {
        m_container->setFixedHeight(HEIGHT);
        m_container->setVisible(true);
    }
    if (m_widget)
        m_widget->setVisible(true);
    if (wasHidden)
        Q_EMIT visibilityChanged();
}

void BreadcrumbsControl::hideBreadcrumbs()
{
    const bool wasHidden = m_hidden;
    m_hidden = true;
    if (m_container)
    {
        m_container->setVisible(false);
        m_container->setFixedHeight(0);
    }
    if (m_widget)
        m_widget->setVisible(false);
    if (!wasHidden)
        Q_EMIT visibilityChanged();
}

void BreadcrumbsControl::onSegmentPicked(int kindIndex, bool file, const QPoint &pos)
{
    if (!m_widget)
        return;
    const QList<scintillaeditor::BreadcrumbsItem> symbols = m_widget->symbols();
    // 收集候选：被点符号的子符号（含自身 line）；position 按行序，其余按 picker 排序。
    QList<scintillaeditor::BreadcrumbsItem> candidates;
    if (kindIndex < 0)
    {
        // 文件段（本仓单文件）：候选为整目符号链。
        candidates = symbols;
    }
    else if (kindIndex < symbols.size())
    {
        candidates = symbols[kindIndex].children;
        // 叶子符号没有子项可列，直接 reveal 到其定义行。
        if (candidates.isEmpty())
        {
            if (m_editor)
                m_editor->revealLine(symbols[kindIndex].line);
            return;
        }
    }
    if (candidates.isEmpty())
        return;

    bool useQuickPick = false;
    if (m_configuration)
        useQuickPick = m_configuration->getValue(QStringLiteral("breadcrumbs.useQuickPick")).toBool();
    if (useQuickPick && m_quickInput)
    {
        // 对位基准 breadcrumbsControl.ts 的 useQuickPick 分支：符号段开 quick access 的 "@"
        // （活动编辑器符号），文件段开 default；选中后的跳转由候选项自己的动作完成。
        m_quickInput->quickAccess().show(file ? QString() : QStringLiteral("@"));
        return;
    }

    // 默认树形 picker（对位 VSCode BreadcrumbsOutlinePicker）：以被点符号为根。
    scintillaeditor::BreadcrumbsItem input;
    if (kindIndex >= 0 && kindIndex < symbols.size())
        input = symbols[kindIndex];
    else
    {
        input.name = m_widget->fileName();
        input.iconId = scintillaeditor::breadcrumbSymbolIconId(::nextpilot::plotscope::editor::SymbolKind::File);
        input.line = m_editor ? m_editor->currentLine() : 1;
        input.children = candidates;
    }
    if (m_picker)
        m_picker->close();
    m_picker = new scintillaeditor::BreadcrumbsPickerWidget(m_container);
    connect(m_picker.data(), &scintillaeditor::BreadcrumbsPickerWidget::picked, this, [this](int line) {
        if (m_editor)
            m_editor->revealLine(line);
    });
    m_picker->setInput(input, m_widget->symbolSortOrder());
    if (m_picker->topLevelItemCount() > 0)
    {
        m_picker->move(pos);
        m_picker->show();
        m_picker->setFocus();
    }
}

void BreadcrumbsControl::copyPath()
{
    if (!m_widget)
        return;
    QStringList labels;
    const QString file = m_widget->fileName();
    if (!file.isEmpty())
        labels.append(file);
    for (const scintillaeditor::BreadcrumbsItem &symbol : m_widget->symbols())
        labels.append(symbol.name);
    if (labels.isEmpty())
        return;
    QGuiApplication::clipboard()->setText(labels.join(separator()));
}

BreadcrumbsControlFactory::BreadcrumbsControlFactory(
    QWidget *container, ::nextpilot::plotscope::editor::ICodeEditor *editor,
    ::nextpilot::plotscope::editor::OutlineModelService *outlineService, IConfigurationService *configuration,
    BreadcrumbsControl::ColorProvider colorProvider, ::nextpilot::plotscope::quickinput::IQuickInputService *quickInput)
    : m_container(container), m_editor(editor), m_outlineService(outlineService), m_configuration(configuration),
      m_colorProvider(std::move(colorProvider)), m_quickInput(quickInput)
{
    // 与槽位同寿命：容器销毁即随父对象析构，宿主不必另管生命周期。
    if (m_container)
        setParent(m_container);
    // 对位 factory 对 breadcrumbs.enabled 的订阅：开关翻转时创建 / 销毁 control。
    if (m_configuration)
    {
        m_configSubscription =
            m_configuration->onDidChangeConfiguration([this](const IConfigurationChangeEvent &event) {
                if (!event.affectsConfiguration(QStringLiteral("breadcrumbs")))
                    return;
                updateControl();
                if (m_control)
                    m_control->update();
            });
    }
    updateControl();
}

BreadcrumbsControlFactory::~BreadcrumbsControlFactory()
{
    m_control.reset();
    // 撤销动作在 dispose() 里，unique_ptr 析构只 delete 不退订；config 服务长寿命，
    // 误留捕获裸 this 的 listener 会 UAF。
    if (m_configSubscription)
        m_configSubscription->dispose();
    m_configSubscription.reset();
}

bool BreadcrumbsControlFactory::isEnabled() const
{
    if (!m_configuration)
        return true;
    // 对位 BreadcrumbsConfig.IsEnabled：基准默认 true。
    const QJsonValue value = m_configuration->getValue(QStringLiteral("breadcrumbs.enabled"));
    return value.isUndefined() ? true : value.toBool();
}

void BreadcrumbsControlFactory::updateControl()
{
    const bool enabled = isEnabled();
    if (!enabled && m_control)
    {
        m_control.reset();
        Q_EMIT visibilityChanged();
        return;
    }
    if (enabled && !m_control)
    {
        m_control = std::make_unique<BreadcrumbsControl>(m_container, m_editor, m_outlineService, m_configuration,
                                                         m_colorProvider, m_quickInput);
        connect(m_control.get(), &BreadcrumbsControl::visibilityChanged, this,
                &BreadcrumbsControlFactory::visibilityChanged);
        m_control->update();
        Q_EMIT visibilityChanged();
    }
}

void BreadcrumbsControlFactory::update()
{
    if (m_control)
        m_control->update();
}

} // namespace nextpilot::plotscope::workbench
