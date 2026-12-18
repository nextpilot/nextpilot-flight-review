#pragma once

// IDataModelService 实现：对位 VSCode `ModelServiceImpl`（resolverService.ts）。
//
// file: 资源走摄取编排（IDataEngineService::orchestrator），格式判定走 DataFormatRegistry；
// 其它 scheme 交给已登记的外置 provider。已解析的 resource 做会话期缓存，不重复解析。

// 契约头走完整路径：实现头与本目录的 ModelService.h 仅差首字母，Windows 文件系统不区分大小写，
// 写短名会互相命中。
#include "dataengine/common/services/dataModelService.h"
#include "dataengine/common/services/modelService.h"

#include <QHash>
#include <QString>

#include <memory>

namespace nextpilot::plotscope::dataengine {

class IDataEngineService;

class DataModelService final : public IDataModelService
{
public:
    DataModelService(IDataEngineService *engine, IModelService *models);
    ~DataModelService() override;

    std::unique_ptr<base::IReference<const Dataset>> createModelReference(const foundation::URI &resource) override;
    std::unique_ptr<base::IDisposable> registerModelContentProvider(const QString &scheme,
                                                                    IDataModelContentProvider *provider) override;
    bool canHandleResource(const foundation::URI &resource) const override;
    bool hasModel(const foundation::URI &resource) const override;

private:
    // file: 资源：按后缀/嗅探选解析器并走摄取编排；失败返回 nullptr。
    const Dataset *openFileResource(const foundation::URI &resource);
    // 非 file: 资源：交给 scheme 对应的外置 provider；无 provider 或失败返回 nullptr。
    const Dataset *openProvidedResource(const foundation::URI &resource);

    IDataEngineService *m_engine = nullptr;
    IModelService *m_models = nullptr;
    QHash<QString, DatasetId> m_modelsByResource;            // 会话期已解析的 resource → 模型 id
    QHash<QString, IDataModelContentProvider *> m_providers; // scheme → 外置提供者（不持有）
};

} // namespace nextpilot::plotscope::dataengine
