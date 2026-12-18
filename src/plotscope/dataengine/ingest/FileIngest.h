#pragma once

// 文件 → 数据集的解析执行层：按后缀取解析器，分块喂字节，把批追加进调用方的数据集。
// 供不建数据源的只读场景（文件查看器）复用；建源、落库、缓存仍走 IngestOrchestrator。
//
// 放在 ps_context 内：解析器注册表只有本库可以直连，模块一律经 ParserCatalog 或本函数。

#include "Dataset.h"

#include <QString>

namespace nextpilot::plotscope::context {

// 把文件按后缀解析进 target（target 由调用方创建，格式已定）。
// 逐块喂，C++ 侧常驻字节数与文件大小无关；收尾只刷新一次 schema。
// 成功返回 true；失败返回 false 并写 err。
bool parseFileIntoDataset(const QString &path, nextpilot::plotscope::dataengine::Dataset &target, QString *err);

} // namespace nextpilot::plotscope::context