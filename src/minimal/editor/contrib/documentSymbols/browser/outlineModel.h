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
//   * Promise<OutlineModel> → 同步返回（§3.1 承载差异）。
//   * 基准的 OutlineGroup/OutlineElement 是按"kind 分组 → 元素"的两级树；本仓 provider
//     只产顶层符号，"@ 符号"面板需要的是扁平序列，故 OutlineModel 同时暴露 roots()（层级）
//     与 asFlatList()（前序展开，等价基准 OutlineModel.asListOfDocumentSymbols()）。
//   * 缓存键按 uri，内容变了才重建（对位基准 getOrCreate 的 model 版本号语义）。

#include "editor/contrib/documentSymbols/browser/documentSymbols.h"

#include <QByteArray>
#include <QList>
#include <QString>
#include <map>
#include <memory>

namespace nextpilot::plotscope::editor {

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
