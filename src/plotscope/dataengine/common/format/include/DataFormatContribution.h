#pragma once

#include <QString>
#include <QStringList>

namespace nextpilot::plotscope::dataengine {

// 数据格式声明的一条（`contributes.datatypes[]` 的语义解释结果）。
//
// 对位基准 `ILanguageExtensionPoint`（`editor/common/languages/language.ts`）：
// id 全局唯一、extensions 带点小写、firstLine 做内容嗅探、aliases 做展示名。
// 与基准的有意差异：不承载 filenames / mimetypes / icon —— 数据格式只回答
// "这份字节是什么、交给哪个解析器"，不参与编辑器语言选择与图标主题。
struct DataFormatContribution
{
    QString id;             // 格式 id（如 "csv" / "ulog"），全局唯一
    QString displayName;    // 展示名（未声明时回落 aliases[0] 或 id）
    QStringList extensions; // 文件后缀，带点小写（".csv"）
    QStringList aliases;    // 别名（展示用）
    QString firstLine;      // 首行特征子串（空 = 不嗅探）
    QString provider;       // 声明者归属（owner；卸载按 provider 撤）
};

} // namespace nextpilot::plotscope::dataengine
