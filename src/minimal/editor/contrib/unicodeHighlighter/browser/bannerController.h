// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/unicodeHighlighter/browser/bannerController.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::unicodeHighlighter_browser_bannerController {

class BannerController;
class Banner;
struct IBannerItem;

// 对位 unicodeHighlighter/browser/bannerController.ts :21 class BannerController
class BannerController
{
public:
    std::any banner;
    std::any editor;
    std::function<void()> onClose;
};

// 对位 unicodeHighlighter/browser/bannerController.ts :51 class Banner
class Banner
{
public:
    std::any element;
    std::any messageActionsContainer;
    std::any actionBar;
    QString id;
    std::any icon;
    std::any message;
    std::optional<std::vector<std::any>> actions;
    std::optional<QString> ariaLabel;
    std::optional<std::function<void()>> onClose;
};

// 对位 unicodeHighlighter/browser/bannerController.ts :144 interface IBannerItem
struct IBannerItem
{
    QString id;
    std::any icon;
    std::any message;
    std::optional<std::vector<std::any>> actions;
    std::optional<QString> ariaLabel;
    std::optional<std::function<void()>> onClose;
};

} // namespace nextpilot::plotscope::editor::unicodeHighlighter_browser_bannerController
