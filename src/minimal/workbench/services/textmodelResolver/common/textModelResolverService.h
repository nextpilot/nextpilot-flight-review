#pragma once

// 对位 VSCode workbench/services/textmodelResolver/common/textModelResolverService.ts：
// ITextModelService 的通用实现（TextModelResolverService）。
//
// 归属裁定（PM 授权）：本服务是 workbench 服务，实现与注册都归 minimal
// （workbench.common.main.cpp 按 Delayed 注册）；领域 contrib 只经
// registerTextModelContentProvider(scheme, provider) 贡献内容来源，
// **不得自注册 ITextModelService**（对位基准 notebook 等 contrib 的做法）。

#include "base/common/asyncReference.h"
#include "editor/common/services/resolverService.h"
#include "platform/files/common/files.h"
#include "platform/uriIdentity/common/uriIdentity.h"

#include <QHash>
#include <QString>

#include <memory>
#include <string>

namespace nextpilot::plotscope::editor {

// 对位基准 ITextEditorModel 的通用包装（基准 BaseTextEditorModel 的薄承载）：
// 包装任意 ITextModel，resolve 后成为 IResolvedTextEditorModel。
class SimpleTextEditorModel final : public IResolvedTextEditorModel
{
public:
    // 共享持有：provider 侧 Deferred 的所有权经 takeObject 转移到这里；
    // keepAlive 可选持有一份上游 Deferred（弱桥接场景防提前析构）。
    explicit SimpleTextEditorModel(std::shared_ptr<ITextModel> model, QString languageId = QString(),
                                   std::shared_ptr<void> keepAlive = nullptr);

    void resolve() override { m_resolved = true; }
    bool isResolved() const override { return m_resolved; }
    void dispose() override;

    foundation::Event<void> onWillDispose() const override { return m_willDispose.event(); }
    ITextModel *textEditorModel() const override { return m_model.get(); }
    std::unique_ptr<ITextSnapshot> createSnapshot() const override;
    bool isReadonly() const override { return m_model && m_model->isReadonly(); }
    QString getLanguageId() const override { return m_languageId; }
    bool isDisposed() const override { return m_disposed; }

    // editorStatus 状态栏项数据源：从底层 ITextModel 透出编码/EOL/缩进。
    // 底层未提供时用基准兜底（UTF-8 / \n / 4 空格），与 ITextModel 默认实现一致。
    QString getEncoding() const override { return m_model ? m_model->getEncoding() : QStringLiteral("UTF-8"); }
    QString getEOL() const override { return m_model ? m_model->getEOL() : QStringLiteral("\n"); }
    int tabSize() const override { return m_model ? m_model->tabSize() : 4; }
    bool insertSpaces() const override { return m_model ? m_model->insertSpaces() : true; }

private:
    std::shared_ptr<ITextModel> m_model;
    std::shared_ptr<void> m_keepAlive;
    QString m_languageId;
    foundation::Emitter<void> m_willDispose;
    bool m_resolved = false;
    bool m_disposed = false;
};

// 对位基准 TextModelResolverService（textModelResolverService.ts:224）：
//   - resourceModelCollection：按 canonical URI 共享 Deferred（ReferenceCollection）；
//   - _contentProviders：scheme → ITextModelContentProvider（registerTextModelContentProvider）；
//   - inMemory 合成文档（createSyntheticDocument）。
class TextModelResolverService final : public ITextModelService
{
public:
    // fileService 只做 scheme 能力探测（对位基准注入 @IFileService）；
    // uriIdentityService 做 canonical URI 归一（对位基准注入 @IUriIdentityService）。
    explicit TextModelResolverService(files::IFileService *fileService = nullptr,
                                      uriIdentity::IUriIdentityService *uriIdentityService = nullptr);
    ~TextModelResolverService() override;

    std::unique_ptr<base::IReference<IResolvedTextEditorModel>>
    createModelReference(const foundation::URI &resource) override;
    std::unique_ptr<base::IReference<IResolvedTextEditorModel>>
    createSyntheticDocument(const QString &value, const QString &languageId) override;
    std::unique_ptr<base::IDisposable> registerTextModelContentProvider(const QString &scheme,
                                                                        ITextModelContentProvider *provider) override;
    bool canHandleResource(const foundation::URI &resource) const override;

private:
    friend class ResolverDeferredCollection;

    // 对位基准 resourceModelCollection.createReferencedObject：按 canonical URI 产出共享 Deferred。
    std::shared_ptr<base::Deferred<IResolvedTextEditorModel>> createReferencedObject(const std::string &key);

    uriIdentity::IUriIdentityService *m_uriIdentity = nullptr;
    // 独立构造（workbench 外测试）时自持一份 uriIdentity 实现，对位基准必须注入的兜底。
    std::unique_ptr<uriIdentity::IUriIdentityService> m_ownedUriIdentity;
    files::IFileService *m_fileService = nullptr;

    QHash<QString, ITextModelContentProvider *> m_providers;
    QHash<std::string, QString> m_synthetic; // inMemory 合成文档：key → 初始文本

    // 对位基准 resourceModelCollection + asyncModelCollection 两成员的组合关系。
    class ResolverDeferredCollection;
    std::unique_ptr<ResolverDeferredCollection> m_modelCollection;
    std::unique_ptr<base::AsyncReferenceCollection<IResolvedTextEditorModel>> m_asyncCollection;
};

} // namespace nextpilot::plotscope::editor
