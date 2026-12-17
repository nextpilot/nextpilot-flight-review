#pragma once

// 对位 VSCode `src/vs/base/common/markdownLinks.ts`（1.148.0，commit 661626d0）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
//
// 逐成员对位清单（基准行号 → 本仓符号）：
//   :8 IMarkdownEdit、:15 isOpaque、:29 childrenOf、:48 markdownTokensToPlainText、
//   :59 IMarkdownRewriteContext、:68 IMarkdownRewriter、:84 collectEdits、:136 findDefinitionRanges、
//   :167 rewriteMarkdownLinks。
//
// 承载差异：
//   1. 基准依赖 `./marked/marked.js`（第三方词法器）。本仓没有 marked，也不在本批范围内搬它，
//      故只承载「词法结果 → 改写」这一段：`Token` 按行走逻辑实际用到的字段裁出最小面
//      （type / raw / text / tokens / items / header / rows），词法器入口在 markdownLinks.cpp 里
//      以空 token 表承载 —— 等价基准 `marked.lexer` 抛异常的分支，`rewriteMarkdownLinks` 原样返回。
//      Token 住在基准同名字段旁边的 `marked` 命名空间里，与基准 `marked.Token` 的限定名一致。
//   2. 基准 `token.type` 是字符串字面量联合，C++ 落 QString，取值沿用 'code' / 'codespan' / 'html' /
//      'link' / 'image' / 'def'。
//   3. 基准匿名 `{ readonly start; readonly end }` 落 `base::IRange`（range.h 已有承载，不另立类型）。
//   4. `rewriteLink(token): string | undefined` 落 `std::optional<QString>`；可选方法
//      `additionalEdits?` 落带默认实现的虚函数（未重写 = 基准的未提供）。
//   5. 基准 `readonly (marked.Tokens.Link | marked.Tokens.Image)[]` 落 `std::vector<marked::Token>`：
//      两者在基准是 type 联合，C++ 用同一 Token 承载、不另立类型名。
//   6. 模块私有的 `isOpaque` / `childrenOf` / `collectEdits` / `findDefinitionRanges` 在同名文件里
//      就近承载（基准未导出，C++ 侧声明留在本头、实现落 markdownLinks.cpp）。

#include "base/common/range.h"

#include <QString>

#include <optional>
#include <vector>

namespace marked {

// 对位基准 marked 的 `Token`：只保留 markdownLinks.ts 行走逻辑读到的字段。
// 基准 header 是「单元格对象数组」，每个单元格自带 tokens；rows 是「行 × 单元格」的两层，
// 每格同样自带 tokens。C++ 折成同样层数的 vector：header 一层、rows 两层。
struct Token
{
    QString type;
    QString raw;
    QString text;
    std::vector<Token> tokens;
    std::vector<Token> items;
    std::vector<std::vector<Token>> header;
    std::vector<std::vector<std::vector<Token>>> rows;
};

} // namespace marked

namespace nextpilot::plotscope::base {

// 对位 markdownLinks.ts:8 `export interface IMarkdownEdit`。
struct IMarkdownEdit
{
    int start;
    int end;
    QString replacement;
};

// 对位 markdownLinks.ts:59 `export interface IMarkdownRewriteContext`。
struct IMarkdownRewriteContext
{
    // 对位 `readonly codeRanges`：代码段与围栏代码块在源里的范围（内容未被改写）。
    std::vector<IRange> codeRanges;
    // 对位 `readonly definitionRanges`：链接引用定义在源里的范围。
    std::vector<IRange> definitionRanges;
    // 对位 `readonly unlocatable`：源定位不到的链接与图片 token。
    std::vector<marked::Token> unlocatable;
};

// 对位 markdownLinks.ts:68 `export interface IMarkdownRewriter`。
struct IMarkdownRewriter
{
    virtual ~IMarkdownRewriter() = default;

    // 对位 `rewriteLink(token): string | undefined`：返回替换后的源，空表示原样保留。
    virtual std::optional<QString> rewriteLink(const marked::Token &token) const = 0;

    // 对位 `additionalEdits?(markdown, context)`：遍历把文档映射完之后的追加编辑。
    virtual std::vector<IMarkdownEdit> additionalEdits(const QString &markdown,
                                                       const IMarkdownRewriteContext &context) const
    {
        (void)markdown;
        (void)context;
        return {};
    }
};

// 对位 markdownLinks.ts:15 `function isOpaque(token)`：源被整体消费、内部不再找链接的 token。
bool isOpaque(const marked::Token &token);

// 对位 markdownLinks.ts:29 `function childrenOf(token)`。
std::vector<marked::Token> childrenOf(const marked::Token &token);

// 对位 markdownLinks.ts:48 `export function markdownTokensToPlainText(tokens)`。
QString markdownTokensToPlainText(const std::vector<marked::Token> &tokens);

// 对位 markdownLinks.ts:84 `function collectEdits(...)`：按文档序遍历，返回推进后的游标。
int collectEdits(const std::vector<marked::Token> &tokens, const QString &markdown, int cursor,
                 const IMarkdownRewriter &rewriter, std::vector<IMarkdownEdit> &edits, std::vector<IRange> &codeRanges,
                 std::vector<marked::Token> &unlocatable);

// 对位 markdownLinks.ts:136 `function findDefinitionRanges(tokens, markdown)`。
std::vector<IRange> findDefinitionRanges(const std::vector<marked::Token> &tokens, const QString &markdown);

// 对位 markdownLinks.ts:167 `export function rewriteMarkdownLinks(markdown, rewriter)`。
QString rewriteMarkdownLinks(const QString &markdown, const IMarkdownRewriter &rewriter);

} // namespace nextpilot::plotscope::base
