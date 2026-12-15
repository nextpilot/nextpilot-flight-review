#pragma once

// BuiltinDocumentSymbolProviders.h —— 内置语言符号 provider 的注册入口。
//
// 基准对照：VSCode 里各语言的 DocumentSymbolProvider 由对应语言扩展在 activate 时
// registerDocumentSymbolProvider 注册（cpp / python / typescript-language-features）。
// 本仓无 JS 宿主与语言服务器，内置 provider 由语言层自身一次性注册，壳不介入装配。
//
// 为何不是静态自注册 TU：ps_language_service 是 STATIC 库，静态库中"无人引用"的
// 对象文件会被链接器丢弃，静态注册器不执行。故改为显式函数，由 OutlineModelService
// 构造期调用——引用存在，对象文件必被链入。

namespace nextpilot::plotscope::editor {

// 幂等：重复调用只注册一次（内部 std::once_flag）。
void registerBuiltinDocumentSymbolProviders();

} // namespace nextpilot::plotscope::editor
