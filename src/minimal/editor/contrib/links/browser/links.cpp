#include "editor/contrib/links/browser/links.h"

#include "editor/browser/editorExtensions.h"
#include "editor/contrib/gotoSymbol/browser/link/clickLinkGesture.h"

#include <QDesktopServices>
#include <QRegularExpression>
#include <QUrl>

#include "Scintilla.h"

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
using scintillaeditor::ScintillaEditorWidget;

OutlineTarget targetOf(ScintillaEditorWidget *editor)
{
    OutlineTarget target;
    target.uri = editor->modelUri();
    target.languageId = editor->languageId();
    target.source = editor->content();
    return target;
}

// 1 基行列 → 文档字节偏移（对位基准 model.getPositionAt → SCI_POSITIONFROMLINE + 列偏移）。
int posOf(ScintillaEditorWidget *editor, int line1, int column1)
{
    return static_cast<int>(editor->positionFromLineColumn(line1, column1));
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

namespace {

// 链接悬停装饰 indicator 槽位（本仓 indicator 分配：9 = 链接悬停专用槽，登记）。
constexpr int kLinkIndicator = 9;

} // namespace

LinkDetector::LinkDetector(ScintillaEditorWidget *editor, QObject *parent) : QObject(parent), m_editor(editor)
{
    // 对位 links.ts :81-90 构造：ClickLinkGesture 装配——悬停装饰 + Ctrl+click 打开
    // （载体差异 1）。
    auto *gesture = new ClickLinkGesture(editor, this);
    connect(gesture, &ClickLinkGesture::onMouseMoveOrRelevantKeyDown, this,
            [this](const ClickLinkMouseEvent &e) { updateDecorations(e.position, e.hasTriggerModifier); });
    connect(gesture, &ClickLinkGesture::onExecute, this, [this](const ClickLinkMouseEvent &e) {
        if (e.position < 0)
            return;
        const int line1 = static_cast<int>(m_editor->send(SCI_LINEFROMPOSITION, e.position)) + 1;
        const int column1 = static_cast<int>(m_editor->send(SCI_GETCOLUMN, e.position)) + 1;
        Link link;
        if (!getLinkOccurrence(line1, column1, link))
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
    if (!m_editor || position < 0 || !hasTriggerModifier)
    {
        removeDecorations();
        return;
    }
    const int line1 = static_cast<int>(m_editor->send(SCI_LINEFROMPOSITION, position)) + 1;
    const int column1 = static_cast<int>(m_editor->send(SCI_GETCOLUMN, position)) + 1;
    Link link;
    if (!getLinkOccurrence(line1, column1, link))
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
    m_editor->send(SCI_SETINDICATORCURRENT, kLinkIndicator);
    m_editor->send(SCI_INDICSETSTYLE, kLinkIndicator, INDIC_PLAIN); // 下划线面
    m_editor->send(SCI_INDICSETFORE, kLinkIndicator, 0x4444AA);
    m_editor->send(SCI_INDICATORFILLRANGE, start, end - start);
    m_decoratedStart = start;
    m_decoratedEnd = end;
    m_hasDecorations = true;
}

void LinkDetector::removeDecorations()
{
    // 对位基准 removeDecorations（装饰收集清理）。dispose 幂等（宿主已置空即静默返回）。
    if (!m_editor)
        return;
    if (m_hasDecorations && m_decoratedStart >= 0 && m_decoratedEnd > m_decoratedStart)
    {
        m_editor->send(SCI_SETINDICATORCURRENT, kLinkIndicator);
        m_editor->send(SCI_INDICATORCLEARRANGE, m_decoratedStart, m_decoratedEnd - m_decoratedStart);
    }
    m_hasDecorations = false;
    m_decoratedStart = -1;
    m_decoratedEnd = -1;
}

LinkDetector *LinkDetector::get(ScintillaEditorWidget *editor)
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
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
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
            [](ScintillaEditorWidget *editor) -> IEditorContribution * { return new LinkDetector(editor); },
            EditorContributionInstantiation::AfterFirstRender);
    }
};

const LinksRegistrar s_linksRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor
