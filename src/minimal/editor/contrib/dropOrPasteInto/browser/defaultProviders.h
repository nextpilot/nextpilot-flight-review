// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/dropOrPasteInto/browser/defaultProviders.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::dropOrPasteInto_browser_defaultProviders {

class SimplePasteAndDropProvider;
class DefaultTextPasteOrDropEditProvider;
class PathProvider;
class RelativePathProvider;
class PasteHtmlProvider;
class DefaultDropProvidersFeature;
class DefaultPasteProvidersFeature;

// 对位 dropOrPasteInto/browser/defaultProviders.ts :25 class SimplePasteAndDropProvider
class SimplePasteAndDropProvider
{
public:
    std::any kind;
    std::vector<std::any> providedDropEditKinds;
    std::vector<std::any> providedPasteEditKinds;
    std::any edits;
};

// 对位 dropOrPasteInto/browser/defaultProviders.ts :67 class DefaultTextPasteOrDropEditProvider
class DefaultTextPasteOrDropEditProvider
{
public:
    std::any handledMimeType;
    std::any title;
    std::any kind;
    std::any insertText;
    std::any edits;
    std::any yieldTo;
};

// 对位 dropOrPasteInto/browser/defaultProviders.ts :101 class PathProvider
class PathProvider
{
public:
    std::any handledMimeType;
    std::any title;
    std::any kind;
    std::any insertText;
    std::any edits;
    std::any yieldTo;
};

// 对位 dropOrPasteInto/browser/defaultProviders.ts :150 class RelativePathProvider
class RelativePathProvider
{
public:
    std::any handledMimeType;
    std::any insertText;
    std::any title;
    std::any kind;
};

// 对位 dropOrPasteInto/browser/defaultProviders.ts :187 class PasteHtmlProvider
class PasteHtmlProvider
{
public:
    std::any edits;
    std::any insertText;
    std::any yieldTo;
    std::any title;
    std::any kind;
};

// 对位 dropOrPasteInto/browser/defaultProviders.ts :240 class DefaultDropProvidersFeature
class DefaultDropProvidersFeature
{
public:
    // 行为由对位基准承载
};

// 对位 dropOrPasteInto/browser/defaultProviders.ts :253 class DefaultPasteProvidersFeature
class DefaultPasteProvidersFeature
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::dropOrPasteInto_browser_defaultProviders
