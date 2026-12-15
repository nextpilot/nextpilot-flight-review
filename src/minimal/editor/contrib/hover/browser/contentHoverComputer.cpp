#include "editor/contrib/hover/browser/contentHoverComputer.h"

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

ContentHoverController::ContentHoverController(ScintillaEditorWidget *editor) : m_editor(editor) {}

void ContentHoverController::dispose()
{
    // 对位 :110 dispose：隐藏 + 清宿主（幂等）。
    hideContentHover();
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
