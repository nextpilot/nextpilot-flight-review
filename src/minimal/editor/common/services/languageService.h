#pragma once

// 对位 VSCode `ILanguageService`
// （`src/vs/editor/common/services/languageService.ts` 的 `LanguageService` +
//  `src/vs/workbench/services/language/common/languageService.ts` 的 `WorkbenchLanguageService`）。
//
// 本仓只补语言判定需要的最小面，不引入 LSP / tokenization / diagnostics / code actions：
// - `contributes.languages` 注册（id + extensions + filenames + filenamePatterns + firstLine）；
// - 后缀 / 文件名 / 首行 → languageId（对位 `guessLanguageIdByFilepathOrFirstLine`）；
// - `files.associations` 用户关联覆盖（对位 `updateMime()` + `languagesAssociations.ts` 三级顺序）。
//
// 三级判定顺序逐字对位基准 `getAssociations`：用户关联（`files.associations`）→
// 已注册语言（filename 精确 > filepattern 最长 > extension 最长）→ firstLine → `plaintext`。

#include "base/common/lifecycle.h"
#include "platform/instantiation/common/instantiation.h"
#include "platform/extensions/common/extensions.h"

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

#include <functional>
#include <memory>

namespace nextpilot::plotscope::workbench {

class IConfigurationService;

// 对位 languageService.ts :155 LanguageSelection implements ILanguageSelection：
// 语言 id 的选择结果 + 变更事件。基准 ctor 吃 IObservable<void> + selector，本仓以
// selector 回调 + 显式通知承载（载体差异：observable → 回调）。
class LanguageSelection
{
public:
    explicit LanguageSelection(std::function<QString()> selector) : m_selector(std::move(selector)) {}

    // 对位 get languageId()。
    QString languageId() const { return m_selector ? m_selector() : QStringLiteral("plaintext"); }
    // 对位 onDidChange: Event<string>（observable → 回调表载体差异）。
    void onDidChange(std::function<void(const QString &)> listener) { m_listeners.append(std::move(listener)); }
    // 选择源变化时由宿主通知（基准 observable.map 的驱动面）。
    void notifyChanged()
    {
        const QString id = languageId();
        for (const auto &listener : m_listeners)
            listener(id);
    }

private:
    std::function<QString()> m_selector;
    QList<std::function<void(const QString &)>> m_listeners;
};

// 对位基准 `PLAINTEXT_LANGUAGE_ID`（`editor/common/languages/modesRegistry.ts:11`）。
inline constexpr const char *kPlaintextLanguageId = "plaintext";
// 对位基准 `languagesAssociations.ts` 的 unknown 兜底 id（全不中时的返回值取自它）。
inline constexpr const char *kUnknownLanguageId = "unknown";

class ILanguageService
{
public:
    virtual ~ILanguageService() = default;

    // 对位 `registerLanguage(def: ILanguageExtensionPoint)`：id 为空返回 false；
    // 同 id 重复声明按基准「后声明者优先」覆盖并告警。
    virtual bool registerLanguage(const ILanguageContribution &def) = 0;
    // 对位基准 `registerLanguage` 返回的 IDisposable 撤销面：按 id 撤一条声明。
    virtual void unregisterLanguage(const QString &languageId) = 0;
    // 对位 `isRegisteredLanguageId`。
    virtual bool isRegisteredLanguageId(const QString &languageId) const = 0;
    // 对位 `getRegisteredLanguageIds`。
    virtual QStringList getRegisteredLanguageIds() const = 0;
    // 对位 `getExtensions` / `getFilenames` / `getMimeType`。
    virtual QStringList getExtensions(const QString &languageId) const = 0;
    virtual QStringList getFilenames(const QString &languageId) const = 0;
    virtual QString getMimeType(const QString &languageId) const = 0;
    // 对位 `getLanguageIdByLanguageName`：按 aliases 反查（大小写不敏感）。
    virtual QString getLanguageIdByLanguageName(const QString &languageName) const = 0;
    // 对位 `contributes.languages[].icon`（`languageExtensionPoint.ts` 的 icon.light/icon.dark）：
    // 取语言声明的主题图标 id；空=该语言未声明图标。供文件图标主题的 languageIds 兜底层消费。
    virtual QString iconForLanguage(const QString &languageId, bool dark) const = 0;

    // 对位 `guessLanguageIdByFilepathOrFirstLine(resource, firstLine)`：基准取 `at(0)`，
    // 未命中回落 `plaintext`（基准 `_createAndGetLanguageIdentifier` 的回落口径）。
    virtual QString guessLanguageIdByFilepathOrFirstLine(const QString &path,
                                                         const QString &firstLine = QString()) const = 0;

    // 对位 `onDidChange`：语言注册或 `files.associations` 变化后触发。
    virtual std::unique_ptr<base::IDisposable> onDidChange(std::function<void()> listener) = 0;

    // 对位 `WorkbenchLanguageService.updateMime()`：重读 `files.associations` 重建用户关联表。
    virtual void updateMime() = 0;
};

class LanguageService final : public ILanguageService
{
public:
    // configuration 为空时只认 `contributes.languages`（headless / 单测可用）。
    explicit LanguageService(IConfigurationService *configuration = nullptr);
    ~LanguageService() override;

    bool registerLanguage(const ILanguageContribution &def) override;
    void unregisterLanguage(const QString &languageId) override;
    bool isRegisteredLanguageId(const QString &languageId) const override;
    QStringList getRegisteredLanguageIds() const override;
    QStringList getExtensions(const QString &languageId) const override;
    QStringList getFilenames(const QString &languageId) const override;
    QString getMimeType(const QString &languageId) const override;
    QString getLanguageIdByLanguageName(const QString &languageName) const override;
    QString iconForLanguage(const QString &languageId, bool dark) const override;
    QString guessLanguageIdByFilepathOrFirstLine(const QString &path,
                                                 const QString &firstLine = QString()) const override;
    std::unique_ptr<base::IDisposable> onDidChange(std::function<void()> listener) override;
    void updateMime() override;

    // 对位基准 `ILanguageAssociation`（languagesAssociations.ts）：一条可匹配的关联。
    struct Association
    {
        QString id;
        QString mime;
        QString filename;    // 精确文件名（contributes.languages.filenames）
        QString extension;   // 带点后缀（contributes.languages.extensions）
        QString filepattern; // glob（contributes.languages.filenamePatterns / files.associations 键）
        QString firstline;   // 首行正则串（contributes.languages.firstLine）
    };

private:
    // 由 `m_languages` 重建 `m_associations`（对位 LanguagesRegistry.setDynamicLanguages）。
    void rebuildAssociations();
    // 按路径在给定关联表里选最具体的一条（对位 `getAssociationByPath`）。
    const Association *associationByPath(const QList<Association> &associations, const QString &path) const;
    // 按首行在给定关联表里选第一条命中（对位 `getAssociationByFirstline`）。
    const Association *associationByFirstline(const QList<Association> &associations, const QString &firstLine) const;
    // 取 languageId 的 mime；未注册回落 `text/x-<id>`（对位 `updateMime` 的 `||` 分支）。
    QString mimeForLanguage(const QString &languageId) const;
    void fireChanged();

    IConfigurationService *m_configuration = nullptr;
    QHash<QString, ILanguageContribution> m_languages;
    QStringList m_order;
    QList<Association> m_associations;     // contributes.languages 派生（对位 registeredAssociations）
    QList<Association> m_userAssociations; // files.associations 派生（对位 userRegisteredAssociations）
    quint64 m_nextListenerId = 1;
    QHash<quint64, std::function<void()>> m_listeners;
};

} // namespace nextpilot::plotscope::workbench

// 服务标识：对位基准 `workbench.common.main.ts` 的
// `registerSingleton(ILanguageService, WorkbenchLanguageService, InstantiationType.Eager)`。
namespace nextpilot::plotscope::workbench {
namespace Extensions {
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<::nextpilot::plotscope::workbench::LanguageService>
    LanguageService{"languageService"};
} // namespace Extensions
} // namespace nextpilot::plotscope::workbench
