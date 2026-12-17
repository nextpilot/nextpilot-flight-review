#pragma once

// 对位 VSCode `src/vs/base/common/tfIdf.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件全部搬完：`SparseEmbedding`/`TermFrequencies`/`DocumentOccurrences`（tfIdf.ts:9-11）、
// `countMapFrom`（:13）、`DocumentChunkEntry`（:21）、`TfIdfDocument`（:26）、`TfIdfScore`（:31）、
// `NormalizedTfIdfScore`（:39）、`TfIdfCalculator`（:47）、`normalizeTfIdfScores`（:190）。
//
// 承载差异（如实标注）：
//   - 基准 `Record<string, number>` / `Map<string, number>` 落 `std::map<QString, ...>`：
//     基准 Map 的迭代序是插入序，`std::map` 是键序；本文件内对这两类的使用只有查/增/删与
//     求和（与迭代序无关），故等价（`documents` 的迭代在 `calculateScores` 里影响结果顺序，
//     基准顺序本就不确定，同为“未定义顺序”语义）。
//   - 基准内联匿名对象 `{ readonly chunks: ... }` 按本仓约定落 `std::tuple`（不新增具名类型）。
//   - 基准 `private static *splitTerms` 是生成器，C++ 落一次性返回 `std::vector<QString>`
//     （调用方只有 `termFrequencies` 一处 for-of，语义等价）。
//   - 基准 `/\b\p{Letter}[\p{Letter}\d]{2,}\b/gu` 落 `QRegularExpression`（PCRE 支持
//     `\p{Letter}` 与 `\b`；`u` 标志在 C++ 由 UTF-16/Unicode 默认语义覆盖）。
//   - 基准 `Object.create(null)` 的稀疏字典落 `SparseEmbedding`（无原型链概念，等价）。
//   - 基准 `token.isCancellationRequested` 落 `token.isCancellationRequested()`。

#include "base/common/cancellation.h"

#include <QMap>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QVariant>

#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>
#include <vector>

namespace nextpilot::plotscope::base {

// tfIdf.ts:9 `type SparseEmbedding = Record<string, number>`
using SparseEmbedding = std::map<QString, double>;
// tfIdf.ts:10 `type TermFrequencies = Map<string, number>`
using TermFrequencies = std::map<QString, int>;
// tfIdf.ts:11 `type DocumentOccurrences = Map<string, number>`
using DocumentOccurrences = std::map<QString, int>;

// tfIdf.ts:13 `function countMapFrom<K>(values: Iterable<K>): Map<K, number>`
template <typename K> std::map<K, int> countMapFrom(const std::vector<K> &values)
{
    std::map<K, int> map;
    for (const K &value : values)
    {
        // 基准 `map.set(value, (map.get(value) ?? 0) + 1)`
        map[value] = map[value] + 1;
    }
    return map;
}

// tfIdf.ts:21 `interface DocumentChunkEntry`
struct DocumentChunkEntry
{
    QString text;
    TermFrequencies tf;
};

// tfIdf.ts:26 `export interface TfIdfDocument`
struct TfIdfDocument
{
    QString key;
    std::vector<QString> textChunks;
};

// tfIdf.ts:31 `export interface TfIdfScore`
struct TfIdfScore
{
    QString key;
    double score; // 基准注释：An unbounded number.
};

// tfIdf.ts:39 `export interface NormalizedTfIdfScore`
struct NormalizedTfIdfScore
{
    QString key;
    double score; // 基准注释：A number between 0 and 1.
};

// tfIdf.ts:47 `export class TfIdfCalculator`
class TfIdfCalculator
{
private:
    // tfIdf.ts:78 `private chunkCount = 0`
    int chunkCount = 0;

    // tfIdf.ts:80 `private readonly chunkOccurrences: DocumentOccurrences = new Map()`
    DocumentOccurrences chunkOccurrences;

    // tfIdf.ts:82 `private readonly documents = new Map<string, { readonly chunks: ... }>()`
    // 基准内联匿名对象按本仓约定落 std::tuple（单字段）。
    std::map<QString, std::tuple<std::vector<DocumentChunkEntry>>> documents;

    // tfIdf.ts:61 `private static termFrequencies(input: string): TermFrequencies`
    static TermFrequencies termFrequencies(const QString &input)
    {
        return countMapFrom(TfIdfCalculator::splitTerms(input));
    }

    // tfIdf.ts:66 `private static *splitTerms(input: string): Iterable<string>`
    static std::vector<QString> splitTerms(const QString &input)
    {
        const auto normalize = [](const QString &word) { return word.toLower(); };

        std::vector<QString> terms;

        // 基准 `for (const [word] of input.matchAll(/\b\p{Letter}[\p{Letter}\d]{2,}\b/gu))`
        static const QRegularExpression wordPattern(QStringLiteral("\\b\\p{Letter}[\\p{Letter}\\d]{2,}\\b"));
        QRegularExpressionMatchIterator matches = wordPattern.globalMatch(input);
        while (matches.hasNext())
        {
            const QString word = matches.next().captured(0);
            terms.push_back(normalize(word));

            // 基准 `word.replace(/([a-z])([A-Z])/g, '$1 $2').split(/\s+/g)`
            QString camelJoined;
            for (int i = 0; i < word.size(); ++i)
            {
                const QChar ch = word.at(i);
                if (i > 0 && word.at(i - 1) >= QLatin1Char('a') && word.at(i - 1) <= QLatin1Char('z') &&
                    ch >= QLatin1Char('A') && ch <= QLatin1Char('Z'))
                {
                    camelJoined += QLatin1Char(' ');
                }
                camelJoined += ch;
            }

            static const QRegularExpression whitespace(QStringLiteral("\\s+"));
            const QStringList camelParts = camelJoined.split(whitespace, Qt::SkipEmptyParts);

            if (camelParts.size() > 1)
            {
                static const QRegularExpression letterRuns(QStringLiteral("\\p{Letter}{3,}"));
                for (const QString &part : camelParts)
                {
                    // 基准 `if (part.length > 2 && /\p{Letter}{3,}/gu.test(part))`
                    if (part.size() > 2 && letterRuns.match(part).hasMatch())
                    {
                        terms.push_back(normalize(part));
                    }
                }
            }
        }

        return terms;
    }

    // tfIdf.ts:141 `private computeSimilarityScore(chunk, queryEmbedding, idfCache): number`
    double computeSimilarityScore(const DocumentChunkEntry &chunk, const SparseEmbedding &queryEmbedding,
                                  std::map<QString, double> &idfCache)
    {
        double sum = 0;
        for (const auto &[term, termTfidf] : queryEmbedding)
        {
            const auto chunkTfIt = chunk.tf.find(term);
            if (chunkTfIt == chunk.tf.end())
            {
                // 基准：Term does not appear in chunk so it has no contribution
                continue;
            }

            auto chunkIdfIt = idfCache.find(term);
            if (chunkIdfIt == idfCache.end())
            {
                chunkIdfIt = idfCache.emplace(term, this->computeIdf(term)).first;
            }

            const double chunkTfidf = static_cast<double>(chunkTfIt->second) * chunkIdfIt->second;
            sum += chunkTfidf * termTfidf;
        }
        return sum;
    }

    // tfIdf.ts:163 `private computeEmbedding(input: string): SparseEmbedding`
    SparseEmbedding computeEmbedding(const QString &input)
    {
        const TermFrequencies tf = TfIdfCalculator::termFrequencies(input);
        return this->computeTfidf(tf);
    }

    // tfIdf.ts:168 `private computeIdf(term: string): number`
    double computeIdf(const QString &term) const
    {
        const auto it = this->chunkOccurrences.find(term);
        const int chunkOccurrenceCount = it == this->chunkOccurrences.end() ? 0 : it->second;
        return chunkOccurrenceCount > 0 ? std::log(static_cast<double>(this->chunkCount + 1) / chunkOccurrenceCount)
                                        : 0;
    }

    // tfIdf.ts:174 `private computeTfidf(termFrequencies: TermFrequencies): SparseEmbedding`
    SparseEmbedding computeTfidf(const TermFrequencies &termFrequencies) const
    {
        SparseEmbedding embedding;
        for (const auto &[word, occurrences] : termFrequencies)
        {
            const double idf = this->computeIdf(word);
            if (idf > 0)
            {
                embedding[word] = static_cast<double>(occurrences) * idf;
            }
        }
        return embedding;
    }

public:
    // tfIdf.ts:48 `calculateScores(query: string, token: CancellationToken): TfIdfScore[]`
    std::vector<TfIdfScore> calculateScores(const QString &query, const foundation::CancellationToken &token)
    {
        const SparseEmbedding embedding = this->computeEmbedding(query);
        std::map<QString, double> idfCache;
        std::vector<TfIdfScore> scores;
        // 基准：For each document, generate one score
        for (const auto &[key, doc] : this->documents)
        {
            if (token.isCancellationRequested())
            {
                return {};
            }

            for (const DocumentChunkEntry &chunk : std::get<0>(doc))
            {
                const double score = this->computeSimilarityScore(chunk, embedding, idfCache);
                if (score > 0)
                {
                    scores.push_back(TfIdfScore{key, score});
                }
            }
        }

        return scores;
    }

    // tfIdf.ts:95 `updateDocuments(documents: ReadonlyArray<TfIdfDocument>): this`
    TfIdfCalculator &updateDocuments(const std::vector<TfIdfDocument> &documents)
    {
        for (const TfIdfDocument &document : documents)
        {
            this->deleteDocument(document.key);
        }

        for (const TfIdfDocument &doc : documents)
        {
            std::vector<DocumentChunkEntry> chunks;
            for (const QString &text : doc.textChunks)
            {
                // 基准 TODO 注释：See if we can compute the tf lazily ...
                const TermFrequencies tf = TfIdfCalculator::termFrequencies(text);

                // 基准：Update occurrences list
                for (const auto &[term, occurrences] : tf)
                {
                    Q_UNUSED(occurrences)
                    this->chunkOccurrences[term] = this->chunkOccurrences[term] + 1;
                }

                chunks.push_back(DocumentChunkEntry{text, tf});
            }

            this->chunkCount += static_cast<int>(chunks.size());
            this->documents[doc.key] = std::make_tuple(chunks);
        }
        return *this;
    }

    // tfIdf.ts:124 `deleteDocument(key: string)`
    void deleteDocument(const QString &key)
    {
        const auto docIt = this->documents.find(key);
        if (docIt == this->documents.end())
        {
            return;
        }
        const std::vector<DocumentChunkEntry> chunks = std::get<0>(docIt->second);

        this->documents.erase(key);
        this->chunkCount -= static_cast<int>(chunks.size());

        // 基准：Update term occurrences for the document
        for (const DocumentChunkEntry &chunk : chunks)
        {
            for (const auto &[term, occurrences] : chunk.tf)
            {
                Q_UNUSED(occurrences)
                const auto current = this->chunkOccurrences.find(term);
                if (current != this->chunkOccurrences.end())
                {
                    const int newOccurrences = current->second - 1;
                    if (newOccurrences <= 0)
                    {
                        this->chunkOccurrences.erase(term);
                    }
                    else
                    {
                        current->second = newOccurrences;
                    }
                }
            }
        }
    }
};

// tfIdf.ts:190 `export function normalizeTfIdfScores(scores: TfIdfScore[]): NormalizedTfIdfScore[]`
inline std::vector<NormalizedTfIdfScore> normalizeTfIdfScores(std::vector<TfIdfScore> scores)
{
    // 基准 `const result = scores.slice(0) as { score: number }[]`（拷贝）→ C++ 按值入参即拷贝

    // 基准 `result.sort((a, b) => b.score - a.score)`（降序）
    std::stable_sort(scores.begin(), scores.end(),
                     [](const TfIdfScore &a, const TfIdfScore &b) { return b.score < a.score; });

    // 基准 `const max = result[0]?.score ?? 0; if (max > 0) { for (...) score.score /= max; }`
    const double max = scores.empty() ? 0 : scores.front().score;
    std::vector<NormalizedTfIdfScore> result;
    result.reserve(scores.size());
    if (max > 0)
    {
        for (const TfIdfScore &score : scores)
        {
            result.push_back(NormalizedTfIdfScore{score.key, score.score / max});
        }
    }
    else
    {
        for (const TfIdfScore &score : scores)
        {
            result.push_back(NormalizedTfIdfScore{score.key, score.score});
        }
    }

    return result;
}

} // namespace nextpilot::plotscope::base
