// pasteTargetName.h —— 对位 VSCode
//   workbench/contrib/files/browser/fileActions.ts:355 incrementFileName（simple 模式）
// paste 目标名冲突时按 explorer.incrementalNaming 默认值（simple）生成 "name copy(.ext)" 序列。

#pragma once

#include <QString>
#include <QRegularExpression>

namespace nextpilot::plotscope::workbench::files {

// 文件：name(.txt) => name copy(.txt)；目录无扩展名概念，整名作为前缀。
// 已是 copy 序列的继续递增（对位基准注释的样例）：
//   name copy 5(.txt) => name copy 6(.txt)
//   name copy(.txt)   => name copy 2(.txt)
inline QString incrementFileName(const QString &name, bool isFolder)
{
    QString prefix = name;
    QString extSuffix;
    if (!isFolder)
    {
        // 对位 extname(name)：含点；dotfile（".env"）dot==0 视为无扩展名。
        const int dot = name.lastIndexOf(QLatin1Char('.'));
        if (dot > 0)
        {
            extSuffix = name.mid(dot);
            prefix = name.left(dot);
        }
    }
    // 对位基准 suffixRegex：/^(.+ copy)( \d+)?$/。
    static const QRegularExpression suffixRegex(QStringLiteral("^(.+ copy)(?: (\\d+))?$"));
    const auto m = suffixRegex.match(prefix);
    if (m.hasMatch())
    {
        const QString g1 = m.captured(1);
        bool ok = true;
        const int number = m.captured(2).isEmpty() ? 1 : m.captured(2).toInt(&ok);
        if (!ok || number <= 0)
            return g1 + extSuffix; // 对位基准 number === 0 分支：退回无序号名
        return QStringLiteral("%1 %2").arg(g1).arg(number + 1) + extSuffix;
    }
    return prefix + QStringLiteral(" copy") + extSuffix;
}

} // namespace nextpilot::plotscope::workbench::files
