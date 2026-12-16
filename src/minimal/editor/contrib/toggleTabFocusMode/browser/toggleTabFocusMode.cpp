#include "editor/contrib/toggleTabFocusMode/browser/toggleTabFocusMode.h"

#include "editor/browser/config/tabFocus.h"
#include "editor/browser/editorExtensions.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"

namespace nextpilot::plotscope::editor {

namespace {
using scintillaeditor::ScintillaEditorWidget;

// 对位 ToggleTabFocusModeAction（toggleTabFocusMode.ts:13）。
class ToggleTabFocusModeAction final : public EditorAction
{
public:
    ToggleTabFocusModeAction()
        : EditorAction(
              {QStringLiteral("editor.action.toggleTabFocusMode"), QStringLiteral("Toggle Tab Key Moves Focus")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *, const QVariantMap &) override
    {
        // 对位 :35-36：TabFocus.setTabFocusMode(!getTabFocusMode())（载体差异 3：播报不承载）。
        TabFocus::setTabFocusMode(!TabFocus::getTabFocusMode());
        return QVariant();
    }
};

class ToggleTabFocusModeRegistrar
{
public:
    ToggleTabFocusModeRegistrar()
    {
        static ToggleTabFocusModeAction toggle;
        registerEditorAction(&toggle);
    }
};

const ToggleTabFocusModeRegistrar s_toggleTabFocusModeRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor
