#pragma once

// files.exclude 默认排除表（对位 VSCode 1.148.0 files.contribution.ts:167-171 的
// FILES_EXCLUDE_CONFIG default：桌面版 6 项，glob 形态 "**/<name>"）。
//   '**/.git': true, '**/.svn': true, '**/.hg': true, '**/.jj': true,
//   '**/.DS_Store': true, '**/Thumbs.db': true
// 基准匹配口径（explorerViewer.ts FileFilter）：无路径分隔符的 glob 匹配文件名；
// '**/' 前缀后接名字段 → 任意深度命中即整棵隐藏（目录命中时子树全部不出现）。
// 注：issue 旧文列有 CVS，1.148.0 默认表已不含该项——以基准 commit 为准。
// E2 只内置默认表常量；files.exclude 配置化（自定义 pattern / ! 反排除）在 [E3]。

#include <QString>
#include <QStringList>
#include <QRegularExpression>

#include <memory>

#include "base/common/lifecycle.h"
#include "platform/extensions/common/extensions.h"
#include "platform/instantiation/common/instantiation.h"
#include "workbench/common/contributions.h"

#include <memory>

namespace nextpilot::plotscope::workbench::files {

// 基准默认表（files.contribution.ts:167-171 逐字；glob 形态统一 "**/<name>"）。
inline QStringList defaultFilesExcludePatterns()
{
    return {QStringLiteral("**/.git"), QStringLiteral("**/.svn"),      QStringLiteral("**/.hg"),
            QStringLiteral("**/.jj"),  QStringLiteral("**/.DS_Store"), QStringLiteral("**/Thumbs.db")};
}

// 单条 glob 对文件名的匹配（对位基准"无路径分隔符的 pattern 匹配 basename"口径）：
// - 剥离 "**/" 前缀后按 basename 通配（wildcard）匹配，大小写敏感（基准 glob 默认）；
// - 不支持该形态（带路径分隔符的精确路径、! 反排除）返回 false——E2 只用默认表形态，
//   配置化时再扩展。
inline bool matchesExcludePattern(const QString &pattern, const QString &name)
{
    QString pat = pattern;
    if (pat.startsWith(QStringLiteral("**/")))
        pat.remove(0, 3);
    if (pat.isEmpty() || pat.contains(QLatin1Char('/')))
        return false;
    const QRegularExpression re(QRegularExpression::wildcardToRegularExpression(pat));
    if (!re.isValid())
        return false;
    return re.match(name).hasMatch();
}

// 默认表命中：任一 pattern 匹配名字即排除（目录命中 = 整棵隐藏）。
inline bool isExcludedByDefaults(const QString &name)
{
    for (const QString &pattern : defaultFilesExcludePatterns())
        if (matchesExcludePattern(pattern, name))
            return true;
    return false;
}

// E3 配置化：用户 files.exclude（schema 默认值 = 同一张表，object 形态 pattern→true）
// 叠加在默认表上。取值口径对位基准 FileFilter：对象键为 pattern，值为 false 的键
// 等价于把该 pattern 反排除（对默认表中的同一 pattern 生效）。
//
//   userExclude 值 = IConfigurationService::getValue("files.exclude").toObject()
//   （键 = glob pattern，bool）。
// 通用形态（无内置默认表）：E3-R1 的 explorer.autoRevealExclude 同口径复用——
// 对象键为 pattern，true = 排除、false = 反排除（对同名 pattern 的 true 生效）。
inline bool isExcludedByPatterns(const QString &name, const QStringList &extraPatterns,
                                 const QStringList &negatedPatterns)
{
    for (const QString &pattern : extraPatterns)
    {
        if (!matchesExcludePattern(pattern, name))
            continue;
        // 用户以同名 pattern 显式置 false：反排除（对位基准配置合并语义）。
        if (negatedPatterns.contains(pattern))
            continue;
        return true;
    }
    return false;
}

inline bool isExcludedByName(const QString &name, const QStringList &extraPatterns, const QStringList &negatedPatterns)
{
    for (const QString &pattern : defaultFilesExcludePatterns())
    {
        if (!matchesExcludePattern(pattern, name))
            continue;
        // 用户以同名 pattern 显式置 false：反排除（对位基准配置合并语义）。
        if (negatedPatterns.contains(pattern))
            continue;
        return true;
    }
    return isExcludedByPatterns(name, extraPatterns, negatedPatterns);
}

} // namespace nextpilot::plotscope::workbench::files

namespace nextpilot::plotscope::workbench {
class EditorResolverService;
class ILanguageService;
class IStatusbarService;
} // namespace nextpilot::plotscope::workbench

namespace nextpilot::plotscope::workbench::files {

class TextFileEditor;

// 内置文本编辑器贡献（对位 VSCode workbench/contrib/files/browser/files.contribution.ts 的注册面）：
// 声明高 priority 文本 customEditor、注册 TextFileEditor、声明内置语言。
// 编辑区动作命令各自归对位文件：find 两条在 editor/contrib/find/browser/findController，
// wordWrap 一条在 workbench/contrib/codeEditor/browser/toggleWordWrap。
// 靠静态登记自注册进组合根（对位 VSCode 的模块副作用导入），无需改装配入口。
class FilesContribution final : public ::nextpilot::plotscope::workbench::IWorkbenchContribution,
                                public ::nextpilot::plotscope::base::IDisposable
{
public:
    explicit FilesContribution(const ::nextpilot::plotscope::instantiation::ServicesAccessor &accessor);
    ~FilesContribution() override = default;

    void dispose() override;

    // 声明面（对位基准 contributes.customEditors 的一条）：ctor 与单测共用同一份，
    // 避免测试复刻字段后与产品声明漂移。
    static ::nextpilot::plotscope::workbench::IWebviewEditor editorDeclaration();

private:
    ::nextpilot::plotscope::workbench::EditorResolverService *m_registry = nullptr;
    // 只依赖 statusbar 公开接口（VSCode IStatusbarService），不碰外壳实现类型。
    ::nextpilot::plotscope::workbench::IStatusbarService *m_statusbar = nullptr;
    // 语言注册面（对位 VSCode ILanguageService）：内置语言由本贡献声明，卸载时撤销。
    ::nextpilot::plotscope::workbench::ILanguageService *m_languages = nullptr;
    std::unique_ptr<TextFileEditor> m_provider;
    std::unique_ptr<::nextpilot::plotscope::base::IDisposable> m_registration;
    // 编辑区动作命令句柄（对位基准 editor.action.toggleWordWrap / actions.find /
    // editor.action.startFindReplaceAction），实现分别在其对位文件里。
    std::unique_ptr<::nextpilot::plotscope::base::IDisposable> m_wordWrapAction;
    std::unique_ptr<::nextpilot::plotscope::base::IDisposable> m_findActions;
};

} // namespace nextpilot::plotscope::workbench::files