#pragma once

// dataset 领域的内容提供者（对位 VSCode contrib 侧经
// ITextModelService::registerTextModelContentProvider(scheme, provider) 注册的 provider，
// 如 notebook 的 contentProvider）。
//
// 契约：provideTextContent 返回 Deferred（Promise→Deferred 语言适配）。数据集未到达时
// **provider 自持 Deferred 直至 settle**（领域挂起语义）：等 DatasetTable::datasetAdded
// 到达后 resolve——对位基准 provider Promise 的异步完成。
// 本类不做 resolver 的事：scheme 登记、canonical URI、合成文档、引用计数都在 minimal
// 的 TextModelResolverService（workbench.services.textmodel）。

#include "DatasetTextModel.h"

#include "base/common/lifecycle.h"
#include "editor/common/services/resolverService.h"
#include "platform/uriIdentity/common/uriIdentity.h"

#include <QHash>
#include <QMetaObject>
#include <QVector>

#include <memory>

namespace nextpilot::plotscope::dataengine {
class IModelService; // 前向声明：只按契约取模型表，不引入实现头

class DatasetTextModelContentProvider final : public editor::ITextModelContentProvider
{
public:
    // 模型表经构造注入（装配期 accessor.get(kModelServiceId)），测试显式传入；
    // 不再回退进程级全局访问器（契约外旁路已退役）。
    explicit DatasetTextModelContentProvider(IModelService *models);
    ~DatasetTextModelContentProvider() override;

    std::shared_ptr<base::Deferred<editor::ITextModel>> provideTextContent(const foundation::URI &resource) override;

private:
    // 挂起的借条：key=origin（文件路径/流 id/串口名），数据集到达后 resolve。
    struct PendingRequest
    {
        foundation::URI uri;
        QString table;
        QString column;
        std::shared_ptr<base::Deferred<editor::ITextModel>> deferred;
    };
    void ensureWatchingModels();
    void resolvePending(dataengine::DatasetId id);

    IModelService *m_models = nullptr;
    QHash<QString, QVector<PendingRequest>> m_pending;
    // 模型到达订阅（本类非 QObject，事件订阅的撤销句柄随本对象析构释放）。
    std::unique_ptr<base::IDisposable> m_modelAddedSub;
    bool m_watchingModels = false;
};

} // namespace nextpilot::plotscope::dataengine
