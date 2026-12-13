#pragma once

// BuiltinCodeLensProvider.h —— 本仓内置 Code Lens provider（真实数据源）。
//
// 基准对照：VSCode 核心无通用 CodeLensProvider，通用 lens 全靠扩展/LSP；核心自带的
// provider（chat/promptSyntax）也都是从"真实语义数据"产 lens。本仓对齐这一做法：
// 内置 provider 从已有的 DocumentSymbolProvider（LineSymbolScanner 真实扫描源码）取符号，
// 为每个顶层符号在其定义行产一条 lens（title=符号类别 + 名字，command=reveal 到该行）。
// 数据真实，不写死"N references"之类的假数字。
//
// 由 CodeLensController 在构造期显式注册（STATIC 库，避免静态自注册 TU 被裁剪）。

namespace nextpilot::plotscope::editor {

// 幂等：重复调用只注册一次（内部 std::once_flag）。
void registerBuiltinCodeLensProvider();

} // namespace nextpilot::plotscope::editor
