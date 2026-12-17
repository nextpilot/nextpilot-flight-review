// 本文件对位 VSCode 1.148.0 src/vs/editor/common/viewModel/viewModelImpl.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewModel_viewModelImpl {

class ViewModel;
struct IBatchableTarget;
class ViewportStart;
class OverviewRulerDecorations;
class HiddenAreasModel;
class StableViewport;

// 对位 viewModel/viewModelImpl.ts :51 class ViewModel
class ViewModel
{
public:
    double editorId;
    std::any configuration;
    std::any model;
    std::any eventDispatcher;
    std::any onEvent;
    std::any cursorConfig;
    std::any updateConfigurationViewLineCount;
    bool hasFocus;
    std::any viewportStart;
    std::any lines;
    std::any coordinatesConverter;
    std::any viewLayout;
    std::any cursor;
    std::any decorations;
    std::any glyphLanes;
    std::any domLineBreaksComputerFactory;
    std::any monospaceLineBreaksComputerFactory;
    std::function<void()> scheduleAtNextAnimationFrame;
    std::any languageConfigurationService;
    std::any themeService;
    std::any attachedView;
    std::any transactionalTarget;
    std::any fromLineNumber;
    std::any toLineNumber;
    std::vector<std::any> previousHiddenAreas;
    std::any scrollLeft;
    std::any firstPosition;
    std::any firstPositionDeltaTop;
    std::any scrollTop;
    std::any mode;
    std::any html;
    std::any viewLineNumber;
    std::any isValid;
    std::any modelTrackedRange;
    std::any startLineDelta;
    std::any asMap;
    std::vector<std::any> asArray;
    std::vector<std::any> ranges;
    std::any viewportStartModelPosition;
};

// 对位 viewModel/viewModelImpl.ts :1301 interface IBatchableTarget
struct IBatchableTarget
{
};

// 对位 viewModel/viewModelImpl.ts :1308 class ViewportStart
class ViewportStart
{
public:
    std::any model;
    std::any viewLineNumber;
    std::any isValid;
    std::any modelTrackedRange;
    std::any startLineDelta;
};

// 对位 viewModel/viewModelImpl.ts :1360 class OverviewRulerDecorations
class OverviewRulerDecorations
{
public:
    std::any asMap;
    std::vector<std::any> asArray;
    std::vector<std::any> ranges;
    std::any viewportStartModelPosition;
    double startLineDelta;
};

// 对位 viewModel/viewModelImpl.ts :1390 class HiddenAreasModel
class HiddenAreasModel
{
public:
    std::vector<std::any> ranges;
};

// 对位 viewModel/viewModelImpl.ts :1465 class StableViewport
class StableViewport
{
public:
    std::any viewportStartModelPosition;
    double startLineDelta;
};

} // namespace nextpilot::plotscope::editor::viewModel_viewModelImpl
