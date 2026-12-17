// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/widget/multiDiffEditor/virtualizedItemManager.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::widget_multiDiffEditor_virtualizedItemManager {

struct IVirtualizedItemBindingContext;
struct IVirtualizedItemBinding;
template <typename TItem> class VirtualizedItemBinding;
struct IVirtualizedItemTemplate;
template <typename TItem, typename TBinding> class VirtualizedItemTemplate;
struct IVirtualizedItemDelegate;
template <typename TItem, typename TBinding> class VirtualizedItemManager;
template <typename TItem, typename TBinding> class ManagedVirtualizedItem;
template <typename TItem, typename TBinding> class VirtualizedTemplatePool;

// 对位 widget/multiDiffEditor/virtualizedItemManager.ts :13 interface IVirtualizedItemBindingContext
struct IVirtualizedItemBindingContext
{
    double initialSize;
};

// 对位 widget/multiDiffEditor/virtualizedItemManager.ts :18 interface IVirtualizedItemBinding
struct IVirtualizedItemBinding
{
    std::any item;
    std::any size;
    std::any maxScroll;
    std::any shouldKeepAlive;
    std::any onDidDispose;
};

// 对位 widget/multiDiffEditor/virtualizedItemManager.ts :28 class VirtualizedItemBinding
template <typename TItem> class VirtualizedItemBinding
{
public:
    // 行为由对位基准承载
};

// 对位 widget/multiDiffEditor/virtualizedItemManager.ts :51 interface IVirtualizedItemTemplate
struct IVirtualizedItemTemplate
{
    std::any currentBinding;
};

// 对位 widget/multiDiffEditor/virtualizedItemManager.ts :56 class VirtualizedItemTemplate
template <typename TItem, typename TBinding> class VirtualizedItemTemplate
{
public:
    std::any currentBinding;
};

// 对位 widget/multiDiffEditor/virtualizedItemManager.ts :86 interface IVirtualizedItemDelegate
struct IVirtualizedItemDelegate
{
};

// 对位 widget/multiDiffEditor/virtualizedItemManager.ts :95 class VirtualizedItemManager
template <typename TItem, typename TBinding> class VirtualizedItemManager
{
public:
    std::any virtualizedItems;
    std::any items;
    std::any context;
    std::any delegate;
};

// 对位 widget/multiDiffEditor/virtualizedItemManager.ts :131 class ManagedVirtualizedItem
template <typename TItem, typename TBinding> class ManagedVirtualizedItem
{
public:
    std::any lastRender;
    std::any item;
    std::any manager;
    std::any delegate;
    std::any initialSize;
    std::function<void()> runWithScrollAnchor;
};

// 对位 widget/multiDiffEditor/virtualizedItemManager.ts :252 class VirtualizedTemplatePool
template <typename TItem, typename TBinding> class VirtualizedTemplatePool
{
public:
    std::any object;
    std::function<void()> dispose;
};

} // namespace nextpilot::plotscope::editor::widget_multiDiffEditor_virtualizedItemManager
