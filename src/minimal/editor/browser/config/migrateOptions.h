// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/config/migrateOptions.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::config_migrateOptions {

struct ISettingsReader;
struct ISettingsWriter;
class EditorSettingMigration;

// 对位 config/migrateOptions.ts :8 interface ISettingsReader
struct ISettingsReader
{
    // 类型别名式/标记接口
};

// 对位 config/migrateOptions.ts :12 interface ISettingsWriter
struct ISettingsWriter
{
    // 类型别名式/标记接口
};

// 对位 config/migrateOptions.ts :16 class EditorSettingMigration
class EditorSettingMigration
{
public:
    std::any key;
    std::function<void()> migrate;
};

// 对位 config/migrateOptions.ts :77 function migrateOptions
inline std::any migrateOptions() { return {}; }

} // namespace nextpilot::plotscope::editor::config_migrateOptions
