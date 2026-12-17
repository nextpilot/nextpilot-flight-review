// 本文件对位 VSCode 1.148.0 src/vs/editor/common/config/editorConfiguration.ts。
#pragma once

#include "base/common/event.h"
#include "base/common/lifecycle.h"
#include "editor/common/config/editorOptions.h"
#include "editor/common/core/2d/dimension.h"
#include "platform/actions/common/actions.h"

namespace nextpilot::plotscope::editor::config {

// 对位 :18 IEditorConfiguration extends IDisposable
struct IEditorConfiguration : public base::IDisposable
{
    virtual ~IEditorConfiguration() = default;

    // 对位 :24 isSimpleWidget
    virtual bool isSimpleWidget() const = 0;
    // 对位 :29 contextMenuId
    virtual workbench::MenuId contextMenuId() const = 0;
    // 对位 :34 options
    virtual const IComputedEditorOptions &options() const = 0;
    // 对位 :39 onDidChangeFast: Event<ConfigurationChangedEvent>
    foundation::Event<ConfigurationChangedEvent> onDidChangeFast;
    // 对位 :43 onDidChange: Event<ConfigurationChangedEvent>
    foundation::Event<ConfigurationChangedEvent> onDidChange;

    // 对位 :49 getRawOptions
    virtual IEditorOptions getRawOptions() const = 0;
    // 对位 :55 updateOptions
    virtual void updateOptions(const IEditorOptions &newOptions) = 0;
    // 对位 :60 observeContainer
    virtual void observeContainer(const std::optional<base::IDimension> &dimension = std::nullopt) = 0;
    // 对位 :65 setIsDominatedByLongLines
    virtual void setIsDominatedByLongLines(bool isDominatedByLongLines) = 0;
    // 对位 :70 setModelLineCount
    virtual void setModelLineCount(int modelLineCount) = 0;
    // 对位 :75 setViewLineCount
    virtual void setViewLineCount(int viewLineCount) = 0;
    // 对位 :80 setReservedHeight
    virtual void setReservedHeight(int reservedHeight) = 0;
    // 对位 :85 setGlyphMarginDecorationLaneCount
    virtual void setGlyphMarginDecorationLaneCount(int decorationLaneCount) = 0;
};

} // namespace nextpilot::plotscope::editor::config
