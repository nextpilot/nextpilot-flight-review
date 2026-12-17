// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/links/browser/getLinks.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::links_browser_getLinks {

class Link;
class LinksList;

// 对位 links/browser/getLinks.ts :20 class Link
class Link
{
public:
    std::any link;
    std::any provider;
    std::any range;
    std::any url;
    std::any tooltip;
    std::vector<std::any> links;
    std::any disposables;
};

// 对位 links/browser/getLinks.ts :71 class LinksList
class LinksList
{
public:
    std::vector<std::any> links;
    std::any disposables;
};

} // namespace nextpilot::plotscope::editor::links_browser_getLinks
