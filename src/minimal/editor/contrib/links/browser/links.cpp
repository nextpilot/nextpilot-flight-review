#include "editor/contrib/links/browser/links.h"

#include "editor/browser/editorExtensions.h"
#include "editor/contrib/gotoSymbol/browser/link/clickLinkGesture.h"

#include <QDesktopServices>
#include <QRegularExpression>
#include <QUrl>

namespace nextpilot::plotscope::editor {

// 对位 links.ts :332 LinkOccurrence.decoration：{range, options} 装饰描述。
// 载体差异：IModelDeltaDecoration → QVariantMap{range, hoverMessage, className, useMetaKey}。
QVariantMap LinkOccurrence::decoration(const Link &link, bool useMetaKey)
{
    QVariantMap result;
    result.insert(QStringLiteral("range"), QVariant::fromValue(link.range()));
    result.insert(QStringLiteral("hoverMessage"), link.tooltip());
    result.insert(QStringLiteral("useMetaKey"), useMetaKey);
    return result;
}

namespace {
using editor::ICodeEditor;

OutlineTarget targetOf(editor::ICodeEditor *editor)
{
    OutlineTarget target;
    target.uri = editor->modelUri();
    target.languageId = editor->languageId();
    target.source = editor->getModel()->getValue().toUtf8();
    return target;
}

// 1 基行列 → 文档字节偏移（对位基准 model.getOffsetAt）。
int posOf(editor::ICodeEditor *editor, int line1, int column1)
{
    return editor->getModel()->getOffsetAt(core::Position(line1, column1));
}

} // namespace

bool Link::resolve(QString &outUrl)
{
    // 对位 getLinks.ts :39-63 resolve：url 已知直接返回；否则 provider.resolveLink
    // 命中后回填并递归；未实现/未命中 = 基准 'missing' 拒绝。
    if (m_link.hasUrl)
    {
        outUrl = m_link.url;
        return true;
    }
    if (m_provider)
    {
        ILink updated = m_link;
        if (m_provider->resolveLink(updated) && updated.hasUrl)
        {
            m_link = updated;
            outUrl = m_link.url;
            return true;
        }
    }
    return false;
}

bool getLinks(const OutlineTarget &target, LinksList &out)
{
    // 对位 getLinks.ts :100-140 getLinks：registry 序（后注册优先）逐 provider 请求，
    // 第一个非空结果即返回（基准 first(orderedByScore, result => !!result && nonEmpty)）。
    const QList<LinkProvider *> providers = linkProviderRegistry().orderedFor(target.languageId);
    for (LinkProvider *provider : providers)
    {
        const ILinksList list = provider->provideLinks(target);
        if (!list.links.isEmpty())
        {
            out.links.clear();
            for (const ILink &link : list.links)
                out.links.append(Link(link, provider));
            return true;
        }
    }
    out.links.clear();
    return false;
}

LinkDetector::LinkDetector(editor::ICodeEditor *editor, QObject *parent) : QObject(parent), m_editor(editor)
{
    // 对位 links.ts :81-90 构造：ClickLinkGesture 装配——悬停装饰 + Ctrl+click 打开
    // （载体差异 1）。
    auto *gesture = new ClickLinkGesture(editor, this);
    connect(gesture, &ClickLinkGesture::onMouseMoveOrRelevantKeyDown, this,
            [this](const ClickLinkMouseEvent &e) { updateDecorations(e.position, e.hasTriggerModifier); });
    connect(gesture, &ClickLinkGesture::onExecute, this, [this](const ClickLinkMouseEvent &e) {
        if (e.position < 0 || !m_editor->hasModel())
            return;
        // 对位基准 onEditorMouseUp → getLinkOccurrence(mouseEvent.target.position)：
        // 字节位经契约 getPositionAt 换 1 基行列（清零 SCI_LINEFROMPOSITION / SCI_GETCOLUMN）。
        const core::Position hit = m_editor->getModel()->getPositionAt(e.position);
        Link link;
        if (!getLinkOccurrence(hit.lineNumber, hit.column, link))
            return;
        QString error;
        openLinkOccurrence(link, error);
        removeDecorations();
    });
    connect(gesture, &ClickLinkGesture::onCancel, this, [this]() { removeDecorations(); });
}

void LinkDetector::dispose()
{
    removeDecorations();
    m_editor = nullptr;
}

void LinkDetector::updateDecorations(int position, bool hasTriggerModifier)
{
    // 对位 links.ts :503-525 updateDecorations：Ctrl 悬停 → 命中链接 → 下划线装饰。
    if (!m_editor || !m_editor->hasModel() || position < 0 || !hasTriggerModifier)
    {
        removeDecorations();
        return;
    }
    // 对位基准 _onEditorMouseMove → getLinkOccurrence(target.position)：字节位经契约
    // getPositionAt 换 1 基行列（清零 SCI_LINEFROMPOSITION / SCI_GETCOLUMN）。
    const core::Position hit = m_editor->getModel()->getPositionAt(position);
    Link link;
    if (!getLinkOccurrence(hit.lineNumber, hit.column, link))
    {
        removeDecorations();
        return;
    }
    const core::IRange &r = link.range();
    const int start = posOf(m_editor, r.startLineNumber, r.startColumn);
    const int end = posOf(m_editor, r.endLineNumber, r.endColumn);
    if (start == m_decoratedStart && end == m_decoratedEnd && m_hasDecorations)
        return; // 同链接已装饰（基准装饰漂移记账面）
    removeDecorations();
    // 对位 links.ts 下划线装饰：经 ICodeEditor 契约投放 className 装饰（不暴露 indicator 槽号）。
    editor::IModelDeltaDecoration deco;
    deco.range = core::Range(r.startLineNumber, r.startColumn, r.endLineNumber, r.endColumn);
    deco.options.className = QStringLiteral("detected-link");
    m_linkDecorationIds = m_editor->deltaDecorations(m_linkDecorationIds, {deco});
    m_decoratedStart = start;
    m_decoratedEnd = end;
    m_hasDecorations = true;
}

void LinkDetector::removeDecorations()
{
    // 对位基准 removeDecorations（装饰收集清理）。dispose 幂等（宿主已置空即静默返回）。
    if (!m_editor)
        return;
    if (!m_linkDecorationIds.isEmpty())
        m_linkDecorationIds = m_editor->deltaDecorations(m_linkDecorationIds, {});
    m_hasDecorations = false;
    m_decoratedStart = -1;
    m_decoratedEnd = -1;
}

LinkDetector *LinkDetector::get(editor::ICodeEditor *editor)
{
    // 对位 links.ts :69 static get：编辑器贡献 id 查找。
    return static_cast<LinkDetector *>(editor->getContribution(QString::fromUtf8(ID)));
}

bool LinkDetector::getLinkOccurrence(int line1, int column1, Link &out)
{
    // 对位 links.ts :394 getLinkOccurrence：缓存列表中包含给定位置的链接。
    if (!m_computed)
    {
        getLinks(targetOf(m_editor), m_lastList);
        m_computed = true;
    }
    for (const Link &link : m_lastList.links)
    {
        const core::IRange &r = link.range();
        const int start = posOf(m_editor, r.startLineNumber, r.startColumn);
        const int end = posOf(m_editor, r.endLineNumber, r.endColumn);
        const int pos = posOf(m_editor, line1, column1);
        if (pos >= start && pos <= end)
        {
            out = link;
            return true;
        }
    }
    return false;
}

bool LinkDetector::openLinkOccurrence(Link &link, QString &error)
{
    // 对位 links.ts :557-580 openLinkOccurrence：resolve → opener。
    QString url;
    if (!link.resolve(url))
    {
        error = QStringLiteral("missing");
        return false;
    }
    // 载体差异 3：OpenerService → QDesktopServices（file: 走本地路径）。
    const QUrl parsed(url);
    if (parsed.scheme() == QStringLiteral("file"))
        return QDesktopServices::openUrl(QUrl::fromLocalFile(parsed.toLocalFile()));
    return QDesktopServices::openUrl(parsed);
}

namespace {

// 对位 links.ts :527-565 OpenLinkAction（'editor.action.openLink'，"Open Link"）。
class OpenLinkAction final : public EditorAction
{
public:
    OpenLinkAction() : EditorAction({QStringLiteral("editor.action.openLink"), QStringLiteral("Open Link")}) {}
    QVariant run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &) override
    {
        // 对位 :539-553 run：贡献实例 getLinkOccurrence（选区末端）→ 打开。
        LinkDetector *detector = LinkDetector::get(editor);
        if (!detector || !editor->hasModel())
            return QVariant();
        Link link;
        if (!detector->getLinkOccurrence(editor->currentLine(), editor->currentColumn(), link))
            return QVariant();
        QString error;
        detector->openLinkOccurrence(link, error);
        return QVariant();
    }
};

struct LinksRegistrar
{
    LinksRegistrar()
    {
        static OpenLinkAction openLink;
        registerEditorAction(&openLink);
        // 对位 :576 registerEditorContribution(LinkDetector.ID, LinkDetector, AfterFirstRender)。
        registerEditorContribution(
            QString::fromUtf8(LinkDetector::ID),
            [](editor::ICodeEditor *editor) -> IEditorContribution * { return new LinkDetector(editor); },
            EditorContributionInstantiation::AfterFirstRender);
    }
};

const LinksRegistrar s_linksRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor
