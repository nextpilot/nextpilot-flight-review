#include "breakpointEditorContribution.h"

#include "editor/browser/editorBrowser.h"

#include "workbench/contrib/debug/common/debug.h"

namespace nextpilot::plotscope::workbench {

namespace {

// 对位 debugIcons.ts:50/51 `registerIcon('debug-breakpoint' | 'debug-stackframe')` 经
// ThemeIcon.asClassName 得到的类名（`codicon codicon-<id>`）。基准用它指 CSS 图标，
// 本仓无图标字体，类名原样下推，图元由承载层按类名映射（载体内详）。
// 函数内 static（而非命名空间级 const QString）：QString 构造可能抛异常，命名空间级
// 静态初始化无法捕获会被 tidy 的 bugprone-throwing-static-initialization 报出；函数内
// static 首次调用才构造，规避该告警（同 layout.cpp 的 kFileTypePrefix 写法）。
const QString &breakpointGlyphClass()
{
    static const QString value = QStringLiteral("codicon codicon-debug-breakpoint");
    return value;
}
const QString &stackFrameGlyphClass()
{
    static const QString value = QStringLiteral("codicon codicon-debug-stackframe");
    return value;
}

// 对位 callStackEditorContribution.ts:37-46 TOP_STACK_FRAME_MARGIN：glyph margin 单行图元
// （基准用独立装饰，避免多行语句每行都挂图元）。
editor::IModelDecorationOptions stackFrameMarginOptions()
{
    editor::IModelDecorationOptions options;
    options.description = QStringLiteral("top-stack-frame-margin");
    options.glyphMarginClassName = stackFrameGlyphClass();
    options.stickiness = editor::TrackedRangeStickiness::NeverGrowsWhenTypingAtEdges;
    return options;
}

// 对位 callStackEditorContribution.ts:53-58 TOP_STACK_FRAME_DECORATION：整行背景（类名 `debug-top-stack-frame-line`）。
editor::IModelDecorationOptions stackFrameLineOptions()
{
    editor::IModelDecorationOptions options;
    options.description = QStringLiteral("top-stack-frame-decoration");
    options.isWholeLine = true;
    options.className = QStringLiteral("debug-top-stack-frame-line");
    options.stickiness = editor::TrackedRangeStickiness::NeverGrowsWhenTypingAtEdges;
    return options;
}

// 对位 breakpointEditorContribution.ts:139/144-150 getBreakpointDecorationOptions 的载体子集：
// glyph 图元类名 + 贴边策略（hover 文案/overviewRuler/inline 占位不在本单元）。
editor::IModelDecorationOptions breakpointOptions()
{
    editor::IModelDecorationOptions options;
    options.description = QStringLiteral("breakpoint-decoration");
    options.glyphMarginClassName = breakpointGlyphClass();
    options.stickiness = editor::TrackedRangeStickiness::NeverGrowsWhenTypingAtEdges;
    return options;
}

editor::IModelDeltaDecoration lineDecoration(int lineNumber, const editor::IModelDecorationOptions &options)
{
    editor::IModelDeltaDecoration delta;
    delta.range = editor::core::Range(lineNumber, 1, lineNumber, 1);
    delta.options = options;
    return delta;
}

} // namespace

BreakpointEditorContribution::BreakpointEditorContribution(editor::ICodeEditor *editor, QObject *parent)
    : QObject(parent), m_editor(editor)
{
    // 编辑器不认识断点，贡献侧订阅 ICodeEditor.onMouseDown 契约事件后增删断点。
    if (m_editor)
        m_disposables.add(
            m_editor->onMouseDown([this](const editor::IEditorMouseEvent &event) { handleMouseDown(event); }));
}

BreakpointEditorContribution::~BreakpointEditorContribution()
{
    // 对位 Disposable：析构兜底走显式清理。
    dispose();
}

void BreakpointEditorContribution::dispose()
{
    // 对位 IEditorContribution.dispose（editorCommon.ts:587）：断开模型监听、清空装饰（幂等）。
    m_disposables.dispose();
    QObject::disconnect(m_breakpointsConnection);
    QObject::disconnect(m_debugLineConnection);
    if (m_editor)
    {
        m_editor->deltaDecorations(m_breakpointDecorationIds, {});
        m_editor->deltaDecorations(m_currentLineDecorationIds, {});
    }
    m_breakpointDecorationIds.clear();
    m_currentLineDecorationIds.clear();
    m_editor = nullptr; // 置空宿主引用：二次调用（析构兜底）不触碰半析构编辑器
    m_debug = nullptr;
}

void BreakpointEditorContribution::attach(IDebugService *debug)
{
    if (m_debug)
    {
        QObject::disconnect(m_breakpointsConnection);
        QObject::disconnect(m_debugLineConnection);
    }
    m_debug = debug;
    if (m_debug)
    {
        m_breakpointsConnection = QObject::connect(&m_debug->getModel(), &DebugModel::didChangeBreakpoints, this,
                                                   &BreakpointEditorContribution::refreshBreakpoints);
        m_debugLineConnection = QObject::connect(&m_debug->getModel(), &DebugModel::didChangeDebugLine, this,
                                                 &BreakpointEditorContribution::refreshDebugLine);
    }
    refreshBreakpoints();
    refreshDebugLine();
}

void BreakpointEditorContribution::refreshBreakpoints()
{
    // 对位 BreakpointEditorContribution.setDecorations()：从 DebugModel 取本 uri 断点投放 glyph 装饰
    // （`glyphMarginClassName` 指断点图标类，由承载层渲染到 glyph margin）。
    if (!m_editor)
        return;
    QList<editor::IModelDeltaDecoration> decorations;
    if (m_debug)
    {
        const auto bps = m_debug->getModel().getBreakpoints({m_editor->modelUri()});
        for (const auto &bp : bps)
        {
            if (bp.lineNumber >= 1)
                decorations.append(lineDecoration(bp.lineNumber, breakpointOptions()));
        }
    }
    m_breakpointDecorationIds = m_editor->deltaDecorations(m_breakpointDecorationIds, decorations);
}

void BreakpointEditorContribution::refreshDebugLine()
{
    // 对位 DebugEditorContribution 的 current-line decoration：暂停行状态在 DebugModel，按本 uri 取，
    // 投放整行背景 + glyph 装饰（TOP_STACK_FRAME_DECORATION）。
    if (!m_editor)
        return;
    QList<editor::IModelDeltaDecoration> decorations;
    if (m_debug)
    {
        const int line = m_debug->getModel().debugLine(m_editor->modelUri());
        if (line > 0)
        {
            decorations.append(lineDecoration(line, stackFrameMarginOptions()));
            decorations.append(lineDecoration(line, stackFrameLineOptions()));
        }
    }
    m_currentLineDecorationIds = m_editor->deltaDecorations(m_currentLineDecorationIds, decorations);
}

bool BreakpointEditorContribution::handleMouseDown(const editor::IEditorMouseEvent &event)
{
    // 对位 VSCode BreakpointEditorContribution.onMouseDown：仅 glyph margin 命中时增删断点。
    const auto *margin = std::get_if<editor::IMouseTargetMargin>(&event.target);
    if (!margin || margin->type != editor::MouseTargetType::GUTTER_GLYPH_MARGIN || !margin->position)
        return false;
    if (!m_debug || !m_editor)
        return true;
    const QString uri = m_editor->modelUri();
    const int line1 = margin->position->lineNumber; // 契约事件已给 1 基行号
    const auto existing = m_debug->getModel().getBreakpoints({uri, line1});
    if (!existing.isEmpty())
    {
        for (const Breakpoint &bp : existing)
            m_debug->removeBreakpoints(bp.id);
    }
    else if (m_debug->canSetBreakpointsIn(m_editor->hasModel()))
    {
        m_debug->addBreakpoints(uri, {line1});
    }
    return true;
}

} // namespace nextpilot::plotscope::workbench
