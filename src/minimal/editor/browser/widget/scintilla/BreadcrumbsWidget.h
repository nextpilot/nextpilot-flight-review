#pragma once

#include "breadcrumbModel.h"

#include <QWidget>

#include <functional>

class QHBoxLayout;

namespace nextpilot::plotscope::scintillaeditor {

// 面包屑叠加条：对位 VSCode `breadcrumbsControl.ts`。显示 文件 › 符号 › 子符号 路径，
// 每段可点击跳转到对应行。数据由 ScintillaEditorWidget 经符号树计算后推入。
class BreadcrumbsWidget final : public QWidget
{
    Q_OBJECT
public:
    explicit BreadcrumbsWidget(QWidget *parent = nullptr);

    // 推入路径：fileName 为文件名段，symbols 为符号链。onJump(line) 点击符号段时回调（1 基行）。
    void setPath(const QString &fileName, const QList<BreadcrumbSymbol> &symbols, std::function<void(int)> onJump);

private:
    QHBoxLayout *m_layout = nullptr;
};

} // namespace nextpilot::plotscope::scintillaeditor
