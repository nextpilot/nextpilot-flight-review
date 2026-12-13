#pragma once

// 对位 VSCode `vs/workbench/common/editor.ts:39` 的 DEFAULT_EDITOR_ASSOCIATION：
// 默认（内置文本）编辑器的静态身份三字段，逐字对齐基准 id / displayName / providerDisplayName。
// 本仓 Scintilla 文本编辑器归位为默认编辑器后，其注册 id 即本常量的 id（"default"），
// 不再用旧的 "editor.scintilla" viewType。模块内所有默认编辑器身份判断一律引用本常量，
// 不再散落字符串字面量。

namespace nextpilot::plotscope::workbench {

struct DefaultEditorAssociationInfo
{
    const char *id;
    const char *displayName;
    const char *providerDisplayName;
};

inline constexpr DefaultEditorAssociationInfo DEFAULT_EDITOR_ASSOCIATION = {
    "default",
    "Text Editor",
    "Built-in",
};

} // namespace nextpilot::plotscope::workbench
