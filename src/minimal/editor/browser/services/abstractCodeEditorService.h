#pragma once

// abstractCodeEditorService.h —— 对位 VSCode
// `editor/browser/services/abstractCodeEditorService.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件承载：AbstractCodeEditorService（abstractCodeEditorService.ts:22）、
// ModelTransientSettingWatcher（:262）、RefCountedStyleSheet（:280）、
// DecorationTypeOptionsProvider（:344）、DecorationSubTypeOptionsProvider（:359）、
// DecorationCSSRules（:374）、GlobalStyleSheet（:449）、CSSNameHelper（:467）、
// _CSS_MAP（:479）、ModelDecorationCSSRuleType（:534）、IModelDecorationOptionsProvider（:538）、
// ProviderArguments（:546）。
//
// 承载差异（如实标注）：
//   1. 样式表面（GlobalStyleSheet/RefCountedStyleSheet/DecorationCSSRules 与
//      resolveDecorationCSSRules）依赖浏览器 DOM `<style>` 节点；本仓无 DOM，规则文本
//      仅在内存登记（insertRule/removeRule 载体），渲染应用未实现——Qt 样式表生成是
//      后续批次项。
//   2. DecorationTypeOptionsProvider 的主题色/尺寸展开（themeService 依赖 + CSS 生成）
//      未实现：getOptions 返回注册时的原始选项（writable 面对位基准 :357 getOptions）。
//   3. ModelTransientSettingWatcher 的 onWillDispose 挂接承载（:276），watcher 生命周期
//      由服务管理。

#include <QMap>
#include <QString>
#include <QVariant>

#include <functional>
#include <memory>

#include "base/common/event.h"
#include "base/common/lifecycle.h"
#include "base/common/linkedList.h"
#include "editor/browser/editorBrowser.h"
#include "editor/browser/services/codeEditorService.h"

namespace nextpilot::plotscope::editor {

// 前置声明（C++ 承载差异）：基准 abstractCodeEditorService.ts 先定义
// AbstractCodeEditorService，再由各 provider / stylesheet / watcher 引用；本文件按
// C++ 依赖顺序将主类定义置于其后，故先声明该类型，语义与基准一致。
class AbstractCodeEditorService;

// abstractCodeEditorService.ts:861 `const enum ModelDecorationCSSRuleType`
//（基准值序原样保留）。
enum class ModelDecorationCSSRuleType
{
    ClassName = 0,
    InlineClassName = 1,
    GlyphMarginClassName = 2,
    BeforeContentClassName = 3,
    AfterContentClassName = 4,
    BeforeInjectedTextClassName = 5,
    AfterInjectedTextClassName = 6,
};

// abstractCodeEditorService.ts:538 `export interface IModelDecorationOptionsProvider`。
class IModelDecorationOptionsProvider
{
public:
    virtual ~IModelDecorationOptionsProvider() = default;

    int refCount = 0; // 对位 refCount（注册引用计数，removeDecorationType 递减回收）

    // 对位 :539 getOptions(codeEditorService, writable)：返回装饰选项。
    // 基准 codeEditorService 为可变引用（内部可 resolveDecorationOptions），C++ 承载用非 const 引用。
    virtual IModelDecorationOptions getOptions(AbstractCodeEditorService &service, bool writable) = 0;
    // 对位 :541 dispose()。
    virtual void dispose() {}
    // 对位 :543 resolveDecorationCSSRules()：CSS 规则面本仓无 DOM 载体，恒 nullptr。
    virtual const void *resolveDecorationCSSRules() { return nullptr; }
};

// abstractCodeEditorService.ts:546 `interface ProviderArguments`。
// 载体差异：基准 styleSheet 为 GlobalStyleSheet | RefCountedStyleSheet 联合；C++
// 统一以 GlobalStyleSheet* 承载（RefCountedStyleSheet 内嵌 sheet 成员，取址传入）。
struct ProviderArguments
{
    class GlobalStyleSheet *styleSheet = nullptr; // 对位 styleSheet
    QString key;                                  // 对位 key: string
    QString parentTypeKey;                        // 对位 parentTypeKey?: string（空 = 无父类型）
    IDecorationRenderOptions options;             // 对位 options: IDecorationRenderOptions
};

// abstractCodeEditorService.ts:449-466 `export class GlobalStyleSheet`：全局样式表。
// 基准持 HTMLStyleElement 写 CSS；本仓无 DOM，selector/rule 文本内存登记（差异 1）。
class GlobalStyleSheet
{
public:
    // 对位 :455 ref()：全局表无生命周期回收，空实现（基准同）。
    void ref() {}
    // 对位 :458 unref()：同上。
    void unref() {}
    // 对位 :461 insertRule(selector, rule)：规则文本登记。
    void insertRule(const QString &selector, const QString &rule);
    // 对位 :464 removeRulesContainingSelector(ruleName)。
    void removeRulesContainingSelector(const QString &ruleName);

    QList<QString> rules; // 登记的规则文本（渲染应用未实现，差异 1）
};

// abstractCodeEditorService.ts:280-342 `class RefCountedStyleSheet`：编辑器级
// 引用计数样式表。引用计数归零即从服务注销（对位 :297-303 unref）。
class RefCountedStyleSheet
{
public:
    RefCountedStyleSheet(AbstractCodeEditorService *parent, const QString &editorId);

    // 对位 :289 ref()。
    void ref() { ++m_refCount; }
    // 对位 :293 unref()：归零回收。
    void unref();
    // 对位 :300 insertRule(selector, rule)：委托内嵌全局表。
    void insertRule(const QString &selector, const QString &rule) { sheet.insertRule(selector, rule); }
    // 对位 :303 removeRulesContainingSelector(ruleName)。
    void removeRulesContainingSelector(const QString &ruleName) { sheet.removeRulesContainingSelector(ruleName); }

    GlobalStyleSheet sheet; // 对位 get sheet()：内嵌样式表面

private:
    AbstractCodeEditorService *m_parent;
    QString m_editorId;
    int m_refCount = 0;
};

// abstractCodeEditorService.ts:640 `class DecorationCSSRules`：CSS 规则生成器。
// 基准按主题色/单位展开生成 CSS 文本；本仓无 DOM 渲染载体，类名生成与规则登记
// 承载（差异 1），主题监听不承载（差异 2）。
class DecorationCSSRules
{
public:
    DecorationCSSRules(ModelDecorationCSSRuleType ruleType, ProviderArguments args);

    // 对位基准 hasContent：登记面 = 有类名。
    bool hasContent() const { return !m_className.isEmpty(); }
    // 对位基准 className：CSSNameHelper 生成。
    QString className() const { return m_className; }
    // 对位基准 hasLetterSpacing：letterSpacing 选项存在即真（基准 :731 同语义）。
    bool hasLetterSpacing() const { return m_hasLetterSpacing; }
    // 对位基准 resolveDecorationCSSRules()：无 DOM 样式表，恒 nullptr。
    const void *resolveDecorationCSSRules() { return nullptr; }
    // 对位基准 dispose()：注销主题监听（本仓无监听，空）。
    void dispose() {}

private:
    QString m_className;
    bool m_hasLetterSpacing = false;
    ModelDecorationCSSRuleType m_ruleType;
    ProviderArguments m_providerArgs;
};

// abstractCodeEditorService.ts:345 `export class DecorationTypeOptionsProvider`
// implements IModelDecorationOptionsProvider：主类型 provider。基准构造按主题展开
// CSS 类名；本仓生成类名 + 登记规则，主题色展开未实现（差异 2）。
class DecorationTypeOptionsProvider : public IModelDecorationOptionsProvider
{
public:
    DecorationTypeOptionsProvider(const QString &description, ProviderArguments args);

    IModelDecorationOptions getOptions(AbstractCodeEditorService &service, bool writable) override;
    void dispose() override;

private:
    QString m_description;
    ProviderArguments m_args;
    GlobalStyleSheet *m_styleSheet = nullptr;
    std::unique_ptr<DecorationCSSRules> m_classNameRules;
    std::unique_ptr<DecorationCSSRules> m_inlineClassNameRules;
    std::unique_ptr<DecorationCSSRules> m_glyphMarginRules;
    bool m_isWholeLine = false;
};

// abstractCodeEditorService.ts:359 `export class DecorationSubTypeOptionsProvider`
// implements IModelDecorationOptionsProvider：子类型 provider（parentTypeKey 存在时）。
// 对位 :363-378：getOptions 先解析父类型可写选项再叠加 before/afterContent 类名。
class DecorationSubTypeOptionsProvider : public IModelDecorationOptionsProvider
{
public:
    DecorationSubTypeOptionsProvider(ProviderArguments args);

    IModelDecorationOptions getOptions(AbstractCodeEditorService &service, bool writable) override;
    void dispose() override;

private:
    QString m_parentTypeKey;
    ProviderArguments m_args;
    GlobalStyleSheet *m_styleSheet = nullptr;
    std::unique_ptr<DecorationCSSRules> m_beforeContentRules;
    std::unique_ptr<DecorationCSSRules> m_afterContentRules;
};

// abstractCodeEditorService.ts:871-889 `class CSSNameHelper`。
class CSSNameHelper
{
public:
    CSSNameHelper() = delete;
    // 对位 :873 getClassName(key, type)：'ced-' + key + '-' + type。
    static QString getClassName(const QString &key, ModelDecorationCSSRuleType type);
    // 对位 :877 getSelector(key, parentKey, ruleType)：'.monaco-editor .' 前缀 +
    // before/after 伪元素后缀。
    static QString getSelector(const QString &key, const QString &parentKey, ModelDecorationCSSRuleType ruleType);
};

// abstractCodeEditorService.ts:479 `const _CSS_MAP`：装饰选项键 → CSS 属性名映射
//（CSS 数据面，Qt 样式表生成可用）。
extern const QMap<QString, QString> CSS_MAP;

// abstractCodeEditorService.ts:262 `export class ModelTransientSettingWatcher`：
// 单模型瞬态属性表（模型 dispose 时由服务回收）。
class ModelTransientSettingWatcher
{
public:
    ModelTransientSettingWatcher(const QString &uri, ITextModel *model, AbstractCodeEditorService *owner);

    const QString uri;

    // 对位 :272 set(key, value)。
    void set(const QString &key, const QVariant &value) { m_values.insert(key, value); }
    // 对位 :274 get(key)：未设置 = 空 QVariant（对位 undefined）。
    QVariant get(const QString &key) const { return m_values.value(key); }
    // 对位 :276 keys()。
    QList<QString> keys() const { return m_values.keys(); }

private:
    QMap<QString, QVariant> m_values;
    std::unique_ptr<base::IDisposable> m_willDispose; // 对位 _register(model.onWillDispose(...))
};

// abstractCodeEditorService.ts:29 `export abstract class AbstractCodeEditorService
// extends Disposable implements ICodeEditorService`。
class AbstractCodeEditorService : public base::Disposable, public ICodeEditorService
{
public:
    AbstractCodeEditorService();

    // —— 编辑器注册面（基准 :40-64） ——
    void willCreateCodeEditor() override;
    void addCodeEditor(ICodeEditor *editor) override;
    void removeCodeEditor(ICodeEditor *editor) override;
    QList<ICodeEditor *> listCodeEditors() const override;
    void willCreateDiffEditor() override;
    void addDiffEditor(IDiffEditor *editor) override;
    void removeDiffEditor(IDiffEditor *editor) override;
    QList<IDiffEditor *> listDiffEditors() const override;

    // —— 装饰类型注册面（基准 :88-124） ——
    std::unique_ptr<base::IDisposable> registerDecorationType(const QString &description, const QString &key,
                                                              const IDecorationRenderOptions &options,
                                                              const QString &parentTypeKey = QString(),
                                                              ICodeEditor *editor = nullptr) override;
    QList<QString> listDecorationTypes() const override;
    void removeDecorationType(const QString &key) override;
    IModelDecorationOptions resolveDecorationOptions(const QString &typeKey, bool writable) override;
    const void *resolveDecorationCSSRules(const QString &decorationTypeKey) override;

    // —— 模型属性面（基准 :129-162） ——
    void setModelProperty(const foundation::URI &resource, const QString &key, const QVariant &value) override;
    QVariant getModelProperty(const foundation::URI &resource, const QString &key) override;
    void setTransientModelProperty(ITextModel *model, const QString &key, const QVariant &value) override;
    QVariant getTransientModelProperty(ITextModel *model, const QString &key) override;
    QList<QPair<QString, QVariant>> getTransientModelProperties(ITextModel *model) override;

    // —— 打开与处理器面（基准 :174-186） ——
    ICodeEditor *openCodeEditor(const ITextResourceEditorInput &input, ICodeEditor *source,
                                bool sideBySide = false) override;
    std::unique_ptr<base::IDisposable> registerCodeEditorOpenHandler(ICodeEditorOpenHandler handler) override;

    // 对位 :170 abstract getActiveCodeEditor()：留给实现方。
    ICodeEditor *getActiveCodeEditor() const override = 0;

    // 对位 :71 onDecorationTypeRegistered 事件（protected _onDecorationTypeRegistered）。
    foundation::Event<const QString &> onDecorationTypeRegistered() const
    {
        return m_onDecorationTypeRegistered.event();
    }

protected:
    // 对位 :68 _createGlobalStyleSheet()：Qt 载体下同为内存登记表。
    GlobalStyleSheet *createGlobalStyleSheet();

private:
    friend class RefCountedStyleSheet;
    friend class ModelTransientSettingWatcher;

    // 对位 :86 _removeEditorStyleSheets(editorId)：编辑器级样式表注销。
    void removeEditorStyleSheets(const QString &editorId) { m_editorStyleSheets.remove(editorId); }
    // 对位 :261 _removeWatcher(w)：瞬态 watcher 注销。
    void removeWatcher(ModelTransientSettingWatcher *watcher) { m_transientWatchers.remove(watcher->uri); }

    // 对位 :75-79 _getOrCreateGlobalStyleSheet/_createGlobalStyleSheet。
    GlobalStyleSheet *getOrCreateGlobalStyleSheet();
    // 对位 :80-94 _getOrCreateStyleSheet(editor)：编辑器无 shadow DOM 概念，
    // 统一回落全局表（载体差异）。
    GlobalStyleSheet *getOrCreateStyleSheet(ICodeEditor *editor);

    // 对位 :53-60 事件源。
    foundation::Emitter<void> m_onWillCreateCodeEditor;
    foundation::Emitter<ICodeEditor *> m_onCodeEditorAdd;
    foundation::Emitter<ICodeEditor *> m_onCodeEditorRemove;
    foundation::Emitter<void> m_onWillCreateDiffEditor;
    foundation::Emitter<IDiffEditor *> m_onDiffEditorAdd;
    foundation::Emitter<IDiffEditor *> m_onDiffEditorRemove;
    foundation::Emitter<ITextModel *> m_onDidChangeTransientModelProperty;
    foundation::Emitter<QString> m_onDecorationTypeRegistered;

    // 对位 :61-62 编辑器注册表（基准 object 字典，键 = editor.getId()）。
    QMap<QString, ICodeEditor *> m_codeEditors;
    QMap<QString, IDiffEditor *> m_diffEditors;
    std::unique_ptr<GlobalStyleSheet> m_globalStyleSheet;                         // 对位 :63 _globalStyleSheet
    QMap<QString, IModelDecorationOptionsProvider *> m_decorationOptionProviders; // 对位 :64
    QMap<QString, RefCountedStyleSheet *> m_editorStyleSheets;                    // 对位 :65
    base::LinkedList<ICodeEditorOpenHandler> m_codeEditorOpenHandlers;            // 对位 :66

    // 对位 :127-128 瞬态 watcher 表与模型属性表。
    QMap<QString, ModelTransientSettingWatcher *> m_transientWatchers;
    QMap<QString, QMap<QString, QVariant>> m_modelProperties;
};

} // namespace nextpilot::plotscope::editor
