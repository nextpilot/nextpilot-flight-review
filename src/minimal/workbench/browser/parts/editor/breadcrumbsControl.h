#pragma once

// 对位 VSCode `src/vs/workbench/browser/parts/editor/breadcrumbsControl.ts`（1.148.0）。
//
// 基准里面包屑是编辑器组自带的一条控制条，不是编辑器的一个特性：
//   - BreadcrumbsControl 自己 new BreadcrumbsWidget、自己持 BreadcrumbsModel、
//     自己处理段点击（picker / quickPick）、复制路径、可见性与 HEIGHT = 22；
//   - BreadcrumbsControlFactory 按 `breadcrumbs.enabled` 创建 / 销毁 control。
// 编辑器（codeEditorWidget / 本仓 scintillaeditor::ScintillaEditorWidget）在这条链路里不出现，
// 只作为 model 取 uri / 语言 / 当前行 / 符号模型的宿主。

#include "workbench/browser/parts/editor/breadcrumbsModel.h"

#include "base/browser/ui/breadcrumbs/breadcrumbsWidget.h"
#include "base/common/lifecycle.h"

#include <QMetaObject>
#include <QObject>
#include <QPointer>

namespace nextpilot::plotscope::editor {
class ICodeEditor; // 前置声明：本头仅以指针持有编辑器契约面

class OutlineModelService;
} // namespace nextpilot::plotscope::editor

#include <functional>
#include <memory>

class QPoint;
class QWidget;

namespace nextpilot::plotscope::workbench {
class IConfigurationService;
}
namespace nextpilot::plotscope::quickinput {
class IQuickInputService;
}
namespace nextpilot::plotscope::scintillaeditor {
class BreadcrumbsPickerWidget;
}

namespace nextpilot::plotscope::workbench {

// 面包屑控制条：每个编辑器视图一条。
class BreadcrumbsControl : public QObject
{
    Q_OBJECT
public:
    // 对位 BreadcrumbsControl.HEIGHT（面包屑条 22px）。
    static constexpr int HEIGHT = 22;

    // 取色回调由宿主按当前主题解析 breadcrumb.* token（base 控件不认主题服务）。
    using ColorProvider = ::nextpilot::plotscope::scintillaeditor::BreadcrumbColorProvider;
    // container 是宿主给的槽位控件（组内容容器顶部那一行），control 把 base 控件嵌进去。
    BreadcrumbsControl(QWidget *container, ::nextpilot::plotscope::editor::ICodeEditor *editor,
                       ::nextpilot::plotscope::editor::OutlineModelService *outlineService,
                       IConfigurationService *configuration, ColorProvider colorProvider,
                       ::nextpilot::plotscope::quickinput::IQuickInputService *quickInput);
    ~BreadcrumbsControl() override;

    BreadcrumbsControl(const BreadcrumbsControl &) = delete;
    BreadcrumbsControl &operator=(const BreadcrumbsControl &) = delete;

    // 对位 update()：按当前编辑器状态与配置重建 model 并重算整条路径。返回是否可见。
    bool update();

    // 主题切换后按 breadcrumb.* token 重取色（对位 registerThemingParticipant）。
    void refreshTheme();

    bool isHidden() const { return m_hidden; }
    QWidget *container() const { return m_container; }

Q_SIGNALS:
    // 可见性翻转（对位 onDidVisibilityChange）：宿主据此让出 / 收回 22px。
    void visibilityChanged();

private:
    void showBreadcrumbs();
    void hideBreadcrumbs();
    // 段被点击：useQuickPick 走 quickAccess，否则在该段下方弹树形 picker。
    void onSegmentPicked(int kindIndex, bool file, const QPoint &pos);
    // 对位 breadcrumbs.copyPath：文件名 + 符号段 join(symbolPathSeparator) 写剪贴板。
    void copyPath();
    QString separator() const;
    QString configString(const QString &key, const QString &fallback) const;

    QWidget *m_container = nullptr;
    ::nextpilot::plotscope::editor::ICodeEditor *m_editor = nullptr;
    ::nextpilot::plotscope::editor::OutlineModelService *m_outlineService = nullptr;
    IConfigurationService *m_configuration = nullptr;
    ::nextpilot::plotscope::quickinput::IQuickInputService *m_quickInput = nullptr;
    scintillaeditor::BreadcrumbsWidget *m_widget = nullptr;
    QPointer<scintillaeditor::BreadcrumbsPickerWidget> m_picker;
    std::unique_ptr<scintillaeditor::BreadcrumbsModel> m_model;
    QList<QMetaObject::Connection> m_connections;
    bool m_hidden = true;
};

// 对位 BreadcrumbsControlFactory：按 `breadcrumbs.enabled` 创建 / 销毁 control。
class BreadcrumbsControlFactory : public QObject
{
    Q_OBJECT
public:
    BreadcrumbsControlFactory(QWidget *container, ::nextpilot::plotscope::editor::ICodeEditor *editor,
                              ::nextpilot::plotscope::editor::OutlineModelService *outlineService,
                              IConfigurationService *configuration, BreadcrumbsControl::ColorProvider colorProvider,
                              ::nextpilot::plotscope::quickinput::IQuickInputService *quickInput);
    ~BreadcrumbsControlFactory() override;

    BreadcrumbsControlFactory(const BreadcrumbsControlFactory &) = delete;
    BreadcrumbsControlFactory &operator=(const BreadcrumbsControlFactory &) = delete;

    BreadcrumbsControl *control() const { return m_control.get(); }
    // 编辑器光标 / 内容变化后由宿主调用；control 不存在（未启用）时什么也不做。
    // 编辑器状态变化的通知落点（对位基准 control.update() 由激活/光标事件驱动）。
    Q_SLOT void update();

Q_SIGNALS:
    void visibilityChanged();

private:
    void updateControl();
    bool isEnabled() const;

    QWidget *m_container = nullptr;
    ::nextpilot::plotscope::editor::ICodeEditor *m_editor = nullptr;
    ::nextpilot::plotscope::editor::OutlineModelService *m_outlineService = nullptr;
    IConfigurationService *m_configuration = nullptr;
    BreadcrumbsControl::ColorProvider m_colorProvider;
    ::nextpilot::plotscope::quickinput::IQuickInputService *m_quickInput = nullptr;
    std::unique_ptr<BreadcrumbsControl> m_control;
    std::unique_ptr<base::IDisposable> m_configSubscription;
};

} // namespace nextpilot::plotscope::workbench
