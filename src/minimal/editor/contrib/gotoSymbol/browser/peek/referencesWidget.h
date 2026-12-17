// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/gotoSymbol/browser/peek/referencesWidget.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::gotoSymbol_browser_peek_referencesWidget {

class DecorationsManager;
class LayoutData;
struct SelectionEvent;
class ReferencesTree;
class ReferencesDragAndDrop;
class ReferenceWidget;

// 对位 gotoSymbol/browser/peek/referencesWidget.ts :42 class DecorationsManager
class DecorationsManager
{
public:
    std::any description;
    std::any stickiness;
    std::any className;
    std::any range;
    std::any options;
};

// 对位 gotoSymbol/browser/peek/referencesWidget.ts :166 class LayoutData
class LayoutData
{
public:
    std::any ratio;
    std::any heightInLines;
    QString kind;
    QString source;
    std::optional<std::any> element;
    std::optional<std::any> model;
    std::optional<std::any> decorationsManager;
    std::any editor;
    std::any defaultTreeKeyboardSupport;
    std::any layoutData;
    std::any arrowColor;
    std::any frameColor;
    std::any headerBackgroundColor;
    std::any primaryHeadingColor;
    std::any secondaryHeadingColor;
    std::any scrollBeyondLastLine;
    std::any scrollbar;
    std::any verticalScrollbarSize;
    std::any horizontal;
    std::any useShadows;
    std::any verticalHasArrows;
    std::any horizontalHasArrows;
    std::any alwaysConsumeMouseWheel;
    std::any overviewRulerLanes;
    std::any fixedOverflowWidgets;
    std::any minimap;
    std::any enabled;
    std::any keyboardSupport;
    std::any accessibilityProvider;
    std::any keyboardNavigationLabelProvider;
    std::any identityProvider;
    std::any openOnSingleClick;
    std::any selectionNavigation;
    std::any overrideStyles;
    std::any listBackground;
    std::any dnd;
    std::any onDidChange;
    std::any minimumSize;
    std::any maximumSize;
    std::function<void()> layout;
    std::optional<std::any> revealedReference;
};

// 对位 gotoSymbol/browser/peek/referencesWidget.ts :187 interface SelectionEvent
struct SelectionEvent
{
    QString kind;
    QString source;
    std::optional<std::any> element;
};

// 对位 gotoSymbol/browser/peek/referencesWidget.ts :193 class ReferencesTree
class ReferencesTree
{
public:
    // 行为由对位基准承载
};

// 对位 gotoSymbol/browser/peek/referencesWidget.ts :195 class ReferencesDragAndDrop
class ReferencesDragAndDrop
{
public:
    std::optional<std::any> model;
    std::optional<std::any> decorationsManager;
    std::any editor;
    std::any defaultTreeKeyboardSupport;
    std::any layoutData;
    std::any arrowColor;
    std::any frameColor;
    std::any headerBackgroundColor;
    std::any primaryHeadingColor;
    std::any secondaryHeadingColor;
    std::any element;
    std::any kind;
    std::any source;
    std::any scrollBeyondLastLine;
    std::any scrollbar;
    std::any verticalScrollbarSize;
    std::any horizontal;
    std::any useShadows;
    std::any verticalHasArrows;
    std::any horizontalHasArrows;
    std::any alwaysConsumeMouseWheel;
    std::any overviewRulerLanes;
    std::any fixedOverflowWidgets;
    std::any minimap;
    std::any enabled;
    std::any keyboardSupport;
    std::any accessibilityProvider;
    std::any keyboardNavigationLabelProvider;
    std::any identityProvider;
    std::any openOnSingleClick;
    std::any selectionNavigation;
    std::any overrideStyles;
    std::any listBackground;
    std::any dnd;
    std::any onDidChange;
    std::any minimumSize;
    std::any maximumSize;
    std::function<void()> layout;
    std::optional<std::any> revealedReference;
};

// 对位 gotoSymbol/browser/peek/referencesWidget.ts :243 class ReferenceWidget
class ReferenceWidget
{
public:
    std::optional<std::any> model;
    std::optional<std::any> decorationsManager;
    std::any editor;
    std::any defaultTreeKeyboardSupport;
    std::any layoutData;
    std::any arrowColor;
    std::any frameColor;
    std::any headerBackgroundColor;
    std::any primaryHeadingColor;
    std::any secondaryHeadingColor;
    std::any element;
    std::any kind;
    std::any source;
    std::any scrollBeyondLastLine;
    std::any scrollbar;
    std::any verticalScrollbarSize;
    std::any horizontal;
    std::any useShadows;
    std::any verticalHasArrows;
    std::any horizontalHasArrows;
    std::any alwaysConsumeMouseWheel;
    std::any overviewRulerLanes;
    std::any fixedOverflowWidgets;
    std::any minimap;
    std::any enabled;
    std::any keyboardSupport;
    std::any accessibilityProvider;
    std::any keyboardNavigationLabelProvider;
    std::any identityProvider;
    std::any openOnSingleClick;
    std::any selectionNavigation;
    std::any overrideStyles;
    std::any listBackground;
    std::any dnd;
    std::any onDidChange;
    std::any minimumSize;
    std::any maximumSize;
    std::function<void()> layout;
    std::optional<std::any> revealedReference;
};

} // namespace nextpilot::plotscope::editor::gotoSymbol_browser_peek_referencesWidget
