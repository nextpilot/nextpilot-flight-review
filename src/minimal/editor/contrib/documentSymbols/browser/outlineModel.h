#pragma once

// outlineModel.h —— 对位 VSCode 的大纲模型。
//
// 基准出处（1.148.0 实测路径）：
//   src/vs/editor/contrib/documentSymbols/browser/outlineModel.ts
//     IOutlineModelService / OutlineModel / OutlineGroup / OutlineElement
//   （workbench/services/outline/browser/outline.ts 里是 IOutlineService/OutlineTarget，
//    不是 OutlineModel 的出处；旧注释指向该文件下的 outlineModel.ts，基准中并不存在。）
//
// 承载说明：
//   * Promise<OutlineModel> → 同步返回（承载差异）。
//   * 基准的 OutlineGroup/OutlineElement 是按"kind 分组 → 元素"的两级树；本仓 provider
//     只产顶层符号，"@ 符号"面板需要的是扁平序列，故 OutlineModel 同时暴露 roots()（层级）
//     与 asFlatList()（前序展开，等价基准 OutlineModel.asListOfDocumentSymbols()）。
//   * 缓存键按 uri，内容变了才重建（对位基准 getOrCreate 的 model 版本号语义）。

#include "editor/contrib/documentSymbols/browser/documentSymbols.h"
#include "platform/markers/common/markers.h"

#include <QByteArray>
#include <QList>
#include <QString>
#include <map>
#include <memory>

namespace nextpilot::plotscope::editor {

class OutlineModel;

// 对位基准 outlineModel.ts:26 abstract TreeElement：大纲树的元素基类（id + children + parent +
// findId/getElementById/size/empty）。C++ 承载为抽象基类，children 以按 id 索引的 map 承载；
// 元素统一存 TreeElement*（对位基准 Map<string, TreeElement>，多态指向 OutlineElement）。
class TreeElement
{
public:
    virtual ~TreeElement() = default;
    virtual const QString &id() const = 0;
    virtual std::map<QString, TreeElement *> &children() = 0;
    virtual const std::map<QString, TreeElement *> &children() const = 0;
    virtual TreeElement *parent() const = 0;

    void remove();

    static QString findId(const DocumentSymbol &candidate, const TreeElement &container);
    static QString findId(const QString &candidate, const TreeElement &container);
    static TreeElement *getElementById(const QString &id, TreeElement &element);
    static int size(const TreeElement &element);
    static bool empty(const TreeElement &element);
};

// 对位基准 outlineModel.ts:91 IOutlineMarker：大纲项的诊断标记（行列 + 严重度）。
struct IOutlineMarker
{
    int startLineNumber = 0;
    int startColumn = 0;
    int endLineNumber = 0;
    int endColumn = 0;
    markers::MarkerSeverity severity = markers::MarkerSeverity::Hint;
};

// 对位基准 outlineModel.ts:99 OutlineElement extends TreeElement：一个符号节点。
class OutlineElement : public TreeElement
{
public:
    OutlineElement(QString id, TreeElement *parent, DocumentSymbol symbol);

    const QString &id() const override { return m_id; }
    std::map<QString, TreeElement *> &children() override { return m_children; }
    const std::map<QString, TreeElement *> &children() const override { return m_children; }
    TreeElement *parent() const override { return m_parent; }

    // 对位 :101 children = new Map<string, OutlineElement>()。
    std::map<QString, TreeElement *> m_children;
    TreeElement *m_parent = nullptr;
    DocumentSymbol m_symbol; // 对位 :107 readonly symbol

private:
    QString m_id; // 对位 :104 readonly id
};

// 对位基准 outlineModel.ts:113 OutlineGroup extends TreeElement：按 kind 分组的一层。
class OutlineGroup : public TreeElement
{
public:
    OutlineGroup(QString id, TreeElement *parent, QString label, int order);

    const QString &id() const override { return m_id; }
    std::map<QString, TreeElement *> &children() override { return m_children; }
    const std::map<QString, TreeElement *> &children() const override { return m_children; }
    TreeElement *parent() const override { return m_parent; }

    OutlineElement *getItemEnclosingPosition(const core::Position &position) const; // :126

    std::map<QString, TreeElement *> m_children; // :115
    TreeElement *m_parent = nullptr;

private:
    QString m_id;    // :117
    QString m_label; // :119
    int m_order = 0; // :120
};

// 对位基准 outlineModel.ts:OutlineModel。
class OutlineModel
{
public:
    // 对位 OutlineModel.create(model, token)：跑一遍 provider 聚合。
    static std::unique_ptr<OutlineModel> create(const OutlineTarget &target,
                                                const DocumentSymbolProviderRegistry &registry);

    const OutlineTarget &target() const { return m_target; }
    const QList<DocumentSymbol> &roots() const { return m_roots; }
    // 对位 OutlineModel.asListOfDocumentSymbols()（outlineModel.ts:363）：前序展开（父在前、子随后），面板按此出候选。
    QList<DocumentSymbol> asFlatList() const;

private:
    OutlineTarget m_target;
    QList<DocumentSymbol> m_roots;
};

// 对位基准 outlineModel.ts:403 CacheEntry：OutlineModelService 的按版本缓存条目。
// promise/token 的异步面在本仓同步承载（Promise<OutlineModel> → 直接的 model 指针）。
struct CacheEntry
{
    int versionId = 0;                        // :404
    QList<DocumentSymbolProvider *> provider; // :405
    int promiseCnt = 0;                       // :407
    std::unique_ptr<OutlineModel> model;      // :410
};

// 对位基准 outlineModel.ts:IOutlineModelService（editor/contrib/documentSymbols/browser/）。
class IOutlineModelService
{
public:
    virtual ~IOutlineModelService() = default;
    // 对位 getOrCreate(model, token)：同 uri 且源码未变时复用缓存。
    virtual OutlineModel *getOrCreate(const OutlineTarget &target) = 0;
    virtual void disposeModel(const QString &uri) = 0;
};

// 本仓实现：单进程内存缓存（无 URI 生命周期服务，键用文件路径字符串）。
class OutlineModelService final : public IOutlineModelService
{
public:
    OutlineModel *getOrCreate(const OutlineTarget &target) override;
    void disposeModel(const QString &uri) override;

private:
    struct Entry
    {
        std::unique_ptr<OutlineModel> model;
        QByteArray source; // 缓存时的源码快照，用于判断是否重建
    };

    std::map<QString, Entry> m_cache;
};

} // namespace nextpilot::plotscope::editor
