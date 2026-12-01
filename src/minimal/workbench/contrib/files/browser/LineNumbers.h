#pragma once

#include <QWidget>

class QPaintEvent;

namespace nextpilot::plotscope::workbench::files {

class AbstractTextEditor;

// 行号栏。对位 VSCode 编辑器的 lineNumbers gutter：
// 只画行号数字与当前行底色，宽度由 AbstractTextEditor 按行数位数算出后设置。
// 独立子控件而非自绘进 viewport，是为了让 viewport 的 margin 与滚动逻辑保持 Qt 原样。
class LineNumbers final : public QWidget
{
public:
    explicit LineNumbers(AbstractTextEditor *editor);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    AbstractTextEditor *m_editor;
};

} // namespace nextpilot::plotscope::workbench::files
