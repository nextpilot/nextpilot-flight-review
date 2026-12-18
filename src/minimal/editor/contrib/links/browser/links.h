#pragma once

// links.h —— 对位 VSCode `editor/contrib/links/browser/getLinks.ts` + `links.ts`
// （1.148.0）。
//
// 基准出处：getLinks.ts :23 Link（resolve 递归解析）、:66 LinksList、:100 getLinks
// （registry.ordered → provider.provideLinks）；links.ts :66 LinkDetector
// （ID 'editor.linkDetector'，:109 computeLinks 调度 + :157 computeLinksNow + 装饰/打开）、
// :557 openLinkOccurrence、:527 OpenLinkAction（'editor.action.openLink'），注册 :576-577。
//
// 载体差异（登记）：
//   1. 基准 ClickLinkGesture + 悬停下划线装饰 → gotoSymbol/link/clickLinkGesture
//      （eventFilter 承载）+ SCI indicator 槽位 9 承载；
//      debounce 不承载——同步按需计算，同差异 2。
//   2. debounce（languageFeatureDebounce 1000-4000ms）不承载——同步按需计算。
//   3. openLinkOccurrence 的 OpenerService → QDesktopServices::openUrl 承载；
//      内部 scheme（file:）走 QUrl::fromLocalFile。

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>

#include "editor/common/editorCommon.h"
#include "editor/common/languages/languageProviders.h"

namespace nextpilot::plotscope::editor {
class ICodeEditor; // 前置声明：本头仅以指针持有编辑器契约面

// 对位 getLinks.ts :23 Link：持 provider 的可解析链接。
class Link
{
public:
    Link() = default;
    Link(const ILink &link, LinkProvider *provider) : m_link(link), m_provider(provider) {}

    // 对位 getter 面。
    const ILink &raw() const { return m_link; }
    const core::IRange &range() const { return m_link.range; }
    const QString &url() const { return m_link.url; }
    const QString &tooltip() const { return m_link.tooltip; }

    // 对位 :39 resolve(token)：url 已知直接返回；否则 provider.resolveLink（递归，基准
    // :53-59 注释"recurse"）。返回 false = 基准 'missing' 拒绝路径。
    bool resolve(QString &outUrl);

private:
    ILink m_link;
    LinkProvider *m_provider = nullptr;
};

// 对位 links.ts :330 LinkOccurrence：一条 link + 其装饰 id。
// 载体差异：decoration(link, useMetaKey) 返回 IModelDeltaDecoration → QVariantMap 承载；
// _getOptions/hoverMessage 呈现面（MarkdownString）以 QString 承载。
class LinkOccurrence
{
public:
    LinkOccurrence(const Link &link, const QString &decorationId) : m_link(link), m_decorationId(decorationId) {}

    // 对位 decoration(link, useMetaKey) 静态工厂：返回 {range, options} 装饰描述。
    static QVariantMap decoration(const Link &link, bool useMetaKey);

    const Link &link() const { return m_link; }
    const QString &decorationId() const { return m_decorationId; }

private:
    Link m_link;            // 对位 link
    QString m_decorationId; // 对位 decorationId
};

// 对位 getLinks.ts :66 LinksList。
class LinksList
{
public:
    QList<Link> links;
};

// 对位 getLinks.ts :100 getLinks：按 registry 序取第一个非空 provider 结果。
bool getLinks(const OutlineTarget &target, LinksList &out);

// 对位 links.ts :66 LinkDetector（编辑器贡献，载体差异 1：按需计算面）。
// QObject 挂载：ClickLinkGesture 信号链（Ctrl 悬停装饰/点击打开，载体差异 1）。
class LinkDetector final : public QObject, public IEditorContribution
{
    Q_OBJECT
public:
public:
    static constexpr const char *ID = "editor.linkDetector"; // 对位 :67 static readonly ID

    explicit LinkDetector(editor::ICodeEditor *editor, QObject *parent = nullptr);

    // 对位 IEditorContribution.dispose：断链 + 清装饰 + 置空宿主引用（幂等）。
    void dispose() override;

    // 对位 links.ts :69 static get(editor)：按贡献 id 取。
    static LinkDetector *get(editor::ICodeEditor *editor);

    // 对位 :394 getLinkOccurrence(position)：命中给定 1 基行列的链接。
    bool getLinkOccurrence(int line1, int column1, Link &out);
    // 对位 :557 openLinkOccurrence(link, openToSide=false)：解析 → 打开。
    bool openLinkOccurrence(Link &link, QString &error); // resolve 回填语义（对位 :39 resolve 可变）

    // 对位 links.ts :503-525 updateDecorations 面（Ctrl 悬停 → 链接下划线装饰）。
    // position = Scintilla 字节偏移；-1 = 清装饰。
    void updateDecorations(int position, bool hasTriggerModifier);
    void removeDecorations();

private:
    editor::ICodeEditor *m_editor = nullptr;
    LinksList m_lastList; // 对位 activeLinksList（缓存最近一次计算结果）
    bool m_computed = false;
    bool m_hasDecorations = false;
    int m_decoratedStart = -1;
    int m_decoratedEnd = -1;
    QStringList m_linkDecorationIds; // 下划线装饰的契约 id（deltaDecorations）
};

} // namespace nextpilot::plotscope::editor
