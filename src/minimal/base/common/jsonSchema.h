/*---------------------------------------------------------------------------------------------
 *  Copyright (c) Microsoft Corporation. All rights reserved.
 *  Licensed under the MIT License. See License.txt in the project root for license information.
 *--------------------------------------------------------------------------------------------*/

// 对位基准 src/vs/base/common/jsonSchema.ts（VSCode 661626d0）。
//
// 承载取舍：
//  - JSONSchemaType 是字符串字面量联合类型，运行期就是那 7 个字符串：承载为 QString 别名，
//    合法取值即基准的 'string' / 'number' / 'integer' / 'boolean' / 'null' / 'array' / 'object'。
//  - IJSONSchema / IJSONSchemaSnippet / Equals 三个 interface 落成同名 struct，字段逐个对位：
//    基准里的 `?` 可缺省字段一律 std::optional，`any` 用 QVariant。
//  - IJSONSchemaMap = { [name: string]: IJSONSchema }：基准靠对象自引用，C++ 值类型无法直接递归，
//    以 std::map<QString, std::shared_ptr<IJSONSchema>> 承载（名字、键值语义不变）。
//  - IJSONSchemaRef = IJSONSchema | boolean：以 std::variant<std::shared_ptr<IJSONSchema>, bool> 承载。
//  - 联合字段（`boolean | IJSONSchema`、`IJSONSchema | IJSONSchema[]`、`boolean | number`、
//    `IJSONSchemaMap | { [prop: string]: string[] }`）分别以 std::variant 承载同一分支集合。
//  - 字段名映射规则（两种都是不得不改，语义不变）：
//      · `$` 前缀字段去掉 `$` 并在尾部补 `_`：$id → id_、$schema → schema_、$ref → ref_、
//        $comment → comment_、$defs → defs_、$anchor → anchor_、$recursiveRef → recursiveRef_、
//        $recursiveAnchor → recursiveAnchor_、$vocabulary → vocabulary_、$dynamicRef → dynamicRef_、
//        $dynamicAnchor → dynamicAnchor_。
//      · C++ 关键字/替代运算符在尾部补 `_`：default → default_、enum → enum_、const → const_、
//        if → if_、else → else_、not → not_。
//  - TypeFromJsonSchema 与 SchemaPrimitiveTypeNameToType / UnionOf / IsRequired /
//    AdditionalPropertiesType / MapSchemaToType 是纯 TS 条件类型（编译期推导），无运行期承载。
//  - getCompressedContent / isObject / traverseNodes 依赖 JSON.stringify 与 replacer 语义，
//    本仓 json 序列化承载尚未落地，待 json 搬入后按本文件内的结构补齐（此处不预置自造序列化）。

#pragma once

#include <QtCore/QString>
#include <QtCore/QVariant>

#include <map>
#include <memory>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

namespace nextpilot::plotscope::base {

// 对位基准 jsonSchema.ts:5 JSONSchemaType。
using JSONSchemaType = QString;

// 对位基准 jsonSchema.ts:139 IJSONSchemaSnippet（基准定义在 IJSONSchema 之后，此处前置以满足成员完整性）。
struct IJSONSchemaSnippet
{
    std::optional<QString> label;
    std::optional<QString> description;
    // 基准 any：会被 JSON 序列化的对象。
    QVariant body;
    // 基准 bodyText：已序列化好的 JSON 文本，可含换行（\n）与制表（\t）。
    std::optional<QString> bodyText;
};

struct IJSONSchema;
// 对位基准 jsonSchema.ts:135 IJSONSchemaMap。
using IJSONSchemaMap = std::map<QString, std::shared_ptr<IJSONSchema>>;

// 对位基准 jsonSchema.ts:7 IJSONSchema。
struct IJSONSchema
{
    std::optional<QString> id;
    std::optional<QString> id_;     // 基准 $id
    std::optional<QString> schema_; // 基准 $schema
    std::optional<std::variant<JSONSchemaType, std::vector<JSONSchemaType>>> type;
    std::optional<QString> title;
    QVariant default_;
    std::optional<IJSONSchemaMap> definitions;
    std::optional<QString> description;
    std::optional<IJSONSchemaMap> properties;
    std::optional<IJSONSchemaMap> patternProperties;
    std::optional<std::variant<bool, std::shared_ptr<IJSONSchema>>> additionalProperties;
    std::optional<int> minProperties;
    std::optional<int> maxProperties;
    std::optional<std::variant<IJSONSchemaMap, std::map<QString, std::vector<QString>>>> dependencies;
    std::optional<std::variant<std::shared_ptr<IJSONSchema>, std::vector<std::shared_ptr<IJSONSchema>>>> items;
    std::optional<int> minItems;
    std::optional<int> maxItems;
    std::optional<bool> uniqueItems;
    std::optional<std::variant<bool, std::shared_ptr<IJSONSchema>>> additionalItems;
    std::optional<QString> pattern;
    std::optional<int> minLength;
    std::optional<int> maxLength;
    std::optional<double> minimum;
    std::optional<double> maximum;
    std::optional<std::variant<bool, double>> exclusiveMinimum;
    std::optional<std::variant<bool, double>> exclusiveMaximum;
    std::optional<double> multipleOf;
    std::optional<std::vector<QString>> required;
    std::optional<QString> ref_; // 基准 $ref
    std::optional<std::vector<std::shared_ptr<IJSONSchema>>> anyOf;
    std::optional<std::vector<std::shared_ptr<IJSONSchema>>> allOf;
    std::optional<std::vector<std::shared_ptr<IJSONSchema>>> oneOf;
    std::shared_ptr<IJSONSchema> not_;
    std::optional<std::vector<QVariant>> enum_;
    std::optional<QString> format;

    // schema draft 06
    QVariant const_;
    std::shared_ptr<IJSONSchema> contains;
    std::shared_ptr<IJSONSchema> propertyNames;
    std::optional<std::vector<QVariant>> examples;

    // schema draft 07
    std::optional<QString> comment_; // 基准 $comment
    std::shared_ptr<IJSONSchema> if_;
    std::shared_ptr<IJSONSchema> then;
    std::shared_ptr<IJSONSchema> else_;

    // schema 2019-09
    std::optional<std::variant<bool, std::shared_ptr<IJSONSchema>>> unevaluatedProperties;
    std::optional<std::variant<bool, std::shared_ptr<IJSONSchema>>> unevaluatedItems;
    std::optional<int> minContains;
    std::optional<int> maxContains;
    std::optional<bool> deprecated;
    std::optional<std::map<QString, std::vector<QString>>> dependentRequired;
    std::optional<IJSONSchemaMap> dependentSchemas;
    std::optional<IJSONSchemaMap> defs_;     // 基准 $defs
    std::optional<QString> anchor_;          // 基准 $anchor
    std::optional<QString> recursiveRef_;    // 基准 $recursiveRef
    std::optional<QString> recursiveAnchor_; // 基准 $recursiveAnchor
    QVariant vocabulary_;                    // 基准 $vocabulary

    // schema 2020-12
    std::optional<std::vector<std::shared_ptr<IJSONSchema>>> prefixItems;
    std::optional<QString> dynamicRef_;    // 基准 $dynamicRef
    std::optional<QString> dynamicAnchor_; // 基准 $dynamicAnchor

    // VSCode extensions
    std::optional<std::vector<IJSONSchemaSnippet>> defaultSnippets;
    std::optional<QString> errorMessage;
    std::optional<QString> patternErrorMessage;
    std::optional<QString> deprecationMessage;
    std::optional<QString> markdownDeprecationMessage;
    std::optional<QString> deprecationMessageSeverity; // 'warning' | 'info'
    std::optional<std::vector<QString>> enumDescriptions;
    std::optional<std::vector<QString>> markdownEnumDescriptions;
    std::optional<QString> markdownDescription;
    std::optional<bool> doNotSuggest;
    std::optional<QString> suggestSortText;
    std::optional<bool> allowComments;
    std::optional<bool> allowTrailingCommas;
    std::optional<bool> secret;
};

// 对位基准 jsonSchema.ts:189 IJSONSchemaRef = IJSONSchema | boolean。
using IJSONSchemaRef = std::variant<std::shared_ptr<IJSONSchema>, bool>;

// 对位基准 jsonSchema.ts:186 Equals（基准未导出）。
struct Equals
{
    std::vector<std::shared_ptr<IJSONSchema>> schemas;
    std::optional<QString> id;
};

} // namespace nextpilot::plotscope::base
