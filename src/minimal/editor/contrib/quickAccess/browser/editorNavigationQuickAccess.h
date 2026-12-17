#pragma once

// 对位 VSCode src/vs/editor/contrib/quickAccess/browser/editorNavigationQuickAccess.ts
// （1.148.0）。基类负责 picker 配置（关标签/描述/详情匹配与按标签排序）、按活动编辑器
// 重建候选、跳转定位与视口快照恢复；子类只回答"有哪些候选"。
//   IEditorNavigationQuickAccessOptions          → :24
//   IQuickAccessTextEditorContext                → :34
//   AbstractEditorNavigationQuickAccessProvider  → :50（provide :56、doProvide :88、
//   canProvideWithTextEditor :112、provideWithTextEditor :118、provideWithoutTextEditor :126、
//   gotoLocation :128、getModel :140、onDidActiveTextEditorControlChange :162、
//   activeTextEditorControl :167）

#include <QString>

#include <functional>
#include <memory>

#include "base/common/cancellation.h"
#include "base/common/lifecycle.h"
#include "editor/browser/editorBrowser.h"
#include "editor/common/editorCommon.h"
#include "platform/quickinput/common/quickAccess.h"
#include "platform/quickinput/common/quickInput.h"

namespace nextpilot::plotscope::editor {

// 对位 editorNavigationQuickAccess.ts :22 IEditorLineDecoration：goto 时的行内高亮与
// 概览标尺装饰 id（由平台 decorationService 注册后回填到编辑器）。
struct IEditorLineDecoration
{
    QString rangeHighlightId;
    QString overviewRulerDecorationId;
};

// 对位 :24 IEditorNavigationQuickAccessOptions。
struct IEditorNavigationQuickAccessOptions
{
    bool canAcceptInBackground = false;
};

// 对位 :34 IQuickAccessTextEditorContext。
struct IQuickAccessTextEditorContext
{
    // 对位 :38 editor：当前活动编辑器。
    editor::ICodeEditor *editor = nullptr;
    // 对位 :43 restoreViewState?：本次未真正跳转就关闭时恢复原视口。
    std::function<void()> restoreViewState;
};

// 对位 :50 AbstractEditorNavigationQuickAccessProvider。
class AbstractEditorNavigationQuickAccessProvider : public workbench::IQuickAccessProvider
{
public:
    explicit AbstractEditorNavigationQuickAccessProvider(
        const IEditorNavigationQuickAccessOptions &options = IEditorNavigationQuickAccessOptions());
    ~AbstractEditorNavigationQuickAccessProvider() override = default;

    // 对位 :56 provide(picker, token, runOptions)。
    std::unique_ptr<base::IDisposable> provide(quickinput::IQuickPick *picker,
                                               const foundation::CancellationToken &token,
                                               const quickinput::IQuickAccessProviderRunOptions &runOptions) override;

protected:
    // 对位 :112 canProvideWithTextEditor(editor)：默认可在文本编辑器上工作。
    virtual bool canProvideWithTextEditor(editor::ICodeEditor *editor) const;

    // 对位 :118 provideWithTextEditor(context, picker, token, runOptions)。
    virtual std::unique_ptr<base::IDisposable>
    provideWithTextEditor(const IQuickAccessTextEditorContext &context, quickinput::IQuickPick *picker,
                          const foundation::CancellationToken &token,
                          const quickinput::IQuickAccessProviderRunOptions &runOptions) = 0;

    // 对位 :126 provideWithoutTextEditor(picker, token)。
    virtual std::unique_ptr<base::IDisposable> provideWithoutTextEditor(quickinput::IQuickPick *picker,
                                                                        const foundation::CancellationToken &token) = 0;

    // 对位 :128 gotoLocation(context, {range, preserveFocus})：选区 → 居中 → 必要时回焦。
    void gotoLocation(const IQuickAccessTextEditorContext &context, const core::Range &range, bool preserveFocus);

    // 对位 :140 getModel(editor)。
    ITextModel *getModel(editor::ICodeEditor *editor) const;

    // 对位 :162 onDidActiveTextEditorControlChange：活动编辑器控制变化事件。
    virtual std::unique_ptr<base::IDisposable> onDidActiveTextEditorControlChange(std::function<void()> listener) = 0;
    // 对位 :167 activeTextEditorControl：当前活动编辑器。
    virtual editor::ICodeEditor *activeTextEditorControl() const = 0;

private:
    // 对位 :88 doProvide(picker, token, runOptions)：按当前活动编辑器装配一次候选。
    std::unique_ptr<base::IDisposable> doProvide(quickinput::IQuickPick *picker,
                                                 const foundation::CancellationToken &token,
                                                 const quickinput::IQuickAccessProviderRunOptions &runOptions);

    const IEditorNavigationQuickAccessOptions m_options;
};

} // namespace nextpilot::plotscope::editor
