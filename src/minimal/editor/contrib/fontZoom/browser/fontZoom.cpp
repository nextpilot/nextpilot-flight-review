#include "editor/contrib/fontZoom/browser/fontZoom.h"

#include "editor/browser/editorExtensions.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/common/config/editorZoom.h"

namespace nextpilot::plotscope::editor {

namespace {
using scintillaeditor::ScintillaEditorWidget;

// EditorFontZoomIn（fontZoom.ts:14）：'editor.action.fontZoomIn'。
class EditorFontZoomIn final : public EditorAction
{
public:
    EditorFontZoomIn()
        : EditorAction({QStringLiteral("editor.action.fontZoomIn"), QStringLiteral("Increase Editor Font Size")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *, const QVariantMap &) override
    {
        // 对位 :23：EditorZoom.setZoomLevel(getZoomLevel() + 1)。
        config::EditorZoom::instance().setZoomLevel(config::EditorZoom::instance().getZoomLevel() + 1);
        return QVariant();
    }
};

// EditorFontZoomOut（fontZoom.ts:26）：'editor.action.fontZoomOut'。
class EditorFontZoomOut final : public EditorAction
{
public:
    EditorFontZoomOut()
        : EditorAction({QStringLiteral("editor.action.fontZoomOut"), QStringLiteral("Decrease Editor Font Size")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *, const QVariantMap &) override
    {
        // 对位 :35：EditorZoom.setZoomLevel(getZoomLevel() - 1)。
        config::EditorZoom::instance().setZoomLevel(config::EditorZoom::instance().getZoomLevel() - 1);
        return QVariant();
    }
};

// EditorFontZoomReset（fontZoom.ts:38）：'editor.action.fontZoomReset'。
class EditorFontZoomReset final : public EditorAction
{
public:
    EditorFontZoomReset()
        : EditorAction({QStringLiteral("editor.action.fontZoomReset"), QStringLiteral("Reset Editor Font Size")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *, const QVariantMap &) override
    {
        // 对位 :47：EditorZoom.setZoomLevel(0)。
        config::EditorZoom::instance().setZoomLevel(0);
        return QVariant();
    }
};

class FontZoomRegistrar
{
public:
    FontZoomRegistrar()
    {
        static EditorFontZoomIn zoomIn;
        static EditorFontZoomOut zoomOut;
        static EditorFontZoomReset zoomReset;
        registerEditorAction(&zoomIn);
        registerEditorAction(&zoomOut);
        registerEditorAction(&zoomReset);
    }
};

const FontZoomRegistrar s_fontZoomRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor
