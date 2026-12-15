#pragma once

#include <QWidget>

#include <functional>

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
