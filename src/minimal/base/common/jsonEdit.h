#pragma once

// 对位 VSCode `src/vs/base/common/jsonEdit.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 搬入：`removeProperty`（:10）、`setProperty`（:14）、`withFormatting`（:129）、`applyEdit`（:160）、
// `applyEdits`（:164）。
//
// 承载差异（如实标注）：
//   - 基准 `value: unknown` 以 `undefined` 表示“删除”，落 `std::optional<QVariant>`（空 = undefined）。
//   - 基准对象/数组字面量 `{ [lastSegment]: value }` / `[value]` 落 `QVariantMap` / `QVariantList`。
//   - 基准 `JSON.stringify(x)` 落 `QJsonArray` 单元素包裹后去掉方括号（`QJsonValue::fromVariant`
//     能吃标量，`QJsonDocument` 不能），得到的文本与基准一致。
//   - 基准 `getInsertionIndex?: (properties: string[]) => number` 落
//     `std::optional<std::function<int(const QStringList &)>>`。
//   - 基准 `throw new Error('Malformed AST')` / 不可插入错误落 `std::runtime_error`（消息原文照搬）。

#include "base/common/json.h"
#include "base/common/jsonFormatter.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonValue>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>

#include <algorithm>
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace nextpilot::plotscope::base {

// jsonEdit.ts:10 `export function removeProperty(text, path, formattingOptions): Edit[]`
inline std::vector<Edit> removeProperty(const QString &text, const JSONPath &path,
                                        const FormattingOptions &formattingOptions);

// jsonEdit.ts:160 `export function applyEdit(text: string, edit: Edit): string`
inline QString applyEdit(const QString &text, const Edit &edit)
{
    return text.mid(0, edit.offset) + edit.content + text.mid(edit.offset + edit.length);
}

// jsonEdit.ts:164 `export function applyEdits(text: string, edits: Edit[]): string`
inline QString applyEdits(const QString &text, const std::vector<Edit> &edits)
{
    std::vector<Edit> sortedEdits = edits;
    std::stable_sort(sortedEdits.begin(), sortedEdits.end(), [](const Edit &a, const Edit &b) {
        const int diff = a.offset - b.offset;
        if (diff == 0)
        {
            return a.length - b.length < 0;
        }
        return diff < 0;
    });
    QString result = text;
    int lastModifiedOffset = text.length();
    for (int i = static_cast<int>(sortedEdits.size()) - 1; i >= 0; i--)
    {
        const Edit &e = sortedEdits[static_cast<size_t>(i)];
        if (e.offset + e.length <= lastModifiedOffset)
        {
            result = applyEdit(result, e);
        }
        else
        {
            throw std::runtime_error("Overlapping edit");
        }
        lastModifiedOffset = e.offset;
    }
    return result;
}

// jsonEdit.ts:129 `export function withFormatting(text: string, edit: Edit, formattingOptions: FormattingOptions): Edit[]`
inline std::vector<Edit> withFormatting(const QString &text, const Edit &edit,
                                        const FormattingOptions &formattingOptions)
{
    // apply the edit
    QString newText = applyEdit(text, edit);

    // format the new text
    int begin = edit.offset;
    int end = edit.offset + edit.content.length();
    if (edit.length == 0 || edit.content.length() == 0)
    { // insert or remove
        while (begin > 0 && !isEOL(newText, begin - 1))
        {
            begin--;
        }
        while (end < newText.length() && !isEOL(newText, end))
        {
            end++;
        }
    }

    const std::vector<Edit> edits = format(newText, Range{begin, end - begin}, formattingOptions);

    // apply the formatting edits and track the begin and end offsets of the changes
    for (int i = static_cast<int>(edits.size()) - 1; i >= 0; i--)
    {
        const Edit &curr = edits[static_cast<size_t>(i)];
        newText = applyEdit(newText, curr);
        begin = std::min(begin, curr.offset);
        end = std::max(end, curr.offset + curr.length);
        end += curr.content.length() - curr.length;
    }
    // create a single edit with all changes
    const int editLength = text.length() - (newText.length() - end) - begin;
    return {Edit{begin, editLength, newText.mid(begin, end - begin)}};
}

// jsonEdit.ts:14 `export function setProperty(...): Edit[]`
inline std::vector<Edit>
setProperty(const QString &text, const JSONPath &originalPath, const std::optional<QVariant> &initialValue,
            const FormattingOptions &formattingOptions,
            const std::optional<std::function<int(const QStringList &)>> &getInsertionIndex = std::nullopt)
{
    // 基准 `JSON.stringify(x)`（含标量）→ `QJsonValue::fromVariant` 单元素包裹后去掉 `[` `]`。
    auto jsonStringify = [](const QVariant &value) -> QString {
        const QJsonArray wrapper{QJsonValue::fromVariant(value)};
        const QString serialized = QString::fromUtf8(QJsonDocument(wrapper).toJson(QJsonDocument::Compact));
        return serialized.mid(1, serialized.length() - 2);
    };

    JSONPath path = originalPath;
    std::vector<ParseError> errors;
    auto root = parseTree(text, errors);
    const Node *parent = nullptr;

    std::optional<QVariant> value = initialValue;
    std::optional<Segment> lastSegment;
    while (!path.empty())
    {
        lastSegment = path.back();
        path.pop_back();
        parent = findNodeAtLocation(root.get(), path);
        if (parent == nullptr && value.has_value())
        {
            if (std::holds_alternative<QString>(*lastSegment))
            {
                QVariantMap obj;
                obj[std::get<QString>(*lastSegment)] = *value;
                value = QVariant(obj);
            }
            else
            {
                value = QVariant(QVariantList{*value});
            }
        }
        else
        {
            break;
        }
    }

    if (!parent)
    {
        // empty document
        if (!value.has_value())
        {              // delete
            return {}; // property does not exist, nothing to do
        }
        Edit edit;
        edit.offset = root ? root->offset : 0;
        edit.length = root ? root->length : 0;
        edit.content = jsonStringify(*value);
        return withFormatting(text, edit, formattingOptions);
    }

    if (parent->type == NodeType::Object && lastSegment && std::holds_alternative<QString>(*lastSegment))
    {
        const QString key = std::get<QString>(*lastSegment);
        const JSONPath keyPath{Segment{key}};
        const Node *existing = findNodeAtLocation(parent, keyPath);
        if (existing != nullptr)
        {
            if (!value.has_value())
            { // delete
                if (!existing->parent)
                {
                    throw std::runtime_error("Malformed AST");
                }
                int propertyIndex = -1;
                for (size_t i = 0; i < parent->children.size(); i++)
                {
                    if (parent->children[i].get() == existing->parent)
                    {
                        propertyIndex = static_cast<int>(i);
                        break;
                    }
                }
                int removeBegin = 0;
                int removeEnd = existing->parent->offset + existing->parent->length;
                if (propertyIndex > 0)
                {
                    // remove the comma of the previous node
                    const Node *previous = parent->children[static_cast<size_t>(propertyIndex - 1)].get();
                    removeBegin = previous->offset + previous->length;
                }
                else
                {
                    removeBegin = parent->offset + 1;
                    if (parent->children.size() > 1)
                    {
                        // remove the comma of the next node
                        const Node *next = parent->children[1].get();
                        removeEnd = next->offset;
                    }
                    else
                    {
                        // remove the trailing comma of the only node
                        const auto scanner = createScanner(text, true);
                        scanner->setPosition(removeEnd);
                        if (scanner->scan() == SyntaxKind::CommaToken)
                        {
                            removeEnd = scanner->getPosition();
                        }
                    }
                }
                return withFormatting(text, Edit{removeBegin, removeEnd - removeBegin, QStringLiteral("")},
                                      formattingOptions);
            }
            else
            {
                // set value of existing property
                return withFormatting(text, Edit{existing->offset, existing->length, jsonStringify(*value)},
                                      formattingOptions);
            }
        }
        else
        {
            if (!value.has_value())
            {              // delete
                return {}; // property does not exist, nothing to do
            }
            const QString newProperty = jsonStringify(QVariant(key)) + QStringLiteral(": ") + jsonStringify(*value);
            int index = 0;
            if (getInsertionIndex)
            {
                QStringList properties;
                for (const auto &child : parent->children)
                {
                    properties.push_back(child->children.front()->value.value_or(QVariant()).toString());
                }
                index = (*getInsertionIndex)(properties);
            }
            else
            {
                index = static_cast<int>(parent->children.size());
            }
            Edit edit;
            if (index > 0)
            {
                const Node *previous = parent->children[static_cast<size_t>(index - 1)].get();
                edit = Edit{previous->offset + previous->length, 0, QStringLiteral(",") + newProperty};
            }
            else if (parent->children.empty())
            {
                edit = Edit{parent->offset + 1, 0, newProperty};
            }
            else
            {
                edit = Edit{parent->offset + 1, 0, newProperty + QStringLiteral(",")};
            }
            return withFormatting(text, edit, formattingOptions);
        }
    }
    else if (parent->type == NodeType::Array && lastSegment && std::holds_alternative<int>(*lastSegment))
    {
        const int lastIndex = std::get<int>(*lastSegment);
        if (value.has_value())
        {
            // Insert
            const QString newProperty = jsonStringify(*value);
            Edit edit;
            if (parent->children.empty() || lastIndex == 0)
            {
                edit = Edit{parent->offset + 1, 0,
                            parent->children.empty() ? newProperty : newProperty + QStringLiteral(",")};
            }
            else
            {
                const int index = lastIndex == -1 || lastIndex > static_cast<int>(parent->children.size())
                                      ? static_cast<int>(parent->children.size())
                                      : lastIndex;
                const Node *previous = parent->children[static_cast<size_t>(index - 1)].get();
                edit = Edit{previous->offset + previous->length, 0, QStringLiteral(",") + newProperty};
            }
            return withFormatting(text, edit, formattingOptions);
        }
        else
        {
            // Removal
            const int removalIndex = lastIndex;
            const Node *toRemove = parent->children[static_cast<size_t>(removalIndex)].get();
            Edit edit;
            if (parent->children.size() == 1)
            {
                // only item
                edit = Edit{parent->offset + 1, parent->length - 2, QStringLiteral("")};
            }
            else if (static_cast<int>(parent->children.size()) - 1 == removalIndex)
            {
                // last item
                const Node *previous = parent->children[static_cast<size_t>(removalIndex - 1)].get();
                const int offset = previous->offset + previous->length;
                const int parentEndOffset = parent->offset + parent->length;
                edit = Edit{offset, parentEndOffset - 1 - offset, QStringLiteral("")};
            }
            else
            {
                edit = Edit{toRemove->offset,
                            parent->children[static_cast<size_t>(removalIndex + 1)]->offset - toRemove->offset,
                            QStringLiteral("")};
            }
            return withFormatting(text, edit, formattingOptions);
        }
    }
    else
    {
        QString parentType;
        switch (parent->type)
        {
            case NodeType::Object: parentType = QStringLiteral("object"); break;
            case NodeType::Array: parentType = QStringLiteral("array"); break;
            case NodeType::Property: parentType = QStringLiteral("property"); break;
            case NodeType::String: parentType = QStringLiteral("string"); break;
            case NodeType::Number: parentType = QStringLiteral("number"); break;
            case NodeType::Boolean: parentType = QStringLiteral("boolean"); break;
            case NodeType::Null: parentType = QStringLiteral("null"); break;
        }
        const QString message =
            QStringLiteral("Can not add ") +
            (lastSegment && !std::holds_alternative<int>(*lastSegment) ? QStringLiteral("index")
                                                                       : QStringLiteral("property")) +
            QStringLiteral(" to parent of type ") + parentType;
        throw std::runtime_error(message.toStdString());
    }
}

inline std::vector<Edit> removeProperty(const QString &text, const JSONPath &path,
                                        const FormattingOptions &formattingOptions)
{
    return setProperty(text, path, std::nullopt, formattingOptions);
}

} // namespace nextpilot::plotscope::base
