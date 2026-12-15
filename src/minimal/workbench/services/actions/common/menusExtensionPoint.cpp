#include "workbench/services/actions/common/menusExtensionPoint.h"

#include "platform/actions/common/actions.h"

namespace nextpilot::plotscope::workbench {

// 对位基准 menusExtensionPoint.ts 的 apiMenus 表（place key → MenuId）：
//   editor/title         → MenuId.EditorTitle        (menusExtensionPoint.ts:88)
//   explorer/context     → MenuId.ExplorerContext     (menusExtensionPoint.ts:82)
//   editor/title/context → MenuId.EditorTitleContext  (menusExtensionPoint.ts:93)
//   editor/context       → MenuId.EditorContext       (menusExtensionPoint.ts:66)
// 值取 MenuId 静态成员（actions.h，对位 actions.ts:114/128/141），不拼字面量。
// 同时保留本仓既有的 commandPalette / view/title / view/item/context / menubar/<pageId>，
// 确保 ps_test_contribution_parser 的既有断言不漂移。
QString menuIdForPlace(const QString &place)
{
    if (place == QLatin1String("explorer/context"))
        return MenuId::explorerContext();
    if (place == QLatin1String("editor/title"))
        return MenuId::editorTitle();
    if (place == QLatin1String("editor/title/context"))
        return MenuId::editorTitleContext();
    if (place == QLatin1String("OpenEditorsContext"))
        return MenuId::openEditorsContext();
    if (place == QLatin1String("editor/context"))
        return MenuId::editorContext();
    // 既有 place：MenuId 值保持原样（不透明化只针对新增的三个右键 place）。
    if (place == QLatin1String("commandPalette") || place == MenuId::commandPalette())
        return MenuId::commandPalette();
    if (place == QLatin1String("view/title") || place == MenuId::viewTitle())
        return MenuId::viewTitle();
    if (place == QLatin1String("view/item/context") || place == MenuId::viewItemContext())
        return MenuId::viewItemContext();
    if (place.startsWith(QLatin1String("menubar/")))
        return MenuId::menubar(place.mid(QStringLiteral("menubar/").size()));
    return QString();
}

bool isKnownMenuPlace(const QString &place) { return !menuIdForPlace(place).isEmpty(); }

QStringList knownMenuPlaces()
{
    return {QStringLiteral("commandPalette"),       QStringLiteral("editor/context"),    QStringLiteral("view/title"),
            QStringLiteral("view/item/context"),    QStringLiteral("explorer/context"),  QStringLiteral("editor/title"),
            QStringLiteral("editor/title/context"), QStringLiteral("OpenEditorsContext")};
}

} // namespace nextpilot::plotscope::workbench
