#pragma once

// 对位 VSCode editor/common/services/resolverService.ts：ITextModelService 三件套。
// C++ 承载：基准 Promise<IReference<T>> → base::IReference<T> 借条（未解析
// object() 为空，onDidResolve/onDidReject 两条终态事件，dispose 取消或归还引用）；
// ITextEditorModel 继承 platform/editor/common/editor.h 的 IResolvableEditorModel。
// 方法名逐字对齐基准。

#include "base/common/lifecycle.h"
#include "base/common/event.h"
#include "base/common/lifecycle.h"
#include "base/common/uri.h"
#include "editor/common/model.h"
#include "platform/editor/common/editor.h"
#include "platform/instantiation/common/instantiation.h"

#include <memory>
#include <QString>

namespace nextpilot::plotscope::editor {

// 对位基准 ITextEditorModel（resolverService.ts:52）：继承 IResolvableEditorModel。
class ITextEditorModel : public IResolvableEditorModel
{
public:
    ~ITextEditorModel() override = default;

    // 对位基准 onWillDispose: Event<void>。
    virtual foundation::Event<void> onWillDispose() const = 0;

    // 对位基准 textEditorModel: ITextModel | null。
    virtual ITextModel *textEditorModel() const = 0;

    // 对位基准 createSnapshot(): ITextSnapshot | null。
    virtual std::unique_ptr<ITextSnapshot> createSnapshot() const = 0;

    // 对位基准 isReadonly(): boolean | IMarkdownString（本仓只需 bool）。
    virtual bool isReadonly() const = 0;

    // 对位基准 getLanguageId(): string | undefined。
    virtual QString getLanguageId() const = 0;

    // editorStatus 状态栏项数据源（对位基准 ITextEditorModel 的 encoding/EOL/options 委托面）。
    // 带默认实现，避免破坏既有实现者；SimpleTextEditorModel 覆写为从 ITextModel 透出。
    virtual QString getEncoding() const { return QStringLiteral("UTF-8"); }
    virtual QString getEOL() const { return QStringLiteral("\n"); }
    virtual int tabSize() const { return 4; }
    virtual bool insertSpaces() const { return true; }

    // 对位基准 isDisposed(): boolean。
    virtual bool isDisposed() const = 0;
};

// 对位基准 IResolvedTextEditorModel（resolverService.ts:86）：readonly textEditorModel: ITextModel。
// 基准是 TS 属性协变收窄（父接口 textEditorModel: ITextModel | null → 子接口 ITextModel），
// 不新增方法名。C++ 无属性协变，用标记接口承载"已解析"这一更窄类型；实现类保证
// textEditorModel() 非空，类型守卫用 dynamic_cast 对位基准的 `!!candidate.textEditorModel`。
class IResolvedTextEditorModel : public ITextEditorModel
{
};

// 对位基准 isResolvedTextEditorModel(model)（resolverService.ts:98）：类型守卫。
inline bool isResolvedTextEditorModel(const ITextEditorModel *model)
{
    if (!model)
        return false;
    return dynamic_cast<const IResolvedTextEditorModel *>(model) != nullptr;
}

// 对位基准 ITextModelContentProvider（resolverService.ts:44）。
// 基准 provideTextContent 返回 Promise<ITextModel|null>；C++ 承载：
// shared_ptr<Deferred<ITextModel>>（Promise→Deferred 语言适配，见 base/common/lifecycle.h 的 AsyncReferenceCollection 段）。
// settle 为空对象 = 无内容（对位基准 resolve(null)）。**持有约定**：provider 须持有返回的
// Deferred 直至 settle（领域挂起语义，如等数据集到达），resolver 只桥接终态、不代持。
class ITextModelContentProvider
{
public:
    virtual ~ITextModelContentProvider() = default;
    virtual std::shared_ptr<base::Deferred<ITextModel>> provideTextContent(const foundation::URI &resource) = 0;
};

// 对位基准 ITextModelService（resolverService.ts:17）。
class ITextModelService
{
public:
    virtual ~ITextModelService() = default;

    // 对位基准 createModelReference(resource): Promise<IReference<IResolvedTextEditorModel>>。
    // C++ 借条：object() 在 resolve 前为 nullptr，onDidResolve/onDidReject 两条终态事件。
    virtual std::unique_ptr<base::IReference<IResolvedTextEditorModel>>
    createModelReference(const foundation::URI &resource) = 0;

    // 对位基准 createSyntheticDocument(value, languageSelection, ...)：内存文档。
    // C++ 承载：value 为初始文本，languageId 可空。
    virtual std::unique_ptr<base::IReference<IResolvedTextEditorModel>>
    createSyntheticDocument(const QString &value, const QString &languageId) = 0;

    // 对位基准 registerTextModelContentProvider(scheme, provider): IDisposable。
    virtual std::unique_ptr<base::IDisposable>
    registerTextModelContentProvider(const QString &scheme, ITextModelContentProvider *provider) = 0;

    // 对位基准 canHandleResource(resource): boolean。
    virtual bool canHandleResource(const foundation::URI &resource) const = 0;
};

// 对位基准 createDecorator<ITextModelService>('textModelService')（resolverService.ts:15）。
inline constexpr instantiation::ServiceIdentifier<ITextModelService> kTextModelService{"textModelService"};

} // namespace nextpilot::plotscope::editor
