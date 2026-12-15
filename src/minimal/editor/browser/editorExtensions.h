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
#include <vector>

#include "editor/common/editorCommon.h"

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

} // namespace nextpilot::plotscope::editor
