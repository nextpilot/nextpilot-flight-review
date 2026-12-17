// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/dropOrPasteInto/browser/postEditWidget.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::dropOrPasteInto_browser_postEditWidget {

struct EditSet;
struct ShowCommand;
template <typename T> class PostEditWidget;
template <typename T> class PostEditWidgetManager;

// 对位 dropOrPasteInto/browser/postEditWidget.ts :35 interface EditSet
struct EditSet
{
    double activeEditIndex;
    std::vector<std::any> allEdits;
};

// 对位 dropOrPasteInto/browser/postEditWidget.ts :40 interface ShowCommand
struct ShowCommand
{
    QString id;
    QString label;
};

// 对位 dropOrPasteInto/browser/postEditWidget.ts :45 class PostEditWidget
template <typename T> class PostEditWidget
{
public:
    std::any editSession;
    std::any visibleContext;
    std::any typeId;
    std::any editor;
    std::any showCommand;
    std::any range;
    std::any edits;
    std::function<void()> onSelectNewEdit;
    std::any additionalActions;
    std::any editSessionOwner;
    std::any supportIcons;
    std::any position;
    std::any preference;
    std::any kind;
    std::any item;
    std::any label;
    std::any disabled;
    std::any canPreview;
    std::any group;
    std::function<void()> onHide;
    std::function<void()> onSelect;
    std::any id;
    std::function<void()> getAdditionalActions;
    std::any options;
};

// 对位 dropOrPasteInto/browser/postEditWidget.ts :156 class PostEditWidgetManager
template <typename T> class PostEditWidgetManager
{
public:
    std::any id;
    std::any editor;
    std::any visibleContext;
    std::any showCommand;
    std::function<void()> getAdditionalActions;
    std::any range;
    std::any options;
};

} // namespace nextpilot::plotscope::editor::dropOrPasteInto_browser_postEditWidget
