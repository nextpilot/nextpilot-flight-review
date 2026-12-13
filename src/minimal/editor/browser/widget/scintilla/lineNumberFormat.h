#pragma once

#include <QString>

#include <cstdlib>

namespace nextpilot::plotscope::scintillaeditor {

// 行号显示模式。对位 VSCode editorOptions.ts 的 LineNumbersType
// （'off' | 'on' | 'relative' | 'interval'）与 RenderLineNumbersType 枚举。
// 字符串形式保留给配置读取面，枚举形式供渲染与测试。
enum class LineNumberMode
{
    Off,
    On,
    Relative,
    Interval,
};

// 把配置字符串解析为模式；未知值回落 On（对位基准默认 'on'）。
inline LineNumberMode lineNumberModeFromString(const QString &value)
{
    if (value == QLatin1String("off"))
        return LineNumberMode::Off;
    if (value == QLatin1String("relative"))
        return LineNumberMode::Relative;
    if (value == QLatin1String("interval"))
        return LineNumberMode::Interval;
    return LineNumberMode::On;
}

// 计算单行行号文本。纯函数，不依赖 Scintilla 或任何 UI。
//
// 对位基准 lineNumbers.ts 的 _getLineRenderLineNumber(lineNumber)：
//   - Off：返回空串（prepareRender 阶段整列清空）。
//   - On：绝对行号（1 基）。
//   - Relative：abs(currentLine - lineNumber)；currentLine 自身回落到绝对行号
//     （基准 .relative-current-line-number 显示真实行号）。
//   - Interval：仅 currentLine、10 的倍数行、末行显示绝对行号，其余空
//     （基准 current % 10 === 0 分支）。
//
// 参数均为 1 基行号：lineNumber 待渲染行，currentLine 光标所在行，lineCount 总行数。
// 返回值：待显示文本，空串表示该行不显示行号。
inline QString formatLineNumber(LineNumberMode mode, int lineNumber, int currentLine, int lineCount)
{
    switch (mode)
    {
        case LineNumberMode::Off: return QString();
        case LineNumberMode::On: return QString::number(lineNumber);
        case LineNumberMode::Relative:
            if (lineNumber == currentLine)
                return QString::number(lineNumber);
            return QString::number(std::abs(currentLine - lineNumber));
        case LineNumberMode::Interval:
            if (lineNumber == currentLine || lineNumber % 10 == 0 || lineNumber == lineCount)
                return QString::number(lineNumber);
            return QString();
    }
    return QString();
}

} // namespace nextpilot::plotscope::scintillaeditor
