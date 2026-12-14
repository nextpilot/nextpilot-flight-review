#pragma once

#include <QList>
#include <QObject>
#include <QPointer>
#include <QString>

#include "StickyScrollWidget.h"

namespace nextpilot::plotscope::workbench {
class IConfigurationService;
}
namespace nextpilot::plotscope::editor {
class OutlineModelService;
}
namespace nextpilot::plotscope::scintillaeditor {
class ScintillaEditorWidget;
class StickyScrollWidget;
}

namespace nextpilot::plotscope::editor {

// Sticky scroll 控制器：对位 VSCode
// `editor/contrib/stickyScroll/browser/stickyScrollController.ts` 的 StickyScrollController
// （1.148.0 :50，注册于 stickyScrollContribution.ts:11）。
//
// 配置键 editor.stickyScroll.*（enabled/maxLineCount/defaultModel）逐字对位；默认模型
// outlineModel（对位基准 StickyModelFromCandidateOutlineProvider），降级模型
// foldingProviderModel（对位基准同名分支，读 Scintilla 折叠层级）。
// StickyScrollWidget 为 overlay 承载（对位基准 stickyScrollWidget.ts，类名同）。
class StickyScrollController final : public QObject
{
    Q_OBJECT

public:
    // outlineService 为 @ 与面包屑共用的符号模型缓存（对位 IOutlineModelService），
    // 由 widget 持有、控制器借用。
    StickyScrollController(scintillaeditor::ScintillaEditorWidget *editor,
                           scintillaeditor::StickyScrollWidget *stickyScroll,
                           editor::OutlineModelService *outlineService, QObject *parent = nullptr);

    // 读 editor.stickyScroll.* 配置并应用（对位基准 IBreadcrumbsConfig 同款读取模式）。
    void applyConfiguration(workbench::IConfigurationService *configuration);

    void setEnabled(bool enabled, int maxLineCount);
    bool isEnabled() const { return m_enabled; }
    int maxLineCount() const { return m_maxLines; }
    // 默认模型切换（outlineModel / foldingProviderModel），非法名忽略。
    void setModel(const QString &model);
    QString model() const { return m_model; }

    // 视口滚动/内容变化后重算 sticky 作用域链。topOffset 为 overlay 的纵向起点
    // （基准由 overlayWidget 布局承载，本仓由调用方传入面包屑让位高度）。
    void refresh(int topOffset);

    // overlay 承载（对位基准 stickyScrollWidget.ts 的 StickyScrollWidget）；惰性创建，
    // 几何由宿主 resizeEvent 同步。
    scintillaeditor::StickyScrollWidget *stickyScroll() const { return m_stickyScroll.data(); }

private:
    scintillaeditor::ScintillaEditorWidget *m_editor;
    QPointer<scintillaeditor::StickyScrollWidget> m_stickyScroll;
    editor::OutlineModelService *m_outlineService = nullptr;
    bool m_enabled = true;
    int m_maxLines = 5;
    QString m_model = QStringLiteral("outlineModel");
};

} // namespace nextpilot::plotscope::editor
