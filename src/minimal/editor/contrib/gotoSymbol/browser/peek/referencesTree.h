// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/gotoSymbol/browser/peek/referencesTree.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::gotoSymbol_browser_peek_referencesTree {

class DataSource;
class Delegate;
class StringRepresentationProvider;
class IdentityProvider;
class FileReferencesTemplate;
class FileReferencesRenderer;
class OneReferenceTemplate;
class OneReferenceRenderer;
class AccessibilityProvider;

// 对位 gotoSymbol/browser/peek/referencesTree.ts :27 type TreeElement
using TreeElement = std::any;

// 对位 gotoSymbol/browser/peek/referencesTree.ts :29 class DataSource
class DataSource
{
public:
    std::any file;
    std::any badge;
    std::any container;
    std::any templateId;
    std::any label;
};

// 对位 gotoSymbol/browser/peek/referencesTree.ts :65 class Delegate
class Delegate
{
public:
    // 行为由对位基准承载
};

// 对位 gotoSymbol/browser/peek/referencesTree.ts :78 class StringRepresentationProvider
class StringRepresentationProvider
{
public:
    std::any file;
    std::any badge;
    std::any container;
    std::any templateId;
    std::any label;
};

// 对位 gotoSymbol/browser/peek/referencesTree.ts :98 class IdentityProvider
class IdentityProvider
{
public:
    // 行为由对位基准承载
};

// 对位 gotoSymbol/browser/peek/referencesTree.ts :107 class FileReferencesTemplate
class FileReferencesTemplate
{
public:
    std::any file;
    std::any badge;
    std::any container;
};

// 对位 gotoSymbol/browser/peek/referencesTree.ts :143 class FileReferencesRenderer
class FileReferencesRenderer
{
public:
    std::any templateId;
};

// 对位 gotoSymbol/browser/peek/referencesTree.ts :165 class OneReferenceTemplate
class OneReferenceTemplate
{
public:
    std::any label;
    std::any templateId;
};

// 对位 gotoSymbol/browser/peek/referencesTree.ts :195 class OneReferenceRenderer
class OneReferenceRenderer
{
public:
    std::any templateId;
};

// 对位 gotoSymbol/browser/peek/referencesTree.ts :215 class AccessibilityProvider
class AccessibilityProvider
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::gotoSymbol_browser_peek_referencesTree
