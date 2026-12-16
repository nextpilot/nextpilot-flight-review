#pragma once

// 对位 VSCode `platform/userDataProfile/common/userDataProfile.ts` 的 `IUserDataProfile`。
// 只带本仓当前真正用到的字段：`id`（`IStorageService.hasScope(profile)` /
// `canSwitchProfile` 判断）与 `globalStorageHome`（profile 库路径，`storageMain.ts:294-300`）。
// 基准其余字段（name、useDefaultFlags、settingsResource、extensionsResource 等）等有消费者再补，
// 不预置空字段。

#include "base/common/uri.h"

#include <QHash>
#include <QMap>
#include <QList>
#include <QString>
#include <QVariant>
#include <functional>
#include <optional>

namespace nextpilot::plotscope::storage {

// 对位基准 `DEFAULT_PROFILE_ID`（userDataProfile.ts）。
inline constexpr const char *DEFAULT_PROFILE_ID = "default";

struct IUserDataProfile
{
    QString id;
    // 对位基准 `profile.globalStorageHome`：<userDataDir>/User/globalStorage/（默认 profile）。
    QString globalStorageHome;

    // 对位基准 `isProfileUsingDefaultStorage(profile)`：`useDefaultFlags?.globalState === true`。
    // 本仓只承载 globalStorageHome，故以"落默认全局目录"等价判定（承载差异）。
    bool isUsingDefaultStorage() const;
};

inline bool IUserDataProfile::isUsingDefaultStorage() const
{
    return globalStorageHome.endsWith(QStringLiteral("/User/globalStorage/"));
}

// === 以下逐项对位 userDataProfile.ts 具名契约 ===
// URI → foundation::URI，Promise/Event → std::function/回调承载。

// userDataProfile.ts:37 ProfileResourceType（const enum，字符串值）。
enum class ProfileResourceType
{
    Settings,
    Keybindings,
    Snippets,
    Prompts,
    Tasks,
    Extensions,
    GlobalState,
    Mcp,
    LanguageModels
};

// userDataProfile.ts:52-55 设置/flags 类型族。
struct UseDefaultProfileFlags
{
    QHash<ProfileResourceType, bool> flags;
};
using ProfileResourceTypeFlags = UseDefaultProfileFlags;
using SettingValue = QVariant;
struct ISettingsDictionary
{
    QHash<QString, SettingValue> values;
};

// userDataProfile.ts:102 IParsedUserDataProfileTemplate。
struct IParsedUserDataProfileTemplate
{
    QString name;
    std::optional<QString> icon;
    std::optional<ISettingsDictionary> settings;
    QMap<QString, QString> globalState; // 基准 types.ts IStringDictionary<string>
};

// userDataProfile.ts:109 ISystemProfileTemplate extends IParsedUserDataProfileTemplate。
struct ISystemProfileTemplate : IParsedUserDataProfileTemplate
{
    QString id;
};

// userDataProfile.ts:113 DidChangeProfilesEvent。
struct DidChangeProfilesEvent
{
    QList<IUserDataProfile> added;
    QList<IUserDataProfile> removed;
    QList<IUserDataProfile> updated;
    QList<IUserDataProfile> all;
};

// userDataProfile.ts:115 WillCreateProfileEvent / :120 WillRemoveProfileEvent。
struct WillCreateProfileEvent
{
    IUserDataProfile profile;
    std::function<void()> join;
};
struct WillRemoveProfileEvent
{
    IUserDataProfile profile;
    std::function<void()> join;
};

// userDataProfile.ts:125 IUserDataProfileOptions。
struct IUserDataProfileOptions
{
    std::optional<QString> icon;
    std::optional<UseDefaultProfileFlags> useDefaultFlags;
    std::optional<bool> transient;
    std::optional<QList<foundation::URI>> workspaces;
};

// userDataProfile.ts:132 IUserDataProfileUpdateOptions extends Omit<Options,'icon'>。
struct IUserDataProfileUpdateOptions : IUserDataProfileOptions
{
    std::optional<QString> name;
    std::optional<QString> icon; // string | null（空 optional 承载 null）
};

// userDataProfile.ts:215 UserDataProfilesObject。
struct UserDataProfilesObject
{
    QList<IUserDataProfile> profiles;
    QHash<QString, IUserDataProfile> emptyWindows;
};

// userDataProfile.ts:220 StoredUserDataProfile。
struct StoredUserDataProfile
{
    QString name;
    foundation::URI location;
    std::optional<QString> icon;
    std::optional<UseDefaultProfileFlags> useDefaultFlags;
};

// userDataProfile.ts:227 StoredProfileAssociations。
struct StoredProfileAssociations
{
    QMap<QString, QString> workspaces;   // 基准 types.ts IStringDictionary<string>
    QMap<QString, QString> emptyWindows; // 基准 types.ts IStringDictionary<string>
};

// userDataProfile.ts:138 IUserDataProfilesService（轻量方法面）。
class IUserDataProfilesService
{
public:
    virtual ~IUserDataProfilesService() = default;
    virtual IUserDataProfile defaultProfile() const = 0;
    virtual QList<IUserDataProfile> profiles() const = 0;
    virtual std::optional<IUserDataProfile> getProfile(const QString &id) const = 0;
};

// userDataProfile.ts:234 UserDataProfilesService extends Disposable implements IUserDataProfilesService。
class UserDataProfilesService : public IUserDataProfilesService
{
public:
    IUserDataProfile defaultProfile() const override { return m_default; }
    QList<IUserDataProfile> profiles() const override { return m_profiles; }
    std::optional<IUserDataProfile> getProfile(const QString &id) const override
    {
        for (const auto &p : m_profiles)
            if (p.id == id)
                return p;
        return std::nullopt;
    }

protected:
    IUserDataProfile m_default;
    QList<IUserDataProfile> m_profiles;
};

// userDataProfile.ts:750 InMemoryUserDataProfilesService extends UserDataProfilesService。
class InMemoryUserDataProfilesService : public UserDataProfilesService
{
public:
    void setProfiles(const QList<IUserDataProfile> &profiles) { m_profiles = profiles; }
};

} // namespace nextpilot::plotscope::storage
