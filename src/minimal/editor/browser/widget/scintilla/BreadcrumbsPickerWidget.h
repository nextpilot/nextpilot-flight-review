#pragma once

#include "breadcrumbModel.h"

#include <QList>
#include <QPointer>
#include <QTreeWidget>

namespace nextpilot::plotscope::scintillaeditor {

// 面包屑符号 picker：对位 VSCode BreadcrumbsOutlinePicker。点击某符号段后在其下方弹出，
// 树列出该符号为根的子孙符号，键盘上下导航、回车 reveal；焦点行高亮对应 VSCode 焦点预览。
class BreadcrumbsPickerWidget final : public QTreeWidget
{
    Q_OBJECT
public:
    explicit BreadcrumbsPickerWidget(QWidget *parent = nullptr);

    // 以 symbol 为根构造符号树；sortOrder 取 position/name/type，对应三路排序。
    void setInput(const BreadcrumbSymbol &symbol, const QString &sortOrder);

signals:
    void picked(int line);

protected:
    void keyPressEvent(QKeyEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void activateCurrent();
    QPointer<QWidget> m_anchor;
};

} // namespace nextpilot::plotscope::scintillaeditor
