#pragma once

// 最小 Excel 工作簿写出器（data.exportSnapshot format=xlsx 的落地实现）。
//
// 为什么不引第三方：老 DataManagerPanel「导出全部表 → Excel 工作簿」需要的是
// 每表一个 sheet 的快照落地，不是完整电子表格编辑器。xlsx 本质是 ZIP 包 + 几份
// OOXML，用 STORE（不压缩）方式自己写，零外部依赖、字节稳定、可被 Excel/WPS 打开。
//
// 内存铁律：逐表流式写磁盘，不在内存里攒整本工作簿的多份副本。

#include <QString>
#include <QVector>

namespace nextpilot::plotscope::data {

struct XlsxSheet
{
    QString name;              // sheet 名（自动截断到 31 字符并净化非法字符）
    QVector<QStringList> rows; // 行优先；每格为字符串，写 xlsx 时按数字/文本分流
};

// 写出工作簿。sheets 为空或 path 不可写返回 false 并填 err。
bool writeXlsx(const QString &path, const QVector<XlsxSheet> &sheets, QString *err = nullptr);

} // namespace nextpilot::plotscope::data
