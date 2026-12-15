// W53 组1-A：设置值校验器契约验收（对位 VSCode preferencesValidation.ts createValidator /
// getInvalidTypeError）。自检式 doctest，headless 可跑。
#include "workbench/services/preferences/common/preferencesValidation.h"

#include <QJsonArray>
#include <QJsonValue>
#include <QString>

#include "doctest_compat.h"

using namespace nextpilot::plotscope;
using namespace nextpilot::plotscope::configuration;
using namespace nextpilot::plotscope::workbench;

namespace {

IConfigurationPropertySchema stringProp()
{
    IConfigurationPropertySchema p;
    p.key = QStringLiteral("test.string");
    p.type = QStringLiteral("string");
    return p;
}

IConfigurationPropertySchema numberProp()
{
    IConfigurationPropertySchema p;
    p.key = QStringLiteral("test.number");
    p.type = QStringLiteral("number");
    return p;
}

} // namespace

TEST_CASE("settings.validation.stringType")
{
    const PreferenceValidator v(stringProp());
    // 合法字符串 / 空值（isNullOrEmpty 对 string 校验：'string' 类型下 '' 是合法 string）。
    CHECK(v.validate(QJsonValue(QStringLiteral("hello"))).isEmpty());
    CHECK(v.validate(QJsonValue(QStringLiteral(""))).isEmpty());
    // 非字符串 → 类型错误文案（对位 stringIncorrectType）。
    CHECK(v.validate(QJsonValue(42)).contains(QStringLiteral("Expected \"string\"")));
    CHECK(v.validate(QJsonValue(true)).contains(QStringLiteral("Expected \"string\"")));
}

TEST_CASE("settings.validation.pattern")
{
    IConfigurationPropertySchema p = stringProp();
    p.pattern = QStringLiteral("^#[0-9a-fA-F]{6}$");
    const PreferenceValidator v(p);
    CHECK(v.validate(QJsonValue(QStringLiteral("#aabbcc"))).isEmpty());
    CHECK(v.validate(QJsonValue(QStringLiteral("not-a-color"))).contains(QStringLiteral("must match regex")));
    // 坏正则兜底 /.*（对位 toRegExp 的兜底），不应崩溃且匹配任意。
    IConfigurationPropertySchema bad = stringProp();
    bad.pattern = QStringLiteral("[");
    const PreferenceValidator vb(bad);
    CHECK(vb.validate(QJsonValue(QStringLiteral("anything"))).isEmpty());
}

TEST_CASE("settings.validation.stringEnum")
{
    IConfigurationPropertySchema p = stringProp();
    p.enumValues = {QStringLiteral("on"), QStringLiteral("off")};
    const PreferenceValidator v(p);
    CHECK(v.validate(QJsonValue(QStringLiteral("on"))).isEmpty());
    CHECK(v.validate(QJsonValue(QStringLiteral("maybe"))).contains(QStringLiteral("Valid values")));
}

TEST_CASE("settings.validation.numberRange")
{
    IConfigurationPropertySchema p = numberProp();
    p.hasMinimum = true;
    p.minimum = 1.0;
    p.hasMaximum = true;
    p.maximum = 10.0;
    const PreferenceValidator v(p);
    CHECK(v.validate(QJsonValue(5.0)).isEmpty());
    CHECK(v.validate(QJsonValue(0.5)).contains(QStringLiteral("greater than or equal to 1")));
    CHECK(v.validate(QJsonValue(11.0)).contains(QStringLiteral("less than or equal to 10")));
    // 代码写入超范围值必须报错（不静默钳制）：校验器独立判值，与 spinbox 的钳制无关。
    CHECK(!v.validate(QJsonValue(100.0)).isEmpty());
}

TEST_CASE("settings.validation.numberType")
{
    const PreferenceValidator v(numberProp());
    CHECK(v.validate(QJsonValue(3.14)).isEmpty());
    CHECK(v.validate(QJsonValue(QStringLiteral("abc"))).contains(QStringLiteral("must be a number")));
    CHECK(v.validate(QJsonValue(true)).contains(QStringLiteral("must be a number")));
}

TEST_CASE("settings.validation.booleanType")
{
    IConfigurationPropertySchema p;
    p.key = QStringLiteral("test.bool");
    p.type = QStringLiteral("boolean");
    const PreferenceValidator v(p);
    CHECK(v.validate(QJsonValue(true)).isEmpty());
    CHECK(v.validate(QJsonValue(false)).isEmpty());
    CHECK(v.validate(QJsonValue(QStringLiteral("yes"))).contains(QStringLiteral("Expected \"boolean\"")));
}

TEST_CASE("settings.validation.invalidTypeError")
{
    // 对位 getInvalidTypeError：类型不符报错，相符/未声明返回空。
    CHECK(PreferenceValidator::invalidTypeError(QJsonValue(42), QStringLiteral("string"))
              .contains(QStringLiteral("invalid type")));
    CHECK(PreferenceValidator::invalidTypeError(QJsonValue(QStringLiteral("x")), QStringLiteral("string")).isEmpty());
    CHECK(PreferenceValidator::invalidTypeError(QJsonValue(42), QStringLiteral("number")).isEmpty());
    CHECK(PreferenceValidator::invalidTypeError(QJsonValue(true), QStringLiteral("boolean")).isEmpty());
    CHECK(PreferenceValidator::invalidTypeError(QJsonValue(QJsonArray()), QStringLiteral("array")).isEmpty());
    CHECK(PreferenceValidator::invalidTypeError(QJsonValue(42), QString()).isEmpty()); // undefined type
}
