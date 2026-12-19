#pragma once

// 对位 VSCode `src/vs/editor/browser/widget/codeEditor/codeEditorContributions.ts`
// 的 CodeEditorContributions（1.148.0 :14，export class CodeEditorContributions）：
// 编辑器贡献的每实例装配件——收集注册表描述，按 EditorContributionInstantiation
// 策略实例化，缓存实例，get(id) 对位基准 get(:100)。
//
// 语言差异（逐条登记）：
//   - 基准构造注入 IInstantiationService（DI 容器 createInstance）；本仓无 DI 容器，
//     工厂直接创建（服务注入由各贡献构造自行取用）——载体差异，待 DI 立项后切换。
//   - 基准 `runWhenWindowIdle(..., 5000)` 承载 Eventually 策略；Qt 单线程承载为成员
//     QTimer（单次，5000ms；时点语义等价：至迟编辑器创建后 5s）。基准 dispose 里
//     clearTimeout，对应这里 stop()——定时器随本对象成员析构，不会晚于本对象触发。
//   - saveViewState/restoreViewState 的鸭子类型（typeof contribution.saveViewState）
//     由 IEditorContribution 的 hasViewState() 虚函数承载。

#include <QHash>
#include <QString>
#include <QTimer>
#include "editor/browser/editorExtensions.h"

namespace nextpilot::plotscope::editor {

class CodeEditorContributions final
{
public:
    // 对位 constructor（:32）：收集 EditorExtensionsRegistry 的全部贡献描述进 pending，
    // 并立即实例化 Eager（:55）；Eventually 挂 5s 定时器（:75）。
    // 只认 ICodeEditor 契约，不感知具体编辑器承载类型。
    explicit CodeEditorContributions(editor::ICodeEditor *editor);
    ~CodeEditorContributions(); // 未 dispose 的兜底：只清表（见 .cpp 注释）

    // 对位基类 Disposable.dispose：驱动全部实例 dispose 并清表。幂等。
    // 必须由使用方在编辑器仍完整时调用——实例 dispose 会经 ICodeEditor 契约回调宿主，
    // 析构期宿主的契约子对象虚表已回退，回调会落到纯虚槽（pure virtual method called）。
    void dispose();

    CodeEditorContributions(const CodeEditorContributions &) = delete;
    CodeEditorContributions &operator=(const CodeEditorContributions &) = delete;

    // 对位 onAfterCreateRenderedContent? 基准名 onAfterFirstRender（:58-61）：
    // 首次渲染后实例化 AfterFirstRender 档。
    void onAfterFirstRender();
    // 对位 onBeforeInteractionEvent（:107）：用户交互事件前实例化 BeforeFirstInteraction 档。
    void onBeforeInteractionEvent();

    // 对位 get（:100）：按 id 取实例；延迟策略的贡献在此强制实例化（_instantiateById :142）。
    IEditorContribution *get(const QString &id);

private:
    // 对位 _instantiateSome（:120）：实例化 pending 中指定策略的全部贡献。
    void instantiateSome(EditorContributionInstantiation instantiation);
    // 对位 _instantiateById（:142）。
    void instantiateById(const QString &id);

    editor::ICodeEditor *m_editor = nullptr;
    // dispose 已执行过（幂等判据，对位 Disposable._isDisposed）。
    bool m_disposed = false;
    // 对位 _pending（:24）：尚未实例化的描述，按 id 索引。
    QHash<QString, IEditorContributionDescription> m_pending;
    // 对位 _instances（:20）：已实例化贡献，按 id 索引。
    QHash<QString, IEditorContribution *> m_instances;
    // 对位 Eventually 档的 runWhenWindowIdle 句柄（基准 dispose 里 clearTimeout）。
    QTimer m_eventuallyTimer;
};

} // namespace nextpilot::plotscope::editor
