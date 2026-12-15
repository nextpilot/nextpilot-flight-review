#pragma once

// 对位 VSCode 1.148.0 `vs/workbench/services/preferences/common/preferencesValidation.ts`：
// 设置值的校验器工厂。已按基准归位到 workbench/services/preferences/common（PR534 后 A 类清零批次）。
// C++ 承载：Validator<T> 的 enabled/isValid/message 三元组用结构体 +
// QString 错误串返回（空串 = 合法，对位基准返回 '' 表示合法、string 表示错误）。
//
// 归位说明：配置 schema（IConfigurationPropertySchema，含 pattern/minimum/maximum/enum 等字段）
// 定义在 platform/configuration/common/configurationRegistry.h（L1 ps_configuration）；校验器在
// workbench 层（L3）向下依赖该 L1 schema，是合法依赖方向，不构成倒挂。

#include "platform/configuration/common/configurationRegistry.h"

#include <QString>

namespace nextpilot::plotscope::workbench {

// 对位 preferencesValidation.ts:22 createValidator：返回一个校验函数，
// 传入待校验值，返回错误串（空 = 合法）。逐字对位基准的类型分派与错误文案。
class PreferenceValidator
{
public:
    explicit PreferenceValidator(const IConfigurationPropertySchema &prop);

    // 对位 createValidator 返回的 (value) => string|null。空串表示合法。
    QString validate(const QJsonValue &value) const;

    // 对位 preferencesValidation.ts:83 getInvalidTypeError：值类型与声明类型不符时
    // 返回错误串（"Setting has an invalid type, expected ... Fix in JSON."），否则空串。
    static QString invalidTypeError(const QJsonValue &value, const QString &type);

private:
    IConfigurationPropertySchema m_prop;
};

} // namespace nextpilot::plotscope::workbench
