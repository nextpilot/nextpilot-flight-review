#pragma once

// 数据模型解析服务契约：对位 VSCode `src/vs/editor/common/services/resolverService.ts` 的
// ITextModelService。职责是"资源 → 模型"的解析与引用借条；模型表本身归 IModelService
// （modelService.h），摄取编排归 IDataEngineService（IDataEngineService.h）。
//
// 承载差异（列在此处备查；`check-vscode-alignment` 目前只扫 src/minimal，业务树尚未纳入对位
// 台账，故不往 tools/ci/vscode-alignment-baseline.toml 登记，否则会留下不命中的假豁免）：
//   - 基准 createModelReference(resource): Promise<IReference<ITextEditorModel>>；
//     数据侧解析同步阻塞完成（摄取编排本身同步），故同步返回 IReference<const Dataset>，
//     失败返回 nullptr（基准为 rejected Promise），"未解析态"不存在。
//   - 基准 provideTextContent(resource): Promise<ITextModel | null>；同上，C++ 侧同步结算。
//   - 基准 IReference<ITextEditorModel>.object 可编辑；数据侧 Dataset 解析完成后只读，
//     引用承载 const Dataset。
//   - 资源 scheme：基准用 file:/untitled:/内存 scheme 区分内容来源；数据侧另有
//     udp:/tcp:/serial: 表达实时流来源，与"自定义协议"的外置注册面对位。

#include "platform/instantiation/common/instantiation.h"

#include "Dataset.h"
#include "base/common/lifecycle.h"
#include "base/common/uri.h"

#include <QString>

#include <memory>

namespace nextpilot::plotscope::dataengine {

// 对位基准 ITextModelContentProvider：为某 scheme 的资源提供模型内容。
// 数据侧的"某种来源/协议由谁解析"外置注册面；内置格式（csv / pspx / customProtocol）与
// Rust 侧自带解析器不走本接口。
class IDataModelContentProvider
{
public:
    virtual ~IDataModelContentProvider() = default;

    // 对位基准 `provideTextContent(resource): Promise<ITextModel | null>`。
    // 成功返回模型；失败返回空模型，并在 error 非空时写入原因。
    virtual Dataset provideModelContent(const foundation::URI &resource, QString *error) = 0;
};

class IDataModelService
{
public:
    virtual ~IDataModelService() = default;

    // 对位基准 `createModelReference(resource): Promise<IReference<ITextEditorModel>>`。
    // 解析成功返回引用借条，失败返回 nullptr。
    virtual std::unique_ptr<base::IReference<const Dataset>> createModelReference(const foundation::URI &resource) = 0;

    // 对位基准 `registerTextModelContentProvider(scheme, provider)`。
    // 外置提供者随扩展卸载撤销；内置来源不经本接口。
    virtual std::unique_ptr<base::IDisposable> registerModelContentProvider(const QString &scheme,
                                                                            IDataModelContentProvider *provider) = 0;

    // 对位基准 `canHandleResource(resource)`。
    virtual bool canHandleResource(const foundation::URI &resource) const = 0;

    // 对位基准 `hasModel(resource)`。
    virtual bool hasModel(const foundation::URI &resource) const = 0;
};

constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<IDataModelService> kDataModelServiceId{
    "dataModelService"};

inline IDataModelService *modelResolverFrom(const nextpilot::plotscope::instantiation::ServicesAccessor &accessor)
{
    return accessor.get(kDataModelServiceId);
}

} // namespace nextpilot::plotscope::dataengine
