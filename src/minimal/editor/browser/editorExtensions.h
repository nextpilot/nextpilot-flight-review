#pragma once

// 对位 VSCode `src/vs/editor/browser/editorExtensions.ts` 的编辑器贡献注册面
// （1.148.0）。本文件承载其中与本仓相关的子集：registerEditorContribution /
// EditorContributionInstantiation / IEditorContributionDescription /
// EditorContributionRegistry + EditorExtensionsRegistry 命名空间。
// registerEditorAction / registerEditorCommand / registerDiffEditorContribution
// 随对应机制（EditorAction/EditorCommand/diff editor）立项时补齐，不预做空壳。
//
// 语言差异（逐条登记）：
//   - 基准 ctor 为 `{ new(editor: ICodeEditor, ...services) }`，服务经 DI 装饰器注入；
//     C++ 承载为工厂函数 `IEditorContribution *(ScintillaEditorWidget *)`，
//     服务由各贡献构造函数自行取用（编辑器可提供）。
//     工厂形参暂用具体编辑器类型而非 ICodeEditor：本仓 ICodeEditor 契约暂居
//     workbench/services/editor（L5），editor 层（L3）不可反向包含——分层守卫
//     check-arch-guard 强制；待 ICodeEditor 归位 editor/browser 后切换形参类型。
//   - 基准按模块顶层调用注册；C++ 以各贡献 .cpp 的静态初始化器承载（等价时点：
//     main 之前完成注册，编辑器构造时注册表已就绪）。

#include <functional>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>
#include <vector>
#include <memory>

#include "editor/common/editorCommon.h"
#include "platform/instantiation/common/instantiation.h"

namespace nextpilot::plotscope::scintillaeditor {
class ScintillaEditorWidget;
}

namespace nextpilot::plotscope::editor {

// 对位 EditorContributionInstantiation（editorExtensions.ts:34）：贡献的实例化时机。
// 语义逐字对位基准注释——
//   Eager                  编辑器构造即创建（可参与 saveViewState/restoreViewState）；
//   AfterFirstRender       首次渲染后至迟 50ms 创建；经 getContribution 显式请求则提前；
//   BeforeFirstInteraction 用户交互事件（鼠标/键盘）前创建；显式请求提前；
//   Eventually             空闲时创建，至迟编辑器创建后 5000ms；显式请求提前；
//   Lazy                   仅经 getContribution 显式请求时创建。
enum class EditorContributionInstantiation
{
    Eager,
    AfterFirstRender,
    BeforeFirstInteraction,
    Eventually,
    Lazy,
};

// 对位 registerEditorContribution 的 ctor 形参（editorExtensions.ts:552）。
// 返回裸指针：贡献以编辑器为 Qt 父对象（父子树兜底生命周期），dispose() 为显式契约。
using EditorContributionCtor = std::function<IEditorContribution *(scintillaeditor::ScintillaEditorWidget *editor)>;

// 对位 IEditorContributionDescription（editorExtensions.ts:67）。
struct IEditorContributionDescription
{
    QString id;                                    // 贡献 id（基准 contribution ID 常量，逐字）
    EditorContributionCtor ctor;                   // 构造工厂（语言差异见文件头）
    EditorContributionInstantiation instantiation; // 实例化时机
};

// 对位 registerEditorContribution（editorExtensions.ts:552）。
// 贡献的生命周期绑定到具体编辑器实例；编辑器构造时按 instantiation 实例化。
void registerEditorContribution(const QString &id, EditorContributionCtor ctor,
                                EditorContributionInstantiation instantiation);

// 对位 EditorContributionRegistry（editorExtensions.ts:592）。
class EditorContributionRegistry
{
public:
    // 对位 `public static readonly INSTANCE = new EditorContributionRegistry()`（:595）。
    static EditorContributionRegistry &INSTANCE();

    // 对位 registerEditorContribution（:604）：追加注册（同 id 重复注册为契约错误，忽略并保留首个）。
    void registerEditorContribution(const QString &id, EditorContributionCtor ctor,
                                    EditorContributionInstantiation instantiation);
    // 对位 getEditorContributions（:608）：返回副本。
    std::vector<IEditorContributionDescription> getEditorContributions() const;
    // 对位 getSomeEditorContributions（:616）：按 id 过滤。
    std::vector<IEditorContributionDescription> getSomeEditorContributions(const QStringList &ids) const;

private:
    EditorContributionRegistry() = default;
    std::vector<IEditorContributionDescription> m_editorContributions;
};

// 对位 EditorExtensionsRegistry 命名空间（editorExtensions.ts:567）。
namespace EditorExtensionsRegistry {
// 对位 getEditorContributions（:575）。
inline std::vector<IEditorContributionDescription> getEditorContributions()
{
    return EditorContributionRegistry::INSTANCE().getEditorContributions();
}
// 对位 getSomeEditorContributions（:579）。
inline std::vector<IEditorContributionDescription> getSomeEditorContributions(const QStringList &ids)
{
    return EditorContributionRegistry::INSTANCE().getSomeEditorContributions(ids);
}
} // namespace EditorExtensionsRegistry

// ============================================================================
// E1 命令面基建（对位 editorExtensions.ts :95-560 的 Command/EditorCommand/
// EditorAction/MultiEditorAction + EditorActionRegistry）。原先"随对应机制立项时
// 补齐"的 registerEditorAction / registerEditorCommand 在 E1-C1 单 PR 立项。
//
// 语言差异（逐条登记）：
//   - 基准 Command::register() 会写入 KeybindingsRegistry/MenuRegistry/CommandsRegistry
//     三处；本仓 keybinding 呈现走 SARibbon（workbench.contribution 聚合）、MenuRegistry
//     属 workbench 层，editor 层不可反向包含——故 EditorAction 只保存 menuOpts 数据面，
//     register 仅写入本仓 CommandsRegistry（platform 层，等价基准 CommandsRegistry
//     .registerCommand 分支）；键位/菜单呈现由 workbench 各 contribute 文件登记。
//   - 基准 EditorCommand::runEditorCommand 经 ICodeEditorService 取聚焦编辑器并
//     invokeWithinContext 求值 precondition；本仓以静态注入点 EditorProvider 承载
//     （workbench 装配时 setEditorProvider，默认走 ScintillaEditorWidget::fromFocus），
//     precondition 以谓词函数承载（基准 ContextKeyExpression → std::function<bool()>，
//     求值点一致：执行前）。
//   - 基准 runEditorCommand 返回 void | Promise<void>；C++ 同步返回 QVariant
//     （invalid 对位 undefined）。
//   - 基准 T extends EditorAction 以构造器泛型注册；C++ 以堆对象 + 注册表持有
//     （unique_ptr 所有权），取用走 EditorExtensionsRegistry::getEditorActions()。
//   - reportTelemetry：本仓无 ITelemetryService，空承载（登记 gap）。
// ============================================================================

// 对位 ICommandMenuOptions（editorExtensions.ts:81）。
struct ICommandMenuOptions
{
    QString menuId;
    QString title;
    QString icon;
};

// 对位 ICommandOptions（editorExtensions.ts:95）。
struct ICommandOptions
{
    QString id;
    std::function<bool()> precondition; // 载体差异：ContextKeyExpression | undefined → 谓词
    QVariantMap metadata;               // 对位 ICommandMetadata（commands.ts:39，QVariantMap 承载）
    QList<ICommandMenuOptions> menuOpts;
};

// 对位 abstract class Command（editorExtensions.ts:104）。
class Command
{
public:
    explicit Command(const ICommandOptions &opts);
    virtual ~Command() = default;

    QString id;          // 对位 :109 public readonly id
    std::function<bool()> precondition; // 对位 :110
    QVariantMap metadata;               // 对位 :113 metadata（ICommandMetadata → QVariantMap）

    // 对位 register（:118）：本仓承载只写 CommandsRegistry（差异见文件头块注释）。
    virtual void registerCommand();

protected:
    // 对位 runCommand(accessor, args)（:183 abstract）：子类实现。
    virtual QVariant runCommandImpl(const instantiation::ServicesAccessor &accessor, const QVariantMap &args) = 0;
};

// 对位 abstract class EditorCommand extends Command（editorExtensions.ts:278）。
class EditorCommand : public Command
{
public:
    using Command::Command;

    // 对位 runEditorCommand（:337 abstract）。
    virtual QVariant runEditorCommand(const instantiation::ServicesAccessor &accessor,
                                      scintillaeditor::ScintillaEditorWidget *editor,
                                      const QVariantMap &args) = 0;

    // 对位 runCommand（:345）：resolveFocusedEditor() → 无编辑器静默（基准 "well, at least
    // we tried..." :339）→ runEditorCommand。
    QVariant runCommandImpl(const instantiation::ServicesAccessor &accessor,
                            const QVariantMap &args) override;

    // 对位 static runEditorCommand 的取焦点逻辑（:307-311 getFocusedCodeEditor() ||
    // getActiveCodeEditor()）：以注入点承载。workbench 装配时 setEditorProvider；
    // 未注入时默认 ScintillaEditorWidget::fromFocus（等价基准 getFocusedCodeEditor）。
    using EditorProvider = std::function<scintillaeditor::ScintillaEditorWidget *()>;
    static void setEditorProvider(EditorProvider provider);
    static scintillaeditor::ScintillaEditorWidget *resolveFocusedEditor();
};

// 对位 IEditorActionContextMenuOptions（editorExtensions.ts:352）。
struct IEditorActionContextMenuOptions
{
    QString group;
    int order = 0;
};

// 对位 IActionOptions（editorExtensions.ts:357）。
struct IEditorActionOptions
{
    QString id;
    QString label;
    QString alias;
    std::function<bool()> precondition;
    QVariantMap metadata;
    QList<ICommandMenuOptions> menuOpts;
    QList<IEditorActionContextMenuOptions> contextMenuOpts;
};

// 对位 abstract class EditorAction extends EditorCommand（editorExtensions.ts:355）。
class EditorAction : public EditorCommand
{
public:
    explicit EditorAction(const IEditorActionOptions &opts);

    // 对位 :393-400 public readonly label/alias。
    const QString &label() const { return m_label; }
    const QString &alias() const { return m_alias; }

    // 对位 :403 runEditorCommand：reportTelemetry → run。
    QVariant runEditorCommand(const instantiation::ServicesAccessor &accessor,
                              scintillaeditor::ScintillaEditorWidget *editor,
                              const QVariantMap &args) override;

    // 对位 :427 abstract run(accessor, editor, args)。
    virtual QVariant run(const instantiation::ServicesAccessor &accessor,
                         scintillaeditor::ScintillaEditorWidget *editor,
                         const QVariantMap &args) = 0;

protected:
    // 对位 :410 reportTelemetry：本仓无遥测服务，空承载（登记 gap）。
    virtual void reportTelemetry(const instantiation::ServicesAccessor &accessor,
                                 scintillaeditor::ScintillaEditorWidget *editor);

private:
    QString m_label;
    QString m_alias;
};

// 对位 MultiEditorAction（editorExtensions.ts:436）：高优先实现先命中。
class MultiEditorAction : public EditorAction
{
public:
    using EditorAction::EditorAction;
    using Implementation = std::function<bool(const instantiation::ServicesAccessor &,
                                             scintillaeditor::ScintillaEditorWidget *, const QVariantMap &)>;
    // 对位 addImplementation（:447）：按优先级降序插入；返回值 dispose 由调用方管理，
    // 本仓登记为生命周期与动作同寿（登记差异）。
    void addImplementation(int priority, Implementation implementation);
    QVariant run(const instantiation::ServicesAccessor &accessor,
                 scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;

private:
    QList<QPair<int, Implementation>> m_implementations; // 降序排列
};

// 对位 registerEditorCommand（editorExtensions.ts:528）/ registerEditorAction（:533）：
// 写入动作注册表 + CommandsRegistry（差异见文件头块注释）。所有权移交注册表。
void registerEditorCommand(EditorCommand *editorCommand);
void registerEditorAction(EditorAction *action);

namespace EditorExtensionsRegistry {
// 对位 getEditorActions（editorExtensions.ts 无直接导出，注册表 :620 registerEditorAction
// 维护的列表读取面；命名跟随 getEditorContributions 先例）。
std::vector<EditorAction *> getEditorActions();
EditorCommand *getEditorCommand(const QString &id);
} // namespace EditorExtensionsRegistry

} // namespace nextpilot::plotscope::editor
