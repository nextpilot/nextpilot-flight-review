#include "textModelResolverService.h"

#include "base/common/lifecycle.h"

#include <QStringList>
#include <QUuid>

namespace nextpilot::plotscope::editor {

namespace {

// 对位基准 createSyntheticDocument 的承载：内存文本文档，URI 为 inMemory scheme。
// （基准由 textFileEditorModel 等承载；此处是最小只读实现，行为=按 \n 切行回读。）
class SyntheticTextModel final : public ITextModel
{
public:
    SyntheticTextModel(foundation::URI uri, const QString &value)
        : m_uri(std::move(uri)), m_lines(value.split(QLatin1Char('\n')))
    {
    }

    const foundation::URI &uri() const override { return m_uri; }
    int getVersionId() const override { return 1; }
    QString getValue() const override { return m_lines.join(QLatin1Char('\n')); }
    std::unique_ptr<ITextSnapshot> createSnapshot() const override
    {
        class Snapshot final : public ITextSnapshot
        {
        public:
            explicit Snapshot(QString text) : m_text(std::move(text)) {}
            QString read() const override { return m_text; }

        private:
            QString m_text;
        };
        return std::make_unique<Snapshot>(getValue());
    }
    int getLineCount() const override { return m_lines.size(); }
    QString getLineContent(int lineNumber) const override
    {
        return lineNumber >= 1 && lineNumber <= m_lines.size() ? m_lines.at(lineNumber - 1) : QString();
    }
    bool isReadonly() const override { return false; }
    foundation::Event<void> onDidChangeContent() const override { return foundation::eventNoneVoid(); }
    foundation::Event<void> onWillDispose() const override { return m_willDispose.event(); }
    void dispose() override { m_willDispose.fire(); }

private:
    foundation::URI m_uri;
    QStringList m_lines;
    foundation::Emitter<void> m_willDispose;
};

} // namespace

// 对位基准 resourceModelCollection（textModelResolverService.ts:228）：
// ReferenceCollection<Promise<IResolvedTextEditorModel>>，按 canonical URI 共享 Deferred。
class TextModelResolverService::ResolverDeferredCollection final
    : public base::ReferenceCollection<base::Deferred<IResolvedTextEditorModel>>
{
public:
    explicit ResolverDeferredCollection(TextModelResolverService &owner) : m_owner(owner) {}

protected:
    std::shared_ptr<base::Deferred<IResolvedTextEditorModel>> createReferencedObject(const std::string &key) override
    {
        return m_owner.createReferencedObject(key);
    }
    // 对位基准 destroyReferencedObject：Deferred 由 shared_ptr 持有，末份 dispose 后随
    // 引用计数归零销毁，无需显式析构动作。
    void destroyReferencedObject(const std::string &, base::Deferred<IResolvedTextEditorModel> &) override {}

private:
    TextModelResolverService &m_owner;
};

SimpleTextEditorModel::SimpleTextEditorModel(std::shared_ptr<ITextModel> model, QString languageId,
                                             std::shared_ptr<void> keepAlive)
    : m_model(std::move(model)), m_keepAlive(std::move(keepAlive)), m_languageId(std::move(languageId))
{
}

void SimpleTextEditorModel::dispose()
{
    if (m_disposed)
        return;
    m_disposed = true;
    m_willDispose.fire();
    if (m_model)
        m_model->dispose();
}

std::unique_ptr<ITextSnapshot> SimpleTextEditorModel::createSnapshot() const
{
    return m_model ? m_model->createSnapshot() : nullptr;
}

TextModelResolverService::TextModelResolverService(files::IFileService *fileService,
                                                   uriIdentity::IUriIdentityService *uriIdentityService)
    : m_fileService(fileService)
{
    // 生产路径由容器注入；独立构造（workbench 外测试）时自持一份实现兜底。
    if (uriIdentityService)
        m_uriIdentity = uriIdentityService;
    else
    {
        m_ownedUriIdentity = std::make_unique<uriIdentity::UriIdentityService>(fileService);
        m_uriIdentity = m_ownedUriIdentity.get();
    }
    m_modelCollection = std::make_unique<ResolverDeferredCollection>(*this);
    m_asyncCollection = std::make_unique<base::AsyncReferenceCollection<IResolvedTextEditorModel>>(*m_modelCollection);
}

TextModelResolverService::~TextModelResolverService() = default;

bool TextModelResolverService::canHandleResource(const foundation::URI &resource) const
{
    return m_providers.contains(resource.scheme()) || resource.scheme() == QStringLiteral("inMemory") ||
           (m_fileService && m_fileService->canHandleResource(resource));
}

std::unique_ptr<base::IDisposable>
TextModelResolverService::registerTextModelContentProvider(const QString &scheme, ITextModelContentProvider *provider)
{
    if (scheme.isEmpty() || !provider)
        return nullptr;
    m_providers.insert(scheme, provider);
    const QString captured = scheme;
    return base::toDisposable([this, captured, provider] {
        if (m_providers.value(captured) == provider)
            m_providers.remove(captured);
    });
}

std::unique_ptr<base::IReference<IResolvedTextEditorModel>>
TextModelResolverService::createModelReference(const foundation::URI &resource)
{
    // 对位 textModelResolverService.ts:249：先规范 URI 再进引用集合。
    const foundation::URI canonical = m_uriIdentity->asCanonicalUri(resource);
    return m_asyncCollection->acquire(canonical.toString().toStdString());
}

std::unique_ptr<base::IReference<IResolvedTextEditorModel>>
TextModelResolverService::createSyntheticDocument(const QString &value, const QString &languageId)
{
    Q_UNUSED(languageId);
    const QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    const foundation::URI canonical = m_uriIdentity->asCanonicalUri(
        foundation::URI(QStringLiteral("inMemory"), {}, QStringLiteral("/synthetic/%1").arg(id)));
    const std::string key = canonical.toString().toStdString();
    m_synthetic.insert(key, value);
    return m_asyncCollection->acquire(key);
}

std::shared_ptr<base::Deferred<IResolvedTextEditorModel>>
TextModelResolverService::createReferencedObject(const std::string &key)
{
    auto deferred = std::make_shared<base::Deferred<IResolvedTextEditorModel>>();
    const foundation::URI uri = foundation::URI::parse(QString::fromStdString(key));

    if (m_synthetic.contains(key))
    {
        // 对位基准 createSyntheticDocument：内存合成文档，resolve 即终态。
        auto editorModel =
            std::make_unique<SimpleTextEditorModel>(std::make_unique<SyntheticTextModel>(uri, m_synthetic.value(key)));
        editorModel->resolve();
        deferred->resolve(std::move(editorModel));
        return deferred;
    }

    // 对位基准 _contentProviders 路径（textModelResolverService.ts:260 附近）：
    // 取 scheme 的 provider，await 其 Promise；settle 为空对象 = 无内容 → reject。
    ITextModelContentProvider *provider{m_providers.value(uri.scheme(), nullptr)};
    if (!provider)
    {
        deferred->reject(QStringLiteral("no text model content provider for scheme '%1'").arg(uri.scheme()));
        return deferred;
    }
    std::shared_ptr<base::Deferred<ITextModel>> pending = provider->provideTextContent(uri);
    if (!pending)
    {
        deferred->reject(QStringLiteral("provider for scheme '%1' returned no deferred").arg(uri.scheme()));
        return deferred;
    }

    // 桥接终态：Deferred 已 settle 时立即定局（对位 await 已 settled 的 Promise）；
    // 未 settle 时订阅终态。handler 只捕获外层 Deferred，不捕获 provider Deferred
    // （避免 self-cycle）——provider 侧按契约持有自己的 Deferred 直至 settle。
    // 包装并定局：模型所有权经 takeObject 从 provider Deferred 转入编辑器模型（共享持有）。
    // keepAlive 持一份上游 Deferred：桥接 handler 只捕获弱引用（pd→handler→outer 弱链，
    // outer→editorModel→pd 强链），无引用环、消费方提前释放也不悬挂。
    const auto settle = [deferred](std::shared_ptr<ITextModel> model, std::shared_ptr<void> keepAlive) {
        if (!model)
        {
            deferred->reject(QStringLiteral("cannot resolve resource"));
            return;
        }
        auto editorModel = std::make_unique<SimpleTextEditorModel>(std::move(model), QString(), std::move(keepAlive));
        editorModel->resolve();
        deferred->resolve(std::move(editorModel));
    };
    if (pending->isSettled())
    {
        settle(pending->takeObject(), nullptr);
        return deferred;
    }
    std::weak_ptr<base::Deferred<IResolvedTextEditorModel>> weakOuter = deferred;
    std::weak_ptr<base::Deferred<ITextModel>> weakPending = pending;
    // settle 闭包只捕获弱引用；模型所有权在事件到达时经 weakPending.lock()->takeObject()
    // 转入编辑器模型（keepAlive=当前 pending 共享引用），生产/消费两侧提前释放都安全。
    const auto settleLater = [weakOuter, weakPending](bool rejected, const QString &reason) {
        auto outer = weakOuter.lock();
        if (!outer)
            return; // 消费方已放弃（引用归还/借条取消）：模型随 pending Deferred 释放
        if (rejected)
        {
            outer->reject(reason);
            return;
        }
        auto pd = weakPending.lock();
        std::shared_ptr<ITextModel> model = pd ? pd->takeObject() : nullptr;
        if (!model)
        {
            outer->reject(QStringLiteral("cannot resolve resource"));
            return;
        }
        auto editorModel = std::make_unique<SimpleTextEditorModel>(std::move(model), QString(), pd);
        editorModel->resolve();
        outer->resolve(std::move(editorModel));
    };
    pending->onDidResolve()([settleLater](const base::AsyncResolvedEvent<ITextModel> &) { settleLater(false, {}); });
    pending->onDidReject()([settleLater](const QString &reason) { settleLater(true, reason); });
    return deferred;
}

} // namespace nextpilot::plotscope::editor
