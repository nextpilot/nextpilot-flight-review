#pragma once

// 对位 VSCode 1.148.0 `vs/workbench/services/preferences/common/preferencesValidation.ts`：
// 设置值的校验器工厂。C++ 承载：Validator<T> 的 enabled/isValid/message 三元组用结构体 +
// QString 错误串返回（空串 = 合法，对位基准返回 '' 表示合法、string 表示错误）。
//
// 归位说明：基准该模块在 services/preferences/common；本仓配置 schema（IConfigurationPropertySchema，
// 含 pattern/minimum/maximum/enum 等字段）定义在 platform/configuration/common/configurationRegistry.h，
// 校验器直接消费该 schema，故同处 ps_configuration，避免跨层依赖 workbench contrib。

#include "platform/configuration/common/configurationRegistry.h"

#include <QString>

namespace nextpilot::plotscope::configuration {

// 对位 preferencesValidation.ts:22 createValidator：返回一个校验函数，
// 传入待校验值，返回错误串（空 = 合法）。逐字对位基准的类型分派与错误文案。
class PreferenceValidator
{
public:
    explicit PreferenceValidator(const workbench::IConfigurationPropertySchema &prop);

    // 对位 createValidator 返回的 (value) => string|null。空串表示合法。
    QString validate(const QJsonValue &value) const;

    // 对位 preferencesValidation.ts:83 getInvalidTypeError：值类型与声明类型不符时
    // 返回错误串（"Setting has an invalid type, expected ... Fix in JSON."），否则空串。
    static QString invalidTypeError(const QJsonValue &value, const QString &type);

private:
    workbench::IConfigurationPropertySchema m_prop;
};

} // namespace nextpilot::plotscope::configuration
