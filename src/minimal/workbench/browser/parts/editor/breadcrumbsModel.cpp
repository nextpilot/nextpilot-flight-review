#include "workbench/browser/parts/editor/breadcrumbsModel.h"

#include "editor/browser/editorBrowser.h"
#include "editor/contrib/documentSymbols/browser/outlineModel.h"
#include "platform/configuration/common/configuration.h"

#include <QFileInfo>
#include <QJsonValue>

namespace nextpilot::plotscope::scintillaeditor {

BreadcrumbsModel::BreadcrumbsModel(::nextpilot::plotscope::workbench::ICodeEditor *editor,
                                   ::nextpilot::plotscope::workbench::IConfigurationService *configuration,
                                   ::nextpilot::plotscope::editor::OutlineModelService *outlineService)
    : m_editor(editor), m_configuration(configuration), m_outlineService(outlineService)
{
}

QString BreadcrumbsModel::resource() const { return m_editor ? m_editor->modelUri() : QString(); }

QString BreadcrumbsModel::configString(const QString &key, const QString &fallback) const
{
    if (!m_configuration)
        return fallback;
    const QString value = m_configuration->getValue(key).toString();
    return value.isEmpty() ? fallback : value;
}

QString BreadcrumbsModel::fileName() const
{
    // 对位 breadcrumbs.filePath：off 隐藏文件段。on / last 在本仓等价——编辑器承载单文件
    // 模型，没有基准的多级目录路径，last 取到的就是文件名本身。
    if (configString(QStringLiteral("breadcrumbs.filePath"), QStringLiteral("on")) == QLatin1String("off"))
        return QString();
    return QFileInfo(resource()).fileName();
}

bool BreadcrumbsModel::kindShown(::nextpilot::plotscope::editor::SymbolKind kind) const
{
    const QString name = breadcrumbKindConfigName(kind);
    if (name.isEmpty() || !m_configuration)
        return true;
    const QJsonValue value = m_configuration->getValue(QStringLiteral("breadcrumbs.") + name);
    return value.isUndefined() ? true : value.toBool();
}

QList<BreadcrumbSymbol> BreadcrumbsModel::symbolPath() const
{
    if (!m_editor || !m_outlineService)
        return {};
    ::nextpilot::plotscope::editor::OutlineTarget target;
    target.uri = m_editor->modelUri();
    target.languageId = m_editor->languageId();
    target.source = m_editor->modelValue();
    ::nextpilot::plotscope::editor::OutlineModel *model = m_outlineService->getOrCreate(target);
    if (!model)
        return {};

    QHash<QString, bool> shown;
    const int kindCount = static_cast<int>(::nextpilot::plotscope::editor::SymbolKind::TypeParameter) + 1;
    for (int i = 0; i < kindCount; ++i)
    {
        const auto kind = static_cast<::nextpilot::plotscope::editor::SymbolKind>(i);
        shown.insert(breadcrumbKindConfigName(kind), kindShown(kind));
    }
    // 顶部路径链恒为位置序（外到内）；breadcrumbs.symbolSortOrder 只服务 picker 弹层，
    // 不重排顶部链（对位基准 model 只维护元素顺序，排序在 picker 里做）。
    return findBreadcrumbPath(model->roots(), m_editor->currentLine(), shown);
}

QList<BreadcrumbsItem> BreadcrumbsModel::getElements() const
{
    const QString mode = configString(QStringLiteral("breadcrumbs.symbolPath"), QStringLiteral("on"));
    if (mode == QLatin1String("off"))
        return {};
    QList<BreadcrumbsItem> items = toBreadcrumbsItems(symbolPath());
    if (mode == QLatin1String("last") && !items.isEmpty())
        items = QList<BreadcrumbsItem>{items.last()};
    return items;
}

bool BreadcrumbsModel::hasSymbols() const { return !getElements().isEmpty(); }

} // namespace nextpilot::plotscope::scintillaeditor
