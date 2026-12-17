#pragma once

// VSCode `IDialogService`（platform/dialogs/common/dialogs.ts）的 C++ 对位。
// 基准把接口（IDialogService）与请求/响应类型放同一文件；本仓按 C++ 习惯头源分离，
// 接口与数据结构在此，实现在 workbench/services/dialogs/common/dialogService.h。
//
// 对位基准 1.148.0 dialogs.ts 的类型（逐项）：
//   IBaseDialogOptions / IConfirmation / IConfirmationResult / ICheckbox / ICheckboxResult
//   IInput / IInputElement / IInputResult
//   IPrompt / IPromptButton / IPromptCancelButton / IPromptResult / IPromptResultWithCancel
//   IAsyncPromptResult / IAsyncPromptResultWithCancel / IDialogResult / DialogType
//   IDialogService（confirm/prompt/input/info/warn/error/about + hasDialog + 两个事件）
//
// C++ 承载差异（合法例外）：
//   - Promise<T> → 同步返回 T（基准 async confirm/prompt/input/info/... 返回 Promise）。
//     模态对话框天然同步，结果语义一致（豁免保留的正是这一条）。
//   - Event<void> → 回调 + 撤销句柄（IDisposable），本仓统一事件承载形态。
//   - IMarkdownString detail → QString（本仓无 Markdown 渲染，降级为纯文本；
//     基准 dialogs.ts 亦允许 native handler 降级为纯文本）。
//   - CancellationToken / ICustomDialogOptions → 本仓无对应承载，暂不引入（无调用点）。
//   - prompt<T> 泛型 → C++ 用非模板的 IPromptResult（result 为 int 序号），
//     choice 的 T 由调用方在回调闭包里捕获，功能等价。
//   - detail 的第二参数是 detail（基准）而非本仓旧 title；title 并入 IBaseDialogOptions.title。

#include "platform/instantiation/common/instantiation.h"
#include "base/common/lifecycle.h" // base::IDisposable（事件撤销句柄）
#include "base/common/severity.h"
#include "base/common/uri.h" // foundation::URI（IFileDialogService 契约族用）

#include <QList>
#include <QString>
#include <QStringList>
#include <functional>
#include <memory>
#include <optional>
#include <utility>
#include <variant>
#include <QVariantMap>

namespace nextpilot::plotscope::dialogs {

using foundation::Severity;

// 对位基准 dialogs.ts DialogType。
enum class DialogType
{
    None,
    Info,
    Error,
    Question,
    Warning,
};

// 对位基准 dialogs.ts ICheckbox。
struct ICheckbox
{
    QString label;
    bool checked = false;
};

// 对位基准 dialogs.ts ICheckboxResult。
struct ICheckboxResult
{
    bool checkboxChecked = false; // 仅在请求带 checkbox 时有意义

    // 对位基准：checkboxChecked 只在定义了 checkbox 时才给出。C++ 用 bool + 标志承载
    // 「是否定义」，避免 optional 引入（本仓 C++17）。
    bool hasCheckbox = false;
};

// 对位基准 dialogs.ts IBaseDialogOptions。
struct IBaseDialogOptions
{
    DialogType type = DialogType::None;
    QString title;
    QString message;
    QString detail; // 基准为 string | IMarkdownString，C++ 降级纯文本
    ICheckbox checkbox;
    bool hasCheckbox = false; // checkbox 是否指定：决定结果里 checkboxChecked 是否有效
};

// 对位基准 dialogs.ts IConfirmation（extends IBaseDialogOptions）。
struct IConfirmation : IBaseDialogOptions
{
    QString primaryButton; // 默认 Yes
    QString cancelButton;  // 默认 Cancel
};

// 对位基准 dialogs.ts IConfirmationResult。
struct IConfirmationResult : ICheckboxResult
{
    bool confirmed = false;
};

// 对位基准 dialogs.ts:97 IInputElement。
struct IInputElement
{
    enum class Type
    {
        Text,
        Password,
    };
    Type type = Type::Text;
    QString value;
    QString placeholder;
};

// 对位基准 dialogs.ts IInput（extends IConfirmation）。
struct IInput : IConfirmation
{
    QList<IInputElement> inputs;
};

// 对位基准 dialogs.ts IInputResult。
struct IInputResult : IConfirmationResult
{
    QStringList values; // 对应 inputs 顺序
};

// 对位基准 dialogs.ts IPromptBaseButton / IPromptButton。
// C++ 承载：run(checkbox) 返回 int（按钮结果序号），调用方在闭包里携带自己的 T。
struct IPromptButton
{
    QString label;
    std::function<int(const ICheckboxResult &)> run;
};

// 对位基准 dialogs.ts IPromptCancelButton。
struct IPromptCancelButton
{
    QString label; // 默认 Cancel
    std::function<int(const ICheckboxResult &)> run;
};

// 对位基准 dialogs.ts IPrompt<T>。
struct IPrompt : IBaseDialogOptions
{
    QList<IPromptButton> buttons;     // 默认 OK
    IPromptCancelButton cancelButton; // cancelConfigured 决定是否存在
    bool cancelConfigured = false;    // true 时展示取消按钮
};

// 对位基准 dialogs.ts IPromptResult<T> / IPromptResultWithCancel / IAsyncPromptResult。
// C++ 承载：Promise<T> → int 结果（同步），无 distinction。
struct IPromptResult : ICheckboxResult
{
    int result = -1; // 被按按钮的序号；-1 表示无（等价基准 undefined）
};

// 对位基准 dialogs.ts IDialogResult（联合类型）。C++ 用 variant 承载三种结果。
struct IDialogResult
{
    enum class Kind
    {
        Confirmation,
        Input,
        Prompt,
    };
    Kind kind = Kind::Confirmation;
    IConfirmationResult confirmation;
    IInputResult input;
    IPromptResult prompt;
};

// 对位基准 dialogs.ts IDialogArgs（model.show 的入参变体）。
struct IDialogArgs
{
    enum class Kind
    {
        Confirm,
        Prompt,
        Input,
        About,
    };
    Kind kind = Kind::Confirm;
    IConfirmation confirmation;
    IPrompt prompt;
    IInput input;
};

// ---- 对位基准 dialogs.ts 的具名契约（DOM/泛型/Promise 专属面按 C++ 承载差异收敛）----

// 对位基准 dialogs.ts:59 IConfirmDialogArgs。
struct IConfirmDialogArgs
{
    IConfirmation confirmation;
};

// 对位基准 dialogs.ts:84 IInputDialogArgs。
struct IInputDialogArgs
{
    IInput input;
};

// 对位基准 dialogs.ts:111 IPromptDialogArgs。
struct IPromptDialogArgs
{
    IPrompt prompt;
};

// 对位基准 dialogs.ts:115 IPromptBaseButton<T>（run 返回 T；C++ 以 QVariant 承载 T）。
struct IPromptBaseButton
{
    std::function<QVariant(const ICheckboxResult &)> run;
};

// 对位基准 dialogs.ts:152 IPromptWithCustomCancel<T>。
struct IPromptWithCustomCancel : IPrompt
{
    IPromptCancelButton cancelButtonCustom;
};

// 对位基准 dialogs.ts:156 IPromptWithDefaultCancel<T>（cancelButton 为 true|string）。
struct IPromptWithDefaultCancel : IPrompt
{
    QString cancelLabel; // 空串表示 true（默认 Cancel）
};

// 对位基准 dialogs.ts:168 IPromptResultWithCancel<T>（result 必有）。
struct IPromptResultWithCancel : IPromptResult
{
    QVariant resultValue;
};

// 对位基准 dialogs.ts:172 IAsyncPromptResult<T>（Promise<T> → QVariant 同步承载）。
struct IAsyncPromptResult : ICheckboxResult
{
    QVariant result;
};

// 对位基准 dialogs.ts:180 IAsyncPromptResultWithCancel<T>。
struct IAsyncPromptResultWithCancel : IAsyncPromptResult
{
    QVariant resultValue;
};

// 对位基准 dialogs.ts:292 ICustomDialogOptions。
// ThemeIcon/CancellationToken 无本仓对位物，icon/token 以字段占位保留签名面。
struct ICustomDialogOptions
{
    QStringList buttonDetails;
    QStringList classes;
    bool disableCloseAction = false;
    enum class Alignment
    {
        Horizontal,
        Vertical,
    };
    Alignment alignment = Alignment::Horizontal;
};

// 对位基准 dialogs.ts:308 ICustomDialogMarkdown。
// IMarkdownString → QString（markdown 文本）；actionHandler 的 Promise<bool> → bool 同步。
struct ICustomDialogMarkdown
{
    QString markdown;
    QStringList classes;
    std::function<bool(const QString &)> actionHandler;
};

// 对位基准 dialogs.ts:341 DialogKind（内部 enum，按数值对齐）。
enum class DialogKind
{
    Confirmation = 1,
    Prompt = 2,
    Input = 3,
};

// 对位基准 dialogs.ts:318 IDialogHandler（Promise→同步返回）。
class IDialogHandler
{
public:
    virtual ~IDialogHandler() = default;
    virtual IConfirmationResult confirm(const IConfirmation &confirmation) = 0;
    virtual IAsyncPromptResult prompt(const IPrompt &prompt) = 0;
    virtual IInputResult input(const IInput &input) = 0;
    virtual void about(const QString &title, const QString &details, const QString &detailsToCopy) = 0;
};

// 对位基准 dialogs.ts:347 AbstractDialogHandler（implements IDialogHandler 的抽象基类）。
class AbstractDialogHandler : public IDialogHandler
{
public:
    ~AbstractDialogHandler() override = default;
};

// 对位基准 dialogs.ts:640 INativeOpenDialogOptions。
struct INativeOpenDialogOptions
{
    bool forceNewWindow = false;
    QString defaultPath;
    QString telemetryEventName;
    QVariantMap telemetryExtraData;
};

// 对位基准 dialogs.ts IDialogService。
//
// 事件承载：onWillShowDialog / onDidShowDialog 的订阅返回撤销句柄（Event<void> → 回调+IDisposable）。
class IDialogService
{
public:
    virtual ~IDialogService() = default;

    // 对位基准 hasDialog：是否有模态对话框正在展示或排队。
    virtual bool hasDialog() const = 0;

    // 对位基准 onWillShowDialog / onDidShowDialog（Event<void>）。
    using DialogListener = std::function<void()>;
    virtual std::unique_ptr<base::IDisposable> onWillShowDialog(DialogListener listener) = 0;
    virtual std::unique_ptr<base::IDisposable> onDidShowDialog(DialogListener listener) = 0;

    // 对位基准 confirm(confirmation): Promise<IConfirmationResult> → 同步 IConfirmationResult。
    virtual IConfirmationResult confirm(const IConfirmation &confirmation) = 0;

    // 便捷重载（本仓承载差异，兼容旧调用点）：从 message/title 构造 IConfirmation。
    IConfirmationResult confirm(const QString &message, const QString &title = QString())
    {
        IConfirmation c;
        c.message = message;
        c.title = title;
        return confirm(c);
    }

    // 对位基准 prompt<T>(prompt): Promise<IPromptResult<T>> → 同步 IPromptResult。
    virtual IPromptResult prompt(const IPrompt &prompt) = 0;

    // 对位基准 input(input): Promise<IInputResult> → 同步 IInputResult。
    virtual IInputResult input(const IInput &input) = 0;

    // 对位基准 info/warn/error(message, detail?): Promise<void> → 同步 void。
    void info(const QString &message, const QString &detail = QString())
    {
        promptFromSeverity(Severity::Info, message, detail);
    }
    void warn(const QString &message, const QString &detail = QString())
    {
        promptFromSeverity(Severity::Warning, message, detail);
    }
    void error(const QString &message, const QString &detail = QString())
    {
        promptFromSeverity(Severity::Error, message, detail);
    }

    // 对位基准 about(): Promise<void> → 同步 void。
    virtual void about() = 0;

    // 旧便捷重载（本仓承载差异）：show(message, severity, title) 委托 prompt。
    void show(const QString &message, Severity severity, const QString &title = QString())
    {
        promptFromSeverity(severity, message, QString(), title);
    }

private:
    void promptFromSeverity(Severity severity, const QString &message, const QString &detail,
                            const QString &title = QString())
    {
        IPrompt p;
        p.type = severity == Severity::Error     ? DialogType::Error
                 : severity == Severity::Warning ? DialogType::Warning
                                                 : DialogType::Info;
        p.message = message;
        p.detail = detail;
        p.title = title;
        prompt(p);
    }
};

// VSCode IFileDialogService 契约族，与 IDialogService 同文件。原生弹窗由 browser 层注入，
// headless 走安全默认。Promise→同步、URI→foundation::URI 等承载差异。

using foundation::URI;

// 文件过滤器。
struct FileFilter
{
    QStringList extensions;
    QString name;
};

struct IPickAndOpenOptions
{
    bool forceNewWindow = false;
    std::optional<URI> defaultUri;
    QVariantMap telemetryExtraData;
    QStringList availableFileSystems;
    std::optional<QString> remoteAuthority;
};

// 打开文件/保存按钮标签。基准没有这个具名结构：dialogs.ts:236 / :260 的 saveLabel / openLabel
// 是内联匿名对象 `{ withMnemonic, withoutMnemonic }`；C++ 无法内联匿名类型，只能具名承载。
struct IDialogLabel
{
    QString withMnemonic;
    QString withoutMnemonic;
};

struct ISaveDialogOptions
{
    std::optional<QString> title;
    std::optional<URI> defaultUri;
    std::optional<QList<FileFilter>> filters;
    std::variant<QString, IDialogLabel> saveLabel;
    QStringList availableFileSystems;
};

struct IOpenDialogOptions
{
    std::optional<QString> title;
    std::optional<URI> defaultUri;
    std::variant<QString, IDialogLabel> openLabel;
    bool canSelectFiles = true;
    bool canSelectFolders = false;
    bool canSelectMany = false;
    std::optional<QList<FileFilter>> filters;
    QStringList availableFileSystems;
};

enum class ConfirmResult
{
    SAVE,
    DONT_SAVE,
    CANCEL,
};

class IFileDialogService
{
public:
    virtual ~IFileDialogService() = default;

    virtual URI defaultFilePath(const std::optional<QString> &schemeFilter = std::nullopt) = 0;
    virtual URI defaultFolderPath(const std::optional<QString> &schemeFilter = std::nullopt) = 0;
    virtual URI defaultWorkspacePath(const std::optional<QString> &schemeFilter = std::nullopt) = 0;

    virtual void pickFileFolderAndOpen(const IPickAndOpenOptions &options) = 0;
    virtual void pickFileAndOpen(const IPickAndOpenOptions &options) = 0;
    virtual void pickFolderAndOpen(const IPickAndOpenOptions &options) = 0;
    virtual void pickWorkspaceAndOpen(const IPickAndOpenOptions &options) = 0;

    virtual std::optional<URI> pickFileToSave(const URI &defaultUri, const QStringList &availableFileSystems = {}) = 0;

    virtual URI preferredHome(const std::optional<QString> &schemeFilter = std::nullopt) = 0;

    virtual std::optional<URI> showSaveDialog(const ISaveDialogOptions &options) = 0;
    virtual ConfirmResult showSaveConfirm(const QList<std::variant<QString, URI>> &fileNamesOrResources) = 0;
    virtual QList<URI> showOpenDialog(const IOpenDialogOptions &options) = 0;
};

} // namespace nextpilot::plotscope::dialogs

namespace nextpilot::plotscope::instantiation {
template <> struct ServiceTypeTag<dialogs::IDialogService>
{
    static QString value() { return QStringLiteral("dialogService"); }
};
template <> struct ServiceTypeTag<dialogs::IFileDialogService>
{
    static QString value() { return QStringLiteral("fileDialogService"); }
};
} // namespace nextpilot::plotscope::instantiation

// 服务标识（对位 VSCode 各服务文件内 Extensions 常量；去 k 前缀）。
namespace nextpilot::plotscope::workbench {
namespace Extensions {
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<::nextpilot::plotscope::dialogs::IDialogService>
    DialogService{"dialogService"};
// 对位基准 `export const IFileDialogService = createDecorator('fileDialogService')`。
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<::nextpilot::plotscope::dialogs::IFileDialogService>
    FileDialogService{"fileDialogService"};
} // namespace Extensions
} // namespace nextpilot::plotscope::workbench
