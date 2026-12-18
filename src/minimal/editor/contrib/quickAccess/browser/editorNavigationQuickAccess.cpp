#include "editor/contrib/quickAccess/browser/editorNavigationQuickAccess.h"

#include "editor/browser/editorBrowser.h"

#include <optional>
#include <utility>

namespace nextpilot::plotscope::editor {

using base::DisposableStore;
using base::IDisposable;
using base::MutableDisposable;
using quickinput::IQuickAccessProviderRunOptions;
using quickinput::IQuickPick;

AbstractEditorNavigationQuickAccessProvider::AbstractEditorNavigationQuickAccessProvider(
    const IEditorNavigationQuickAccessOptions &options)
    : m_options(options)
{
}

std::unique_ptr<IDisposable>
AbstractEditorNavigationQuickAccessProvider::provide(IQuickPick *picker, const foundation::CancellationToken &token,
                                                     const IQuickAccessProviderRunOptions &runOptions)
{
    auto *disposables = new DisposableStore();

    // 对位 :58-62：本次打开专属配置；关掉标签/描述/详情匹配与按标签排序（候选由 provider 全权决定）。
    picker->setCanAcceptInBackground(m_options.canAcceptInBackground);
    picker->setMatchOnLabel(false);
    picker->setMatchOnDescription(false);
    picker->setMatchOnDetail(false);
    picker->setSortByLabel(false);

    // 对位 :65-74：先按当前活动编辑器填一次，随后活动编辑器变化即重建。
    auto pickerDisposable = std::make_shared<MutableDisposable<IDisposable>>();
    disposables->add(pickerDisposable);
    pickerDisposable->set(std::shared_ptr<IDisposable>(doProvide(picker, token, runOptions).release()));

    disposables->add(onDidActiveTextEditorControlChange([this, pickerDisposable, picker, &token]() {
                         pickerDisposable->clear();
                         pickerDisposable->set(std::shared_ptr<IDisposable>(doProvide(picker, token, {}).release()));
                     }).release());

    return std::unique_ptr<IDisposable>(disposables);
}

std::unique_ptr<IDisposable>
AbstractEditorNavigationQuickAccessProvider::doProvide(IQuickPick *picker, const foundation::CancellationToken &token,
                                                       const IQuickAccessProviderRunOptions &runOptions)
{
    auto *disposables = new DisposableStore();

    editor::ICodeEditor *editor = activeTextEditorControl();
    if (editor && canProvideWithTextEditor(editor))
    {
        IQuickAccessTextEditorContext context;
        context.editor = editor;

        // 对位 :96-108：记住打开前的视口；光标后续再动也同步更新，供关闭时恢复。
        auto lastKnownEditorViewState = std::make_shared<std::optional<ICodeEditorViewState>>(editor->saveViewState());
        disposables->add(
            editor
                ->onDidChangeCursorPosition([editor, lastKnownEditorViewState](const ICursorPositionChangedEvent &) {
                    *lastKnownEditorViewState = editor->saveViewState();
                })
                .release());
        context.restoreViewState = [this, editor, lastKnownEditorViewState]() {
            if (lastKnownEditorViewState->has_value() && editor == activeTextEditorControl())
                editor->restoreViewState(**lastKnownEditorViewState);
        };
        disposables->add(token
                             .onCancellationRequested()([context]() {
                                 if (context.restoreViewState)
                                     context.restoreViewState();
                             })
                             .release());

        // 对位 :116：候选交给子类。
        disposables->add(provideWithTextEditor(context, picker, token, runOptions).release());
    }
    else
    {
        // 对位 :119：无文本编辑器时的候选。
        disposables->add(provideWithoutTextEditor(picker, token).release());
    }

    return std::unique_ptr<IDisposable>(disposables);
}

bool AbstractEditorNavigationQuickAccessProvider::canProvideWithTextEditor(editor::ICodeEditor *) const { return true; }

void AbstractEditorNavigationQuickAccessProvider::gotoLocation(const IQuickAccessTextEditorContext &context,
                                                               const core::Range &range, bool preserveFocus)
{
    // 对位 :128-137：按 JUMP 来源写选区 → 区间居中 → 未要求保留焦点时回焦。
    if (!context.editor)
        return;
    context.editor->setSelection(core::Selection::selectionFromRange(range), QStringLiteral("code.jump"));
    context.editor->revealRangeInCenter(range, ScrollType::Smooth);
    if (!preserveFocus)
        context.editor->focus();
}

ITextModel *AbstractEditorNavigationQuickAccessProvider::getModel(editor::ICodeEditor *editor) const
{
    return editor ? editor->getModel() : nullptr;
}

} // namespace nextpilot::plotscope::editor
