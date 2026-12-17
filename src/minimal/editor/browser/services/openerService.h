// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/services/openerService.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::services_openerService {

struct IExternalUriOpenTarget;
class CommandOpener;
class EditorOpener;
class OpenerService;

// 对位 services/openerService.ts :21 interface IExternalUriOpenTarget
struct IExternalUriOpenTarget
{
    std::any sourceUri;
    QString sourceHref;
    QString href;
    std::any validationTarget;
};

// 对位 services/openerService.ts :28 class CommandOpener
class CommandOpener
{
public:
    std::any resource;
    std::any options;
    std::any source;
    std::any defaultExternalOpener;
    std::any externalResourceOpener;
    std::any openExternal;
    std::any open;
    std::any sourceUri;
    std::any sourceHref;
    std::any validationTarget;
    std::any viewColumn;
    std::any sourceWindowId;
};

// 对位 services/openerService.ts :75 class EditorOpener
class EditorOpener
{
public:
    std::any resource;
    std::any options;
    std::any source;
    std::any defaultExternalOpener;
    std::any externalResourceOpener;
    std::any openExternal;
    std::any open;
    std::any sourceUri;
    std::any sourceHref;
    std::any validationTarget;
    std::any viewColumn;
    std::any sourceWindowId;
};

// 对位 services/openerService.ts :118 class OpenerService
class OpenerService
{
public:
    std::any defaultExternalOpener;
    std::any externalResourceOpener;
    std::any openExternal;
    std::any open;
    std::any sourceUri;
    std::any sourceHref;
    std::any validationTarget;
    std::any viewColumn;
    std::any sourceWindowId;
};

} // namespace nextpilot::plotscope::editor::services_openerService
