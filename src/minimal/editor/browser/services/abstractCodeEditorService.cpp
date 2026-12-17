#include "editor/browser/services/abstractCodeEditorService.h"

#include <utility>

namespace nextpilot::plotscope::editor {

// abstractCodeEditorService.ts:479-532 `export const _CSS_MAP`：装饰选项键 → CSS 属性
// 模板（{0} 为值占位）。CSS 数据面，Qt 样式表生成可用。
// 载体差异——TS 模块顶层 const ↔ C++ 静态 QMap，元素均为 QStringLiteral 字面量（构造不抛），
// 静态初始化期建表是本层既有模式。
// NOLINTNEXTLINE(bugprone-throwing-static-initialization)
const QMap<QString, QString> CSS_MAP = {
    {QStringLiteral("color"), QStringLiteral("color:{0} !important;")},
    {QStringLiteral("opacity"), QStringLiteral("opacity:{0};")},
    {QStringLiteral("backgroundColor"), QStringLiteral("background-color:{0};")},
    {QStringLiteral("outline"), QStringLiteral("outline:{0};")},
    {QStringLiteral("outlineColor"), QStringLiteral("outline-color:{0};")},
    {QStringLiteral("outlineStyle"), QStringLiteral("outline-style:{0};")},
    {QStringLiteral("outlineWidth"), QStringLiteral("outline-width:{0};")},
    {QStringLiteral("border"), QStringLiteral("border:{0};")},
    {QStringLiteral("borderColor"), QStringLiteral("border-color:{0};")},
    {QStringLiteral("borderRadius"), QStringLiteral("border-radius:{0};")},
    {QStringLiteral("borderSpacing"), QStringLiteral("border-spacing:{0};")},
    {QStringLiteral("borderStyle"), QStringLiteral("border-style:{0};")},
    {QStringLiteral("borderWidth"), QStringLiteral("border-width:{0};")},
    {QStringLiteral("fontStyle"), QStringLiteral("font-style:{0};")},
    {QStringLiteral("fontWeight"), QStringLiteral("font-weight:{0};")},
    {QStringLiteral("fontSize"), QStringLiteral("font-size:{0};")},
    {QStringLiteral("fontFamily"), QStringLiteral("font-family:{0};")},
    {QStringLiteral("textDecoration"), QStringLiteral("text-decoration:{0};")},
    {QStringLiteral("cursor"), QStringLiteral("cursor:{0};")},
    {QStringLiteral("letterSpacing"), QStringLiteral("letter-spacing:{0};")},
    {QStringLiteral("gutterIconPath"), QStringLiteral("background:{0} center center no-repeat;")},
    {QStringLiteral("gutterIconSize"), QStringLiteral("background-size:{0};")},
    {QStringLiteral("contentText"), QStringLiteral("content:'{0}';")},
    {QStringLiteral("contentIconPath"), QStringLiteral("content:{0};")},
    {QStringLiteral("margin"), QStringLiteral("margin:{0};")},
    {QStringLiteral("padding"), QStringLiteral("padding:{0};")},
    {QStringLiteral("width"), QStringLiteral("width:{0};")},
    {QStringLiteral("height"), QStringLiteral("height:{0};")},
    {QStringLiteral("verticalAlign"), QStringLiteral("vertical-align:{0};")},
};

// abstractCodeEditorService.ts:873-875 CSSNameHelper.getClassName。
QString CSSNameHelper::getClassName(const QString &key, ModelDecorationCSSRuleType type)
{
    return QStringLiteral("ced-") + key + QLatin1Char('-') + QString::number(static_cast<int>(type));
}

// abstractCodeEditorService.ts:877-888 CSSNameHelper.getSelector。
QString CSSNameHelper::getSelector(const QString &key, const QString &parentKey, ModelDecorationCSSRuleType ruleType)
{
    QString selector = QStringLiteral(".monaco-editor .") + getClassName(key, ruleType);
    if (!parentKey.isEmpty())
        selector = selector + QLatin1Char('.') + getClassName(parentKey, ruleType);
    if (ruleType == ModelDecorationCSSRuleType::BeforeContentClassName)
        selector += QStringLiteral("::before");
    else if (ruleType == ModelDecorationCSSRuleType::AfterContentClassName)
        selector += QStringLiteral("::after");
    return selector;
}

// —— GlobalStyleSheet（:449-466）：规则文本内存登记，渲染应用未实现（差异 1）。 ——
void GlobalStyleSheet::insertRule(const QString &selector, const QString &rule)
{
    rules.append(selector + QStringLiteral(" { ") + rule + QStringLiteral(" }"));
}

void GlobalStyleSheet::removeRulesContainingSelector(const QString &ruleName)
{
    rules.erase(
        std::remove_if(rules.begin(), rules.end(), [&ruleName](const QString &r) { return r.contains(ruleName); }),
        rules.end());
}

// —— RefCountedStyleSheet（:280-342）。 ——
RefCountedStyleSheet::RefCountedStyleSheet(AbstractCodeEditorService *parent, const QString &editorId)
    : m_parent(parent), m_editorId(editorId)
{
}

void RefCountedStyleSheet::unref()
{
    // 对位 :293-302：归零移除样式表并从服务注销。
    if (--m_refCount == 0)
        m_parent->removeEditorStyleSheets(m_editorId);
}

// —— DecorationCSSRules（:640-860）：类名生成 + 规则登记；主题色展开与主题监听
// 未实现（差异 1/2）。 ——
DecorationCSSRules::DecorationCSSRules(ModelDecorationCSSRuleType ruleType, ProviderArguments args)
    : m_ruleType(ruleType), m_providerArgs(std::move(args))
{
    m_className = CSSNameHelper::getClassName(m_providerArgs.key, m_ruleType);
    m_hasLetterSpacing = !m_providerArgs.options.letterSpacing.isEmpty();
    if (!hasContent())
        return;
    // 对位基准 :708-857 的 CSS 生成：无 DOM，登记 selector + 选项键集（不展开值）。
    const QString selector = CSSNameHelper::getSelector(m_providerArgs.key, m_providerArgs.parentTypeKey, m_ruleType);
    if (m_providerArgs.styleSheet)
    {
        m_providerArgs.styleSheet->insertRule(selector, QStringLiteral("/* carrier: rule text registry */"));
    }
}

// —— DecorationTypeOptionsProvider（:345-438）。 ——
DecorationTypeOptionsProvider::DecorationTypeOptionsProvider(const QString &description, ProviderArguments args)
    : m_description(description), m_args(std::move(args)), m_styleSheet(m_args.styleSheet)
{
    // 对位 :353-412：主类型生成 className/inlineClassName/glyphMargin 类名组。
    // 基准 styleSheet.ref()（:355）。
    if (m_styleSheet)
        m_styleSheet->ref();
    if (m_styleSheet)
    {
        m_classNameRules = std::make_unique<DecorationCSSRules>(ModelDecorationCSSRuleType::ClassName, m_args);
        m_inlineClassNameRules =
            std::make_unique<DecorationCSSRules>(ModelDecorationCSSRuleType::InlineClassName, m_args);
        m_glyphMarginRules =
            std::make_unique<DecorationCSSRules>(ModelDecorationCSSRuleType::GlyphMarginClassName, m_args);
    }
    m_isWholeLine = m_args.options.isWholeLine;
}

IModelDecorationOptions DecorationTypeOptionsProvider::getOptions(AbstractCodeEditorService &, bool writable)
{
    // 对位 :416-434：writable 时聚合派生面。本仓 CSS 类名面未接入渲染（差异 1），
    // 选项子集承载（基准字段 className/glyphMarginClassName/isWholeLine/stickiness）。
    IModelDecorationOptions out;
    out.description = m_description;
    // 对位基准 :533 this.stickiness = options.rangeBehavior、:568 stickiness: this.stickiness。
    out.stickiness = m_args.options.rangeBehavior;
    if (writable && m_classNameRules && m_classNameRules->hasContent())
        out.className = m_classNameRules->className();
    out.isWholeLine = m_isWholeLine;
    return out;
}

void DecorationTypeOptionsProvider::dispose()
{
    // 对位 :436-438：注销样式表引用。
    if (m_styleSheet)
        m_styleSheet->unref();
}

// —— DecorationSubTypeOptionsProvider（:359-392）。 ——
DecorationSubTypeOptionsProvider::DecorationSubTypeOptionsProvider(ProviderArguments args)
    : m_parentTypeKey(args.parentTypeKey), m_args(std::move(args)), m_styleSheet(m_args.styleSheet)
{
    // 对位 :368-378：子类型生成 before/afterContent 类名组。
    if (m_styleSheet)
        m_styleSheet->ref();
    if (m_styleSheet)
    {
        m_beforeContentRules =
            std::make_unique<DecorationCSSRules>(ModelDecorationCSSRuleType::BeforeContentClassName, m_args);
        m_afterContentRules =
            std::make_unique<DecorationCSSRules>(ModelDecorationCSSRuleType::AfterContentClassName, m_args);
    }
}

IModelDecorationOptions DecorationSubTypeOptionsProvider::getOptions(AbstractCodeEditorService &service, bool)
{
    // 对位 :380-393：先解析父类型可写选项，再叠加 before/afterContent 类名。
    IModelDecorationOptions out = service.resolveDecorationOptions(m_parentTypeKey, true);
    if (m_beforeContentRules && m_beforeContentRules->hasContent())
        out.className = m_beforeContentRules->className();
    if (m_afterContentRules && m_afterContentRules->hasContent())
        out.className = m_afterContentRules->className();
    return out;
}

void DecorationSubTypeOptionsProvider::dispose()
{
    if (m_styleSheet)
        m_styleSheet->unref();
}

// —— ModelTransientSettingWatcher（:262-278）。 ——
ModelTransientSettingWatcher::ModelTransientSettingWatcher(const QString &uriText, ITextModel *model,
                                                           AbstractCodeEditorService *owner)
    : uri(uriText)
{
    // 对位 :271：模型 dispose 时由服务回收 watcher。
    m_willDispose = model->onWillDispose()([owner, this]() { owner->removeWatcher(this); });
}

// —— AbstractCodeEditorService（:29-187）。 ——
AbstractCodeEditorService::AbstractCodeEditorService() : base::Disposable()
{
    // 对位 :45-49：初始空表。
}

void AbstractCodeEditorService::willCreateCodeEditor() { m_onWillCreateCodeEditor.fire(); }

void AbstractCodeEditorService::addCodeEditor(ICodeEditor *editor)
{
    // 对位 :50-53：getId 键注册 + 事件。
    m_codeEditors.insert(editor->getId(), editor);
    m_onCodeEditorAdd.fire(editor);
}

void AbstractCodeEditorService::removeCodeEditor(ICodeEditor *editor)
{
    // 对位 :55-58：移除命中才发事件。
    if (m_codeEditors.remove(editor->getId()) > 0)
        m_onCodeEditorRemove.fire(editor);
}

QList<ICodeEditor *> AbstractCodeEditorService::listCodeEditors() const { return m_codeEditors.values(); }

void AbstractCodeEditorService::willCreateDiffEditor() { m_onWillCreateDiffEditor.fire(); }

void AbstractCodeEditorService::addDiffEditor(IDiffEditor *editor)
{
    m_diffEditors.insert(editor->getId(), editor);
    m_onDiffEditorAdd.fire(editor);
}

void AbstractCodeEditorService::removeDiffEditor(IDiffEditor *editor)
{
    if (m_diffEditors.remove(editor->getId()) > 0)
        m_onDiffEditorRemove.fire(editor);
}

QList<IDiffEditor *> AbstractCodeEditorService::listDiffEditors() const { return m_diffEditors.values(); }

GlobalStyleSheet *AbstractCodeEditorService::getOrCreateGlobalStyleSheet()
{
    // 对位 :66-70：惰性建全局表。
    if (!m_globalStyleSheet)
        m_globalStyleSheet = std::make_unique<GlobalStyleSheet>();
    return m_globalStyleSheet.get();
}

GlobalStyleSheet *AbstractCodeEditorService::getOrCreateStyleSheet(ICodeEditor *editor)
{
    // 对位 :72-86：无 shadow DOM 概念，统一全局表（载体差异，文件头差异 1）。
    (void)editor;
    return getOrCreateGlobalStyleSheet();
}

std::unique_ptr<base::IDisposable>
AbstractCodeEditorService::registerDecorationType(const QString &description, const QString &key,
                                                  const IDecorationRenderOptions &options, const QString &parentTypeKey,
                                                  ICodeEditor *editor)
{
    // 对位 :88-124：provider 按 key 建档，refCount 引用计数，注册即发事件。
    IModelDecorationOptionsProvider *provider = m_decorationOptionProviders.value(key, nullptr);
    if (!provider)
    {
        ProviderArguments providerArgs;
        providerArgs.styleSheet = getOrCreateStyleSheet(editor);
        providerArgs.key = key;
        providerArgs.parentTypeKey = parentTypeKey;
        providerArgs.options = options;
        if (parentTypeKey.isEmpty())
        {
            provider = new DecorationTypeOptionsProvider(description, providerArgs);
        }
        else
        {
            provider = new DecorationSubTypeOptionsProvider(providerArgs);
        }
        m_decorationOptionProviders.insert(key, provider);
        m_onDecorationTypeRegistered.fire(key);
    }
    provider->refCount++;
    const QString keySnapshot = key;
    return base::toDisposable([this, keySnapshot]() { removeDecorationType(keySnapshot); });
}

QList<QString> AbstractCodeEditorService::listDecorationTypes() const { return m_decorationOptionProviders.keys(); }

void AbstractCodeEditorService::removeDecorationType(const QString &key)
{
    // 对位 :109-122：计数归零才回收并广播编辑器清理。
    IModelDecorationOptionsProvider *provider = m_decorationOptionProviders.value(key, nullptr);
    if (!provider)
        return;
    provider->refCount--;
    if (provider->refCount <= 0)
    {
        m_decorationOptionProviders.remove(key);
        provider->dispose();
        delete provider;
        const QList<ICodeEditor *> editors = listCodeEditors();
        for (ICodeEditor *ed : editors)
        {
            // 对位 :117 ed.removeDecorationsByType(key)：本仓 ICodeEditor 尚无该成员，
            // 面向各编辑器的装饰清理随编辑器批次补齐（登记缺口，不虚标）。
            (void)ed;
        }
    }
}

IModelDecorationOptions AbstractCodeEditorService::resolveDecorationOptions(const QString &typeKey, bool writable)
{
    // 对位 :115-119：未知键报错（基准 throw，C++ 断言 + 空选项承载）。
    IModelDecorationOptionsProvider *provider = m_decorationOptionProviders.value(typeKey, nullptr);
    Q_ASSERT_X(provider != nullptr, "resolveDecorationOptions", "Unknown decoration type key");
    if (!provider)
        return IModelDecorationOptions{};
    return provider->getOptions(*this, writable);
}

const void *AbstractCodeEditorService::resolveDecorationCSSRules(const QString &decorationTypeKey)
{
    // 对位 :121-124：无 provider 返回 null；CSS 规则面恒 nullptr（差异 1）。
    IModelDecorationOptionsProvider *provider = m_decorationOptionProviders.value(decorationTypeKey, nullptr);
    if (!provider)
        return nullptr;
    return provider->resolveDecorationCSSRules();
}

void AbstractCodeEditorService::setModelProperty(const foundation::URI &resource, const QString &key,
                                                 const QVariant &value)
{
    // 对位 :129-141：resource.toString() 键的内嵌表。
    const QString resourceKey = resource.toString();
    m_modelProperties[resourceKey].insert(key, value);
}

QVariant AbstractCodeEditorService::getModelProperty(const foundation::URI &resource, const QString &key)
{
    // 对位 :143-149：未设置 = 空 QVariant（对位 undefined）。
    const auto resourceIt = m_modelProperties.constFind(resource.toString());
    if (resourceIt == m_modelProperties.constEnd())
        return {};
    return resourceIt->value(key);
}

void AbstractCodeEditorService::setTransientModelProperty(ITextModel *model, const QString &key, const QVariant &value)
{
    // 对位 :151-166：watcher 建档 + 值变化才发事件。
    const QString uriText = model->uri().toString();
    ModelTransientSettingWatcher *watcher = m_transientWatchers.value(uriText, nullptr);
    if (!watcher)
    {
        watcher = new ModelTransientSettingWatcher(uriText, model, this);
        m_transientWatchers.insert(uriText, watcher);
    }
    if (watcher->get(key) != value)
    {
        watcher->set(key, value);
        m_onDidChangeTransientModelProperty.fire(model);
    }
}

QVariant AbstractCodeEditorService::getTransientModelProperty(ITextModel *model, const QString &key)
{
    // 对位 :168-174。
    const ModelTransientSettingWatcher *watcher = m_transientWatchers.value(model->uri().toString(), nullptr);
    return watcher ? watcher->get(key) : QVariant();
}

QList<QPair<QString, QVariant>> AbstractCodeEditorService::getTransientModelProperties(ITextModel *model)
{
    // 对位 :176-182：未设置 = 空表（对位 undefined）。
    const ModelTransientSettingWatcher *watcher = m_transientWatchers.value(model->uri().toString(), nullptr);
    if (!watcher)
        return {};
    QList<QPair<QString, QVariant>> out;
    for (const QString &key : watcher->keys())
        out.append({key, watcher->get(key)});
    return out;
}

ICodeEditor *AbstractCodeEditorService::openCodeEditor(const ITextResourceEditorInput &input, ICodeEditor *source,
                                                       bool sideBySide)
{
    // 对位 :175-181：处理器链首个非空候选；同步承载（无 Promise）。
    for (const ICodeEditorOpenHandler &handler : m_codeEditorOpenHandlers.values())
    {
        if (ICodeEditor *candidate = handler(input, source, sideBySide))
            return candidate;
    }
    return nullptr;
}

std::unique_ptr<base::IDisposable>
AbstractCodeEditorService::registerCodeEditorOpenHandler(ICodeEditorOpenHandler handler)
{
    // 对位 :183-186：unshift + 摘除句柄。
    const std::function<void()> remove = m_codeEditorOpenHandlers.unshift(std::move(handler));
    return base::toDisposable(std::move(remove));
}

} // namespace nextpilot::plotscope::editor
