// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/config/editorConfiguration.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::config_editorConfiguration {

struct IEditorConstructionOptions;
class EditorConfiguration;
struct IEnvConfiguration;
class ValidatedEditorOptions;
class ComputedEditorOptions;
class EditorOptionsUtil;

// 对位 config/editorConfiguration.ts :28 interface IEditorConstructionOptions
struct IEditorConstructionOptions
{
    std::optional<std::any> dimension;
    std::optional<std::any> overflowWidgetsDomNode;
};

// 对位 config/editorConfiguration.ts :40 class EditorConfiguration
class EditorConfiguration
{
public:
    std::any onDidChange;
    std::any onDidChangeFast;
    bool isSimpleWidget;
    std::any contextMenuId;
    std::any containerObserver;
    std::any isDominatedByLongLines;
    std::any viewLineCount;
    std::any lineNumbersDigitCount;
    std::any reservedHeight;
    std::any glyphMarginDecorationLaneCount;
    double targetWindowId;
    std::any computeOptionsMemory;
    std::any rawOptions;
    std::any validatedOptions;
    std::any options;
    std::any container;
    std::any memory;
    std::any outerWidth;
    std::any outerHeight;
    std::any fontInfo;
    std::any extraEditorClassName;
    std::any emptySelectionClipboard;
    std::any pixelRatio;
    std::any tabFocusMode;
    std::any inputMode;
    std::any accessibilitySupport;
    std::any editContextSupported;
    std::vector<std::any> values;
};

// 对位 config/editorConfiguration.ts :248 interface IEnvConfiguration
struct IEnvConfiguration
{
    QString extraEditorClassName;
    double outerWidth;
    double outerHeight;
    bool emptySelectionClipboard;
    double pixelRatio;
    std::any accessibilitySupport;
    bool editContextSupported;
};

// 对位 config/editorConfiguration.ts :258 class ValidatedEditorOptions
class ValidatedEditorOptions
{
public:
    std::vector<std::any> values;
};

// 对位 config/editorConfiguration.ts :271 class ComputedEditorOptions
class ComputedEditorOptions
{
public:
    std::vector<std::any> values;
};

// 对位 config/editorConfiguration.ts :287 class EditorOptionsUtil
class EditorOptionsUtil
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::config_editorConfiguration
