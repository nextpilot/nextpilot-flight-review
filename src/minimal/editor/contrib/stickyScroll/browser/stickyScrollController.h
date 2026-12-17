#pragma once

#include <QList>
#include <QObject>
#include <QPointer>
#include <QString>

#include <functional>

#include "editor/common/editorCommon.h"
#include "editor/contrib/stickyScroll/browser/stickyScrollWidget.h"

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
class IStickyLineCandidateProvider;
}

namespace nextpilot::plotscope::editor {

// 对位 stickyScrollController.ts :35 IStickyScrollController。
// 载体差异：焦点链（focus/focusNext/focusPrevious/goToFocused/selectEditor）与
// onDidChangeStickyScrollHeight 事件本仓由覆层/宿主承载，接口给默认实现，控制器真继承并
// 覆盖 findScrollWidgetState/dispose 等已承载面。
class IStickyScrollController
{
public:
    virtual ~IStickyScrollController() = default;

    virtual IStickyLineCandidateProvider *stickyScrollCandidateProvider() const { return nullptr; }
    virtual StickyScrollWidgetState stickyScrollWidgetState() const { return StickyScrollWidgetState::empty(); }
    virtual int stickyScrollWidgetHeight() const { return 0; }
    virtual bool isFocused() const { return false; }
    virtual void focus() {}
    virtual void focusNext() {}
    virtual void focusPrevious() {}
    virtual void goToFocused() {}
    virtual StickyScrollWidgetState findScrollWidgetState() { return StickyScrollWidgetState::empty(); }
    virtual void dispose() {}
    virtual void selectEditor() {}
    // 对位 onDidChangeStickyScrollHeight: Event<{height:number}> → std::function 承载。
    std::function<void(int height)> onDidChangeStickyScrollHeight;
};

// Sticky scroll 控制器：对位 VSCode
// `editor/contrib/stickyScroll/browser/stickyScrollController.ts` 的 StickyScrollController
// （1.148.0 :50，注册于 stickyScrollContribution.ts:11）。
//
// 配置键 editor.stickyScroll.*（enabled/maxLineCount/defaultModel）逐字对位；默认模型
// outlineModel（对位基准 StickyModelFromCandidateOutlineProvider），降级模型
// foldingProviderModel（对位基准同名分支，读 Scintilla 折叠层级）。
// StickyScrollWidget 为 overlay 承载（对位基准 stickyScrollWidget.ts，类名同）。
class StickyScrollController final : public QObject, public IEditorContribution, public IStickyScrollController
{
    Q_OBJECT

public:
    // 对位 `static readonly ID = 'store.contrib.stickyScrollController'`
    // （stickyScrollController.ts:52，逐字）。constexpr 字面量承载（理由同 folding.h）。
    static constexpr const char *ID = "store.contrib.stickyScrollController";
    // outlineService 为 @ 与面包屑共用的符号模型缓存（对位 IOutlineModelService），
    // 由 widget 持有、控制器借用。
    StickyScrollController(scintillaeditor::ScintillaEditorWidget *editor,
                           scintillaeditor::StickyScrollWidget *stickyScroll,
                           editor::OutlineModelService *outlineService, QObject *parent = nullptr);
    ~StickyScrollController() override;
    // 对位 dispose（stickyScrollController.ts:45）。
    void dispose() override;

    // 对位 _readConfiguration（stickyScrollController.ts:455）：读 editor.stickyScroll.*
    // 配置并应用（enabled / maxLineCount / defaultModel）。载体差异：基准经 editor options
    // 读取，本仓由 Qt 配置服务显式传入。
    void readConfiguration(workbench::IConfigurationService *configuration);

    void setEnabled(bool enabled, int maxLineCount);
    bool isEnabled() const { return m_enabled; }
    int maxLineCount() const { return m_maxLines; }
    // 默认模型切换（outlineModel / foldingProviderModel），非法名忽略。
    void setModel(const QString &model);
    QString model() const { return m_model; }

    // 对位 _onDidResize（stickyScrollController.ts:542）：布局/视口变化后重算 sticky
    // 作用域链。载体差异：基准滚动与 resize 分事件（onScrollPositionChange/_onDidResize），
    // 本仓统一经本入口重算（滚动变化同样改视口起点）；topOffset 为 overlay 纵向起点，
    // 由宿主传入面包屑让位高度（基准由 overlayWidget 布局承载）。
    void onDidResize(int topOffset);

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
