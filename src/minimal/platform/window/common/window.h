#pragma once

// 对位 VSCode platform/window/common/window.ts:29 IPoint 与 :34 IRectangle。
// 供 platform/editor/common/editor.h 中
// IEditorOptions.auxiliary.bounds?: Partial<IRectangle> 使用，按基准原样承载。

#include <cstdint>

namespace nextpilot::plotscope::window {

// 对位基准 IPoint（window.ts:29）：readonly x / readonly y。
struct IPoint
{
    double x = 0;
    double y = 0;
};

// 对位基准 IRectangle extends IPoint（window.ts:34）：width / height。
struct IRectangle : IPoint
{
    double width = 0;
    double height = 0;
};

} // namespace nextpilot::plotscope::window
