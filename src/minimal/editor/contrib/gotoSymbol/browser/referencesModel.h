#pragma once

// referencesModel.h —— 对位 VSCode
// `editor/contrib/gotoSymbol/browser/referencesModel.ts`（1.148.0）。
//
// 基准出处：OneReference（:20 单条引用）、FileReferences（:50 同文件引用组）、
// ReferencesModel（:70 references 构造——按 uri 排序分组、:110 nearestReference、
// :130 referenceAt、:170 toString 面）。
//
// 载体差异（登记）：
//   1. uri → QString（本仓 URI 承载先例，同 languageProviders.h 差异条目）。
//   2. toString/notification 消息面（:170 toString(/preview/) 元数据格式化）收敛为
//      summary() 简版文案（基准 "%d references in file %s" 同构）。

#include <QList>
#include <QString>

#include "base/common/lifecycle.h"
#include "editor/common/languages/languageProviders.h"

namespace nextpilot::plotscope::editor {

class ITextModel;

// 对位 referencesModel.ts :66 FilePreview implements IDisposable：单条引用的
// 上下文预览。基准 ctor 吃 IReference<ITextEditorModel>，本仓以 ITextModel* 承载
// （生命周期由 ReferencesModel 持有，dispose() 为显式契约面）。
class FilePreview : public base::IDisposable
{
public:
    // 对位 :77 preview 返回的匿名对象 { value; highlight }（类内承载，非对外具名类型）。
    struct Result
    {
        QString value;          // 对位 { value }
        int highlightStart = 0; // 对位 highlight.start
        int highlightEnd = 0;   // 对位 highlight.end
    };

    explicit FilePreview(ITextModel *model) : m_model(model) {}

    // 对位 :71 dispose：释放 model reference（本仓指针不持有，置空即契约面）。
    void dispose() override { m_model = nullptr; }

    // 对位 :77 preview(range, n=8)：before + inside + after 拼接 + 高亮区间。
    Result preview(const core::IRange &range, int n = 8) const;

private:
    ITextModel *m_model = nullptr;
};

// 对位 referencesModel.ts :20 OneReference。
struct OneReference
{
    QString uri;
    core::IRange range;
    int index = 0; // 全表序（对位 _parentModel 引用序）
};

// 对位 :50 FileReferences（同文件引用组）。
struct FileReferences
{
    QString uri;
    QList<OneReference> references;
};

// 对位 :70 ReferencesModel。
class ReferencesModel
{
public:
    // 对位 :80-110 构造：LocationLink[] → 按 uri 排序分组（基准 sort by uri）。
    explicit ReferencesModel(const QList<LocationLink> &links, const QString &title = QString());

    const QList<FileReferences> &groups() const { return m_groups; }
    const QList<OneReference> &references() const { return m_references; }
    const QString &title() const { return m_title; }

    // 对位 :110 nearestReference(uri, position)：给定位置最近引用（单文档同 uri 全表）。
    bool nearestReference(const QString &uri, int line1, int column1, OneReference &out) const;
    // 对位 :130 referenceAt(uri, position)：包含给定位置的引用。
    bool referenceAt(const QString &uri, int line1, int column1, OneReference &out) const;
    // 对位 :170 toString：简版文案（载体差异 2）。
    QString summary() const;

private:
    QString m_title;
    QList<FileReferences> m_groups;
    QList<OneReference> m_references;
};

} // namespace nextpilot::plotscope::editor
