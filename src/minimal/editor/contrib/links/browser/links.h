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
//   1. 基准以 decorations + ClickLinkGesture（Ctrl 悬停高亮、点击打开）承载鼠标交互，
//      并按 debounce 调度计算；本仓编辑器无 decoration 收集/鼠标手势挂点——计算收敛为
//      按需（openLink/查询时），呈现面（悬停下划线）由 workbench 装配（登记 gap）。
//   2. debounce（languageFeatureDebounce 1000-4000ms）不承载——同步按需计算。
//   3. openLinkOccurrence 的 OpenerService → QDesktopServices::openUrl 承载；
//      内部 scheme（file:）走 QUrl::fromLocalFile。

#include <QList>
#include <QString>

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/common/editorCommon.h"
#include "editor/common/languages/languageProviders.h"

namespace nextpilot::plotscope::editor {

// 对位 getLinks.ts :23 Link：持 provider 的可解析链接。
class Link
{
public:
    Link() = default;
    Link(const ILink &link, LinkProvider *provider) : m_link(link), m_provider(provider) {}

    // 对位 getter 面。
    const ILink &raw() const { return m_link; }
    const Range &range() const { return m_link.range; }
    const QString &url() const { return m_link.url; }
    const QString &tooltip() const { return m_link.tooltip; }

    // 对位 :39 resolve(token)：url 已知直接返回；否则 provider.resolveLink（递归，基准
    // :53-59 注释"recurse"）。返回 false = 基准 'missing' 拒绝路径。
    bool resolve(QString &outUrl);

private:
    ILink m_link;
    LinkProvider *m_provider = nullptr;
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
class LinkDetector final : public IEditorContribution
{
public:
    static constexpr const char *ID = "editor.linkDetector"; // 对位 :67 static readonly ID

    explicit LinkDetector(scintillaeditor::ScintillaEditorWidget *editor);

    // 对位 IEditorContribution.dispose：本贡献无订阅面，置空宿主引用（幂等）。
    void dispose() override { m_editor = nullptr; }

    // 对位 links.ts :69 static get(editor)：按贡献 id 取。
    static LinkDetector *get(scintillaeditor::ScintillaEditorWidget *editor);

    // 对位 :394 getLinkOccurrence(position)：命中给定 1 基行列的链接。
    bool getLinkOccurrence(int line1, int column1, Link &out);
    // 对位 :557 openLinkOccurrence(link, openToSide=false)：解析 → 打开。
    bool openLinkOccurrence(Link &link, QString &error); // resolve 回填语义（对位 :39 resolve 可变）

private:
    scintillaeditor::ScintillaEditorWidget *m_editor = nullptr;
    LinksList m_lastList; // 对位 activeLinksList（缓存最近一次计算结果）
    bool m_computed = false;
};

} // namespace nextpilot::plotscope::editor
