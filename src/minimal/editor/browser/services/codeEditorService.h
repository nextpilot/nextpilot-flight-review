#pragma once

// codeEditorService.h —— 对位 VSCode `editor/browser/services/codeEditorService.ts`
//（VSCode 1.148.0，commit 661626d0）。
//
// 本文件承载：ICodeEditorService（codeEditorService.ts:17 服务标识 + :19 接口）、
// ICodeEditorOpenHandler（:58）。
//
// 承载差异（如实标注）：
//   1. 接口的装饰类型注册/解析与 CSS 规则面（registerDecorationType :51、
//      listDecorationTypes :52、removeDecorationType :53、resolveDecorationOptions :54、
//      resolveDecorationCSSRules :55）依赖浏览器 DOM 样式表；本仓以 Qt/Scintilla 承载，
//      接口层默认替身（空句柄/空表），实现面见 abstractCodeEditorService.h。
//   2. openCodeEditor（:64）的 Promise<ICodeEditor | null> 承载为同步指针
//      （无候选 = nullptr）；Promise 展开差异登记于 base/common/lifecycle.h。
//   3. 差异面 onDidActiveCodeEditorChange 为产品自有成员（基准接口无对应），
//      供 editorStatus / workbench 消费。

#include <QList>
#include <QString>

#include <functional>
#include <memory>

#include "base/common/event.h"
#include "editor/browser/editorBrowser.h"
#include "editor/common/editorCommon.h"
#include "editor/common/model.h"
#include "platform/editor/common/editor.h"

namespace nextpilot::plotscope::workbench {
class IThemeService;
class ILanguageService;
class IConfigurationService;
struct IResourceEditorInput;
} // namespace nextpilot::plotscope::workbench

namespace nextpilot::plotscope::editor {

// codeEditorService.ts:58 `export interface ICodeEditorOpenHandler`：打开编辑器候选。
// 基准签名 (input, source, sideBySide) => Promise<ICodeEditor | null>；C++ 承载为
// std::function（返回 nullptr = 未处理，交下一个候选）。
using ICodeEditorOpenHandler =
    std::function<ICodeEditor *(const ITextResourceEditorInput &input, ICodeEditor *source, bool sideBySide)>;

// codeEditorService.ts:19 `export interface ICodeEditorService`。
class ICodeEditorService
{
public:
    virtual ~ICodeEditorService() = default;

    // 对位 getFocusedCodeEditor()（:44）：当前键盘聚焦的代码编辑器（无 = nullptr）。
    virtual ICodeEditor *getFocusedCodeEditor() const = 0;
    // 对位 getActiveCodeEditor()（:59）：当前激活组的代码编辑器（无聚焦时回退）。
    virtual ICodeEditor *getActiveCodeEditor() const = 0;

    // —— 编辑器注册面（:30-42）：注册/注销/列举 code editor 与 diff editor。 ——
    // 对位 :28 willCreateCodeEditor()。
    virtual void willCreateCodeEditor() {}
    // 对位 :29 addCodeEditor(editor)。
    virtual void addCodeEditor(ICodeEditor *editor) { (void)editor; }
    // 对位 :32 removeCodeEditor(editor)。
    virtual void removeCodeEditor(ICodeEditor *editor) { (void)editor; }
    // 对位 :33 listCodeEditors()。
    virtual QList<ICodeEditor *> listCodeEditors() const { return {}; }
    // 对位 :35 willCreateDiffEditor()。
    virtual void willCreateDiffEditor() {}
    // 对位 :36 addDiffEditor(editor)。
    virtual void addDiffEditor(IDiffEditor *editor) { (void)editor; }
    // 对位 :38 removeDiffEditor(editor)。
    virtual void removeDiffEditor(IDiffEditor *editor) { (void)editor; }
    // 对位 :39 listDiffEditors()。
    virtual QList<IDiffEditor *> listDiffEditors() const { return {}; }

    // —— 装饰类型注册面（:51-55）：依赖 DOM 样式表，接口层默认替身 ——
    // 对位 registerDecorationType(description, key, options, parentTypeKey?, editor?)（:51）。
    virtual std::unique_ptr<base::IDisposable> registerDecorationType(const QString &description, const QString &key,
                                                                      const IDecorationRenderOptions &options,
                                                                      const QString &parentTypeKey = QString(),
                                                                      ICodeEditor *editor = nullptr)
    {
        (void)description;
        (void)key;
        (void)options;
        (void)parentTypeKey;
        (void)editor;
        return nullptr;
    }
    // 对位 listDecorationTypes()（:52）。
    virtual QList<QString> listDecorationTypes() const { return {}; }
    // 对位 removeDecorationType(key)（:53）。
    virtual void removeDecorationType(const QString &key) { (void)key; }
    // 对位 resolveDecorationOptions(typeKey, writable)（:54）。
    virtual IModelDecorationOptions resolveDecorationOptions(const QString &typeKey, bool writable)
    {
        (void)typeKey;
        (void)writable;
        return IModelDecorationOptions{};
    }
    // 对位 resolveDecorationCSSRules(decorationTypeKey)（:55）：CSS 规则面本仓无 DOM
    // 载体，恒 nullptr（诚实缺口，见 abstractCodeEditorService.h）。
    virtual const void *resolveDecorationCSSRules(const QString &decorationTypeKey)
    {
        (void)decorationTypeKey;
        return nullptr;
    }

    // —— 模型属性面（:63-67）：默认替身 ——
    // 对位 setModelProperty(resource, key, value)（:63）。
    virtual void setModelProperty(const foundation::URI &resource, const QString &key, const QVariant &value)
    {
        (void)resource;
        (void)key;
        (void)value;
    }
    // 对位 getModelProperty(resource, key)（:64）：未设置 = 空 QVariant（对位 undefined）。
    virtual QVariant getModelProperty(const foundation::URI &resource, const QString &key)
    {
        (void)resource;
        (void)key;
        return {};
    }
    // 对位 setTransientModelProperty(model, key, value)（:66）。
    virtual void setTransientModelProperty(ITextModel *model, const QString &key, const QVariant &value)
    {
        (void)model;
        (void)key;
        (void)value;
    }
    // 对位 getTransientModelProperty(model, key)（:67）。
    virtual QVariant getTransientModelProperty(ITextModel *model, const QString &key)
    {
        (void)model;
        (void)key;
        return {};
    }
    // 对位 getTransientModelProperties(model)（:68）：未设置 = 空表（对位 undefined）。
    virtual QList<QPair<QString, QVariant>> getTransientModelProperties(ITextModel *model)
    {
        (void)model;
        return {};
    }

    // —— 打开与处理器面（:70-72） ——
    // 对位 openCodeEditor(input, source, sideBySide?)（:70）：同步承载，无候选 = nullptr。
    virtual ICodeEditor *openCodeEditor(const ITextResourceEditorInput &input, ICodeEditor *source,
                                        bool sideBySide = false)
    {
        (void)input;
        (void)source;
        (void)sideBySide;
        return nullptr;
    }
    // 对位 registerCodeEditorOpenHandler(handler)（:72）。
    virtual std::unique_ptr<base::IDisposable> registerCodeEditorOpenHandler(ICodeEditorOpenHandler handler)
    {
        (void)handler;
        return nullptr;
    }

    // 产品自有（基准无对应）：激活编辑器变化通知，editorStatus / workbench 消费。
    // 替身实现返回空句柄，调用方按"不订阅"处理。
    virtual std::unique_ptr<base::IDisposable> onDidActiveCodeEditorChange(std::function<void(ICodeEditor *)> listener)
    {
        (void)listener;
        return nullptr;
    }
};

// 对位 codeEditorService.ts 的 createCodeEditorWidget 工厂面：装配层经此创建编辑器，
// 不感知具体承载实现；实现落承载层（唯一 new 具体编辑器处）。QWidget 前置声明足够（返回契约指针）。
ICodeEditor *createTextCodeEditor(const workbench::IResourceEditorInput &ref, QWidget *parent,
                                  workbench::IThemeService *theme, workbench::ILanguageService *languages,
                                  workbench::IConfigurationService *configuration);

} // namespace nextpilot::plotscope::editor

namespace nextpilot::plotscope::editor::Extensions {
// 对位 codeEditorService.ts:17 `export const ICodeEditorService = createDecorator<...>('codeEditorService')`
// 的服务标识。
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<ICodeEditorService> CodeEditorService{
    "codeEditorService"};
} // namespace nextpilot::plotscope::editor::Extensions
