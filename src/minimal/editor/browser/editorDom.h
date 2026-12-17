// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/editorDom.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::editorDom {

class PageCoordinates;
class ClientCoordinates;
class EditorPagePosition;
class CoordinatesRelativeToEditor;
class EditorMouseEvent;
class EditorMouseEventFactory;
class EditorPointerEventFactory;
class GlobalEditorPointerMoveMonitor;
class DynamicCssRules;
struct ClassNameReference;
struct CssProperties;
class RefCountedCssRule;

// 对位 editorDom.ts :19 class PageCoordinates
class PageCoordinates
{
public:
    std::any pageCoordinatesBrand;
    std::any x;
    double y;
};

// 对位 editorDom.ts :39 class ClientCoordinates
class ClientCoordinates
{
public:
    std::any clientCoordinatesBrand;
    std::any clientX;
    double clientY;
};

// 对位 editorDom.ts :55 class EditorPagePosition
class EditorPagePosition
{
public:
    std::any editorPagePositionBrand;
    std::any x;
    std::any y;
    std::any width;
    double height;
};

// 对位 editorDom.ts :72 class CoordinatesRelativeToEditor
class CoordinatesRelativeToEditor
{
public:
    std::any positionRelativeToEditorBrand;
    std::any x;
    double y;
};

// 对位 editorDom.ts :81 function createEditorPagePosition
inline std::any createEditorPagePosition() { return {}; }

// 对位 editorDom.ts :86 function createCoordinatesRelativeToEditor
inline std::any createCoordinatesRelativeToEditor() { return {}; }

// 对位 editorDom.ts :105 class EditorMouseEvent
class EditorMouseEvent
{
public:
    std::any editorMouseEventBrand;
    bool isFromPointerCapture;
    std::any pos;
    std::any editorPos;
    std::any relativePos;
    std::any editorViewDomNode;
};

// 对位 editorDom.ts :149 class EditorMouseEventFactory
class EditorMouseEventFactory
{
public:
    std::any editorViewDomNode;
};

// 对位 editorDom.ts :196 class EditorPointerEventFactory
class EditorPointerEventFactory
{
public:
    std::any editorViewDomNode;
};

// 对位 editorDom.ts :231 class GlobalEditorPointerMoveMonitor
class GlobalEditorPointerMoveMonitor
{
public:
    std::any editorViewDomNode;
    std::any globalPointerMoveMonitor;
    std::any keydownListener;
    std::any initialElement;
    std::any pointerId;
    std::any initialButtons;
    std::function<void()> pointerMoveCallback;
    std::function<void()> onStopCallback;
    std::any editor;
    std::any className;
    std::function<void()> dispose;
    std::optional<QString> border;
    std::optional<std::any> borderColor;
    std::optional<QString> borderRadius;
    std::optional<QString> fontStyle;
    std::optional<QString> fontWeight;
    std::optional<QString> fontSize;
    std::optional<QString> fontFamily;
    std::optional<QString> unicodeBidi;
    std::optional<QString> textDecoration;
    std::optional<std::any> color;
    std::optional<std::any> backgroundColor;
    std::optional<QString> opacity;
    std::optional<QString> verticalAlign;
    std::optional<QString> cursor;
    std::optional<QString> margin;
    std::optional<QString> padding;
    std::optional<QString> width;
    std::optional<QString> height;
    std::optional<QString> display;
    std::any referenceCount;
    std::any styleElement;
    std::any styleElementDisposables;
    std::any key;
    std::any containerElement;
    std::any properties;
};

// 对位 editorDom.ts :288 class DynamicCssRules
class DynamicCssRules
{
public:
    std::any editor;
    std::any className;
    std::function<void()> dispose;
    std::optional<QString> border;
    std::optional<std::any> borderColor;
    std::optional<QString> borderRadius;
    std::optional<QString> fontStyle;
    std::optional<QString> fontWeight;
    std::optional<QString> fontSize;
    std::optional<QString> fontFamily;
    std::optional<QString> unicodeBidi;
    std::optional<QString> textDecoration;
    std::optional<std::any> color;
    std::optional<std::any> backgroundColor;
    std::optional<QString> opacity;
    std::optional<QString> verticalAlign;
    std::optional<QString> cursor;
    std::optional<QString> margin;
    std::optional<QString> padding;
    std::optional<QString> width;
    std::optional<QString> height;
    std::optional<QString> display;
    std::any referenceCount;
    std::any styleElement;
    std::any styleElementDisposables;
    std::any key;
    std::any containerElement;
    std::any properties;
};

// 对位 editorDom.ts :348 interface ClassNameReference
struct ClassNameReference
{
    QString className;
};

// 对位 editorDom.ts :352 interface CssProperties
struct CssProperties
{
    std::optional<QString> border;
    std::optional<std::any> borderColor;
    std::optional<QString> borderRadius;
    std::optional<QString> fontStyle;
    std::optional<QString> fontWeight;
    std::optional<QString> fontSize;
    std::optional<QString> fontFamily;
    std::optional<QString> unicodeBidi;
    std::optional<QString> textDecoration;
    std::optional<std::any> color;
    std::optional<std::any> backgroundColor;
    std::optional<QString> opacity;
    std::optional<QString> verticalAlign;
    std::optional<QString> cursor;
    std::optional<QString> margin;
    std::optional<QString> padding;
    std::optional<QString> width;
    std::optional<QString> height;
    std::optional<QString> display;
};

// 对位 editorDom.ts :374 class RefCountedCssRule
class RefCountedCssRule
{
public:
    std::any referenceCount;
    std::any styleElement;
    std::any styleElementDisposables;
    std::any key;
    std::any className;
    std::any containerElement;
    std::any properties;
};

} // namespace nextpilot::plotscope::editor::editorDom
