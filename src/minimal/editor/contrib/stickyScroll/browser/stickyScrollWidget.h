#pragma once

#include <QVariant>
#include <QWidget>

#include <functional>
#include <optional>
#include <vector>

namespace nextpilot::plotscope::scintillaeditor {

// Sticky scroll 顶部叠加条：对位 VSCode `stickyScrollWidget.ts`。
// 固定显示当前首可见行所在的折叠作用域链（从外到内的祖先头行），点击行跳转。
// 数据由 ScintillaEditorWidget 计算并推入（本类不反向依赖编辑器的具体类型，只收文本与回调）。
class StickyScrollWidget final : public QWidget
{
    Q_OBJECT
public:
    explicit StickyScrollWidget(QWidget *parent = nullptr);

    // 推入要显示的作用域行：lines 为 1 基行号，texts 与之一一对应（去空白的源码文本）。
    // 空列表时隐藏。onJump(line) 在点击某行时回调。
    void setLines(const QList<int> &lines, const QStringList &texts, std::function<void(int)> onJump);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    QList<int> m_lines;
    QStringList m_texts;
    std::function<void(int)> m_onJump;
    int m_hoverIndex = -1;
};

} // namespace nextpilot::plotscope::scintillaeditor

namespace nextpilot::plotscope::editor {

// 对位 StickyScrollWidgetState（stickyScrollWidget.ts:25）：粘性滚动行的显示状态。
struct StickyScrollWidgetState
{
    StickyScrollWidgetState(std::vector<int> startLineNumbers, std::vector<int> endLineNumbers,
                            int lastLineRelativePosition, std::optional<int> showEndForLine = std::nullopt)
        : startLineNumbers(std::move(startLineNumbers)), endLineNumbers(std::move(endLineNumbers)),
          lastLineRelativePosition(lastLineRelativePosition), showEndForLine(showEndForLine)
    {
    }
    // 对位 Empty（:42）。
    static StickyScrollWidgetState empty() { return StickyScrollWidgetState({}, {}, 0); }
    // 对位 equals（:33）。
    bool equals(const std::optional<StickyScrollWidgetState> &other) const
    {
        return other && lastLineRelativePosition == other->lastLineRelativePosition &&
               showEndForLine == other->showEndForLine && startLineNumbers == other->startLineNumbers &&
               endLineNumbers == other->endLineNumbers;
    }
    std::vector<int> startLineNumbers; // :26
    std::vector<int> endLineNumbers;   // :27
    int lastLineRelativePosition = 0;  // :28
    std::optional<int> showEndForLine; // :29
};

// 对位 StickyFoldingIcon（stickyScrollWidget.ts:557）：折叠图标状态。
struct StickyFoldingIcon
{
    StickyFoldingIcon(bool isCollapsed, int foldingStartLine, int foldingEndLine, int dimension)
        : isCollapsed(isCollapsed), foldingStartLine(foldingStartLine), foldingEndLine(foldingEndLine),
          dimension(dimension)
    {
    }
    bool isCollapsed = false; // :559
    int foldingStartLine = 0; // :560
    int foldingEndLine = 0;   // :561
    int dimension = 0;        // :562
    QVariant domNode;         // :558 HTMLElement
};

// 对位 RenderedStickyLine（stickyScrollWidget.ts:431）：一条已渲染的 sticky 行。
// DOM/CharacterMapping 以 QVariant 承载，字段逐字对齐。
struct RenderedStickyLine
{
    RenderedStickyLine(int index, int lineNumber) : index(index), lineNumber(lineNumber) {}
    QVariant lineDomNode;                         // :432
    QVariant lineNumberDomNode;                   // :433
    std::optional<StickyFoldingIcon> foldingIcon; // :435
    QVariant characterMapping;                    // :436
    int scrollWidth = 0;                          // :438
    int height = 0;                               // :439
    int index = 0;                                // :447
    int lineNumber = 0;                           // :448
};

} // namespace nextpilot::plotscope::editor
