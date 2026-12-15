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

#include "editor/common/languages/languageProviders.h"

namespace nextpilot::plotscope::editor {

// 对位 referencesModel.ts :20 OneReference。
struct OneReference
{
    QString uri;
    Range range;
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
