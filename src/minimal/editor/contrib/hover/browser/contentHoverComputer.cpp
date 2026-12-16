#include "editor/contrib/hover/browser/contentHoverComputer.h"

#include "editor/contrib/hover/browser/contentHoverWidget.h"

#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

namespace {
using scintillaeditor::ScintillaEditorWidget;

OutlineTarget targetOf(ScintillaEditorWidget *editor)
{
    OutlineTarget target;
    target.uri = editor->modelUri();
    target.languageId = editor->languageId();
    target.source = editor->content();
    return target;
}

} // namespace

bool ContentHoverComputer::compute(const Range &range, ContentHoverResult &out)
{
    // 对位 contentHoverComputer.ts :60-110 computeAsync：registry ordered 全 provider 收集，
    // 命中即缓存（错误静默 = onUnexpectedExternalError 同构；载体差异 4：participant →
    // provider registry 同构承载）。
    if (!m_editor || !m_editor->hasModel())
        return false;
    const QList<HoverProvider *> providers = hoverProviderRegistry().orderedFor(m_editor->languageId());
    OutlineTarget target = targetOf(m_editor);
    QStringList contents;
    for (HoverProvider *provider : providers)
    {
        Hover hover;
        if (provider->provideHover(target, range.startLineNumber, range.startColumn, hover))
        {
            contents.append(hover.contents);
            if (hover.hasRange)
            {
                out.range = hover.range;
                out.hasRange = true;
            }
        }
    }
    if (contents.isEmpty())
        return false;
    out.contents = contents;
    return true;
}

ContentHoverController::ContentHoverController(ScintillaEditorWidget *editor)
    : m_editor(editor), m_widget(new ContentHoverWidget(editor, this))
{
    // 对位 hoverContribution 装配面（E1-C2 gap 清理补录）：dwellStart（鼠标悬停）
    // → 正文区 hover 计算 + widget 呈现；dwellEnd/margin → 清理。
    connect(editor, &ScintillaEditBase::dwellStart, this,
            [this](int x, int y) {
                if (!m_editor || !m_editor->hasModel())
                    return;
                // x 落在行号/折叠等边槽（< 正文左缘）→ glyph hover 路径（载体差异 3）。
                const long position = m_editor->send(SCI_POSITIONFROMPOINTCLOSE, x, y);
                if (position < 0)
                    return;
                const long textStart =
                    m_editor->send(SCI_POINTXFROMPOSITION, 0,
                                   m_editor->send(SCI_POSITIONFROMLINE,
                                                  m_editor->send(SCI_LINEFROMPOSITION, position)));
                const int line1 =
                    static_cast<int>(m_editor->send(SCI_LINEFROMPOSITION, position)) + 1;
                const int column1 = static_cast<int>(m_editor->send(SCI_GETCOLUMN, position)) + 1;
                Range range;
                range.startLineNumber = line1;
                range.startColumn = column1;
                range.endLineNumber = line1;
                range.endColumn = column1;
                if (showContentHover(range))
                {
                    if (x < textStart)
                        m_widget->showAtGlyph(m_lastResult.contents, x, y);
                    else
                        m_widget->showAt(m_lastResult.contents, line1, column1);
                }
            });
    connect(editor, &ScintillaEditBase::dwellEnd, this, [this]() { hideContentHover(); });
}

void ContentHoverController::dispose()
{
    // 对位 :110 dispose：隐藏 + 清宿主（幂等）。
    hideContentHover();
    m_widget->hide();
    m_editor = nullptr;
}

ContentHoverController *ContentHoverController::get(ScintillaEditorWidget *editor)
{
    return static_cast<ContentHoverController *>(editor->getContribution(QString::fromUtf8(ID)));
}

bool ContentHoverController::showContentHover(const Range &range)
{
    // 对位 :150-210 showContentHover：立即计算（HoverStartMode.Immediate），命中 →
    // 记账可见（呈现面 gap，差异 1）。
    if (!m_editor || !m_editor->hasModel())
        return false;
    ContentHoverResult result;
    if (!ContentHoverComputer(m_editor).compute(range, result))
    {
        hideContentHover();
        return false;
    }
    m_lastResult = result;
    m_visible = true;
    // 对位 widget.show（呈现面差异 1 清理补录）：dwell 挂点已定位呈现；
    // 编程路径（showContentHover 直调）由调用方决定呈现位置——此处保持记账态。
    return true;
}

void ContentHoverController::hideContentHover()
{
    // 对位 :220-240 hideContentHover。
    m_visible = false;
    m_lastResult = ContentHoverResult();
}

bool ContentHoverController::increaseVerbosity()
{
    // 对位 :370-400 increaseHoverVerbosityLevel：冗长度游标 +1（有缓存结果才有游标面）。
    if (!m_visible)
        return false;
    ++m_verbosity;
    return true;
}

bool ContentHoverController::decreaseVerbosity()
{
    // 对位 :400-430 decreaseHoverVerbosityLevel：游标 -1（下限 0）。
    if (!m_visible || m_verbosity <= 0)
        return false;
    --m_verbosity;
    return true;
}

} // namespace nextpilot::plotscope::editor
