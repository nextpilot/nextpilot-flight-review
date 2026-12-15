#pragma once

// VSCode `workbench/browser/... DialogsCenter` 的 C++ 承载：真实模态对话框渲染器。
// 基准由 browser 层监听 DialogsModel.onWillShowDialog，从 model.dialogs 取项渲染（原生对话框
// 由 electron-main 的 dialogMainService 提供）。本仓单进程 GUI，直接用 QMessageBox/QInputDialog
// 渲染并同步把结果写回 DialogsModel item.close()。
//
// 这是「接上真实 QMessageBox」的落点：DialogService 本身保持 headless 可测（无 Widgets），
// GUI 组合根注入本 handler 后才有真实弹窗；headless 测试不注入，走 safeDefault。

#include "workbench/services/dialogs/common/dialogService.h"

#include <QObject>
#include <QPointer>

class QWidget;

namespace nextpilot::plotscope::workbench {

class BrowserDialogHandler final : public QObject
{
    Q_OBJECT
public:
    // dialogService：被渲染的对话框服务；parent：模态框的父窗口（Workbench）。
    BrowserDialogHandler(dialogs::DialogService *dialogService, QWidget *parent);
    ~BrowserDialogHandler() override;

private:
    void onWillShow();

    dialogs::DialogService *m_service = nullptr; // 借用，生命周期归服务容器
    QPointer<QWidget> m_parent;
    // 撤销句柄：析构时退订，避免回调打回已销毁的 this。
    std::unique_ptr<base::IDisposable> m_subscription;
};

} // namespace nextpilot::plotscope::workbench
