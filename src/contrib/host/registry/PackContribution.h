#pragma once

// 工具箱 Pack 的业务贡献数据（VSCode 无 Pack 概念，不进裸工作台）。
// 原放在 minimal/workbench/common/contributions/Contribution.h，2026-11 审计外迁。

#include <QList>
#include <QString>
#include <QStringList>

namespace nextpilot::plotscope::workbench {

// 一个可复用脚本/自动化片段：以文本随包分发，由脚本模块按语言选引擎注入执行。
struct ScriptSpec
{
    QString language;    // 脚本语言，如 "lua"；供脚本模块选择引擎
    QString source;      // 脚本正文（可内联，也可 from-file 懒加载）
    QStringList exports; // 注入后暴露的全局符号（如 "ps.ap"），便于诊断与文档

    QString id;       // 条目标识（唯一），如 "ap.script.helpers"
    QString label;    // 显示名
    QString provider; // mount() 自动写入
};

// 一份数据资产（样例数据 / 预置数据集 / 测试夹具）。
// 它不是"格式驱动"——格式驱动是"如何读"，数据资产是"读什么"（现成的样本）。
struct DataAsset
{
    QString id;          // 稳定标识
    QString label;       // 显示名
    QString location;    // 资源路径（相对扩展包根目录 / qrc / 绝对，由实现约定）
    QString format;      // 建议的格式 kind（由 owner 声明），供加载器参考，可空
    QString description; // 内容说明（可选）

    QString provider; // mount() 自动写入
};

// 一篇知识文档（格式规格 / 使用说明 / 领域知识）。
struct DocEntry
{
    QString id;
    QString title;
    QString location; // 文档资源路径（md/html/pdf…）
    QString mime;     // 便于 UI 选择渲染器，可空

    QString provider; // mount() 自动写入
};

// 一个可运行示例（demo / 教程条目），通常是"脚本 + 数据 + 文档"的组合入口。
struct ExampleEntry
{
    QString id;
    QString title;
    QString location; // 示例资源路径（脚本 / 数据 / Job JSON 等）
    QString description;

    QString provider; // mount() 自动写入
};

// === 报告模板===

// 报告的一节。模板 = 节的有序列表，导出器按节拼版（一期支持四种 kind）：
//   title    —— 封面标题页（content = 副标题/摘要，可空）
//   metadata —— 元数据表（content = 逗号分隔的键名：time,file,dataset,…）
//   canvas   —— 画布截图节（content = 画布页签 id，空 = 当前全部画布依序各一节）
//   text     —— 文本段落（content = 正文，支持 \n 换行）
struct ReportSection
{
    QString kind;
    QString title;   // 节标题（可空）
    QString content; // 内容（语义随 kind，见上）
};

// 一个报告模板：扩展包可贡献（如 PX4 调参包的"检查清单报告"），
// 导出管线按模板拼节，headless 可读声明。
struct ReportTemplate
{
    QString id;
    QString title;
    QString description;
    QList<ReportSection> sections;

    QString provider; // mount() 自动写入
};

// 包的自我声明（挂进 packs 表的那条数据）。
struct PackInfo
{
    QString id;   // 全局唯一，如 "pack.<owner>"
    QString name; // 显示名，如 "飞控工具箱"
};

} // namespace nextpilot::plotscope::workbench
