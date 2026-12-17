// 本文件对位 VSCode 1.148.0 src/vs/editor/common/editor.api.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::editor_api {

struct IFunctionWithAMD;
struct GlobalWithAMD;

// 对位 editor.api.ts :26 const CancellationTokenSource
inline const std::any CancellationTokenSource{};

// 对位 editor.api.ts :27 const Emitter
inline const std::any Emitter{};

// 对位 editor.api.ts :28 const KeyCode
inline const std::any KeyCode{};

// 对位 editor.api.ts :29 const KeyMod
inline const std::any KeyMod{};

// 对位 editor.api.ts :30 const Position
inline const std::any Position{};

// 对位 editor.api.ts :31 const Range
inline const std::any Range{};

// 对位 editor.api.ts :32 const Selection
inline const std::any Selection{};

// 对位 editor.api.ts :33 const SelectionDirection
inline const std::any SelectionDirection{};

// 对位 editor.api.ts :34 const MarkerSeverity
inline const std::any MarkerSeverity{};

// 对位 editor.api.ts :35 const MarkerTag
inline const std::any MarkerTag{};

// 对位 editor.api.ts :36 const Uri
inline const std::any Uri{};

// 对位 editor.api.ts :37 const Token
inline const std::any Token{};

// 对位 editor.api.ts :38 const editor
inline const std::any editor{};

// 对位 editor.api.ts :39 const languages
inline const std::any languages{};

// 对位 editor.api.ts :41 interface IFunctionWithAMD
struct IFunctionWithAMD
{
    std::optional<bool> amd;
};

// 对位 editor.api.ts :45 interface GlobalWithAMD
struct GlobalWithAMD
{
    std::optional<std::any> define;
    std::optional<std::any> require;
    std::optional<std::any> monaco;
};

} // namespace nextpilot::plotscope::editor::editor_api
