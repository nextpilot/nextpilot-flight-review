#pragma once

// 对位 VSCode platform/editor/common/editor.ts（1.148.0）。
// 所有基准具名类型按真实字段、真实继承、真实枚举值一比一承载；不造空壳、不用
// 等效承载者顶替。C++/TS 语言差异的映射约定：
//   - TS `?:` 可选字段 -> std::optional<T>
//   - TS `A | B` 联合     -> std::variant<A, B>
//   - TS `readonly`       -> 语义标记（字段保留可赋值，供 C++ 聚合初始化/反序列化）
//   - TS `Promise<void>`  -> void（本仓同步 FFI）
//   - TS `Event<T>`       -> foundation::Event<T>；DOM 容器 -> void*；HTMLElement -> void*
//   - TS `const enum` 的字符串值 -> enum class + std::variant<Enum, QString> 承载
//   - TS `object` / tuple -> 具名 struct

#include "base/common/event.h"
#include "base/common/lifecycle.h"
#include "base/common/uri.h"
#include "platform/contextkey/common/contextkey.h"
#include "platform/uriIdentity/common/uriIdentity.h"
#include "platform/window/common/window.h"

#include <QVariant>
#include <QString>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <variant>
#include <vector>

// ---- 运行层承载（非基准声明层，保留不动）--------------------------------
// IResourceEditorInput 在本仓是自定义编辑器/文本编辑器匹配的运行载体，消费端
// 以 {resource, mime, label} 聚合初始化（十几处），其 mime 是 customEditors
// selector 的运行层键。基准 editor.ts:94 的同名类型见下方 editor::IResourceEditorInput
// 的一比一契约；两者 namespace 隔离，互不冲突。
namespace nextpilot::plotscope::workbench {

struct IResourceEditorInput
{
    QString resource;
    QString mime;
    QString label;
};

inline bool operator==(const IResourceEditorInput &a, const IResourceEditorInput &b)
{
    return a.resource == b.resource && a.mime == b.mime;
}

} // namespace nextpilot::plotscope::workbench

// ---- 基准 editor.ts 具名契约（一比一）------------------------------------
namespace nextpilot::plotscope::editor {

using base::IDisposable;
using foundation::URI;

// editor.ts:132 EditorActivation：ACTIVATE=1, RESTORE=2, PRESERVE=3。
enum class EditorActivation
{
    ACTIVATE = 1,
    RESTORE,
    PRESERVE
};

// editor.ts:159 EditorResolution：EXCLUSIVE_ONLY=1。
enum class EditorResolution
{
    EXCLUSIVE_ONLY = 1
};

// editor.ts:169 EditorOpenSource：API=0, USER=1。
enum class EditorOpenSource
{
    API = 0,
    USER
};

// editor.ts:187 ViewColumn：Active=-1, Beside=-2, One=1 ... Nine=9。
enum class ViewColumn
{
    Active = -1,
    Beside = -2,
    One = 1,
    Two,
    Three,
    Four,
    Five,
    Six,
    Seven,
    Eight,
    Nine
};

// editor.ts:495 TextEditorSelectionRevealType：Center=0 ... NearTopIfOutsideViewport=3。
enum class TextEditorSelectionRevealType
{
    Center = 0,
    CenterIfOutsideViewport = 1,
    NearTop = 2,
    NearTopIfOutsideViewport = 3
};

// editor.ts:518 TextEditorSelectionSource：字符串枚举 'api' / 'code.navigation' / 'code.jump'。
// 用 enum class 承载具名成员，并提供到基准字符串值的映射（toSelectionSourceString）。
enum class TextEditorSelectionSource
{
    PROGRAMMATIC,
    NAVIGATION,
    JUMP
};

inline QString toSelectionSourceString(TextEditorSelectionSource source)
{
    switch (source)
    {
        case TextEditorSelectionSource::PROGRAMMATIC: return QStringLiteral("api");
        case TextEditorSelectionSource::NAVIGATION: return QStringLiteral("code.navigation");
        case TextEditorSelectionSource::JUMP: return QStringLiteral("code.jump");
    }
    return {};
}

// editor.ts:14 IResolvableEditorModel extends IDisposable：resolve(): Promise<void> / isResolved(): boolean。
class IResolvableEditorModel : public IDisposable
{
public:
    ~IResolvableEditorModel() override = default;

    virtual void resolve() = 0;
    virtual bool isResolved() const = 0;
};

// editor.ts:27 isResolvedEditorModel(model)：类型守卫，对位 dynamic_cast 判定。
inline bool isResolvedEditorModel(const IDisposable *model)
{
    return dynamic_cast<const IResolvableEditorModel *>(model) != nullptr;
}

// editor.ts:488 ITextEditorSelection。
struct ITextEditorSelection
{
    int startLineNumber = 0;
    int startColumn = 0;
    std::optional<int> endLineNumber;
    std::optional<int> endColumn;
};

// editor.ts:363 IModalEditorPartOptions（位置/尺寸/导航/sidebar）。
// navigation/sidebar 用裸指针承载 TS 的可选成员（nullptr = 未提供），避免 std::optional
// 对不完整类型实例化；二者定义见下方。Size/Position 为基准内联匿名对象的具名承载。
struct IModalEditorNavigation;
struct IModalEditorSidebar;

struct IModalEditorPartOptions
{
    std::optional<bool> maximized;
    struct Size
    {
        int width = 0;
        int height = 0;
    };
    struct Position
    {
        int left = 0;
        int top = 0;
    };
    std::optional<Size> size;
    std::optional<Position> position;
    const IModalEditorNavigation *navigation = nullptr;
    const IModalEditorSidebar *sidebar = nullptr;
};

// editor.ts:405 IModalEditorOptions。
struct IModalEditorOptions
{
    std::optional<bool> compactHeader;
    std::optional<bool> canMoveToEditorArea;
};

// editor.ts:425 IModalEditorOptionsProvider：getModalEditorOptions(): IModalEditorOptions | undefined。
struct IModalEditorOptionsProvider
{
    virtual ~IModalEditorOptionsProvider() = default;
    virtual std::optional<IModalEditorOptions> getModalEditorOptions() const = 0;
};

// editor.ts:429 isModalEditorOptionsProvider(obj)：类型守卫。
inline bool isModalEditorOptionsProvider(const IModalEditorOptionsProvider *obj) { return obj != nullptr; }

// editor.ts:433 canMoveModalEditorToEditorArea(obj)：未提供 provider 或选项非 false 即允许。
inline bool canMoveModalEditorToEditorArea(const IModalEditorOptionsProvider *obj)
{
    if (!isModalEditorOptionsProvider(obj))
    {
        return true;
    }
    const auto opts = obj->getModalEditorOptions();
    return !opts.has_value() || !opts->canMoveToEditorArea.has_value() || *opts->canMoveToEditorArea;
}

// editor.ts:470 IModalEditorNavigation：total / current / navigate(index)。
struct IModalEditorNavigation
{
    int total = 0;
    int current = 0;
    std::function<void(int)> navigate;
};

// editor.ts:440 IModalEditorSidebar：sidebarWidth?/sidebarHidden?/render(...)。
// render(container, onDidLayout, contextKeyService) -> IDisposable。
struct IModalEditorSidebar
{
    std::optional<double> sidebarWidth;
    std::optional<bool> sidebarHidden;
    std::function<IDisposable *(void *, foundation::Event<IModalEditorPartOptions::Size>,
                                commands::IContextKeyService *)>
        render;
};

// editor.ts:201 IEditorOptions（本仓基础打开选项 + auxiliary/modal 子面）。
struct IEditorOptions
{
    std::optional<bool> preserveFocus;
    std::optional<EditorActivation> activation;
    std::optional<bool> forceReload;
    std::optional<bool> revealIfVisible;
    std::optional<bool> revealIfOpened;
    std::optional<bool> pinned;
    std::optional<bool> sticky;
    std::optional<int> index;
    std::optional<bool> inactive;
    std::optional<bool> ignoreError;
    // override?: string | EditorResolution
    std::optional<std::variant<QString, EditorResolution>> overrideEditor;
    std::optional<EditorOpenSource> source;
    std::optional<bool> isExplicit;
    // viewState?: object -> QVariantMap 承载
    std::optional<QVariantMap> viewState;
    std::optional<bool> transient;
    // auxiliary?: { bounds?: Partial<IRectangle>; compact?; compactAllowsSplit?; alwaysOnTop? }
    struct Auxiliary
    {
        std::optional<window::IRectangle> bounds;
        std::optional<bool> compact;
        std::optional<bool> compactAllowsSplit;
        std::optional<bool> alwaysOnTop;
    };
    std::optional<Auxiliary> auxiliary;
    std::optional<IModalEditorPartOptions> modal;
};

// editor.ts:543 ITextEditorOptions extends IEditorOptions。
struct ITextEditorOptions : IEditorOptions
{
    std::optional<ITextEditorSelection> selection;
    std::optional<TextEditorSelectionRevealType> selectionRevealType;
    // selectionSource?: TextEditorSelectionSource | string
    std::optional<std::variant<TextEditorSelectionSource, QString>> selectionSource;
};

// editor.ts:562 ITextEditorChange = [originalStartLineNumber, originalEndLineNumberExclusive,
//   modifiedStartLineNumber, modifiedEndLineNumberExclusive]。tuple -> 具名 struct。
struct ITextEditorChange
{
    int originalStartLineNumber = 0;
    int originalEndLineNumberExclusive = 0;
    int modifiedStartLineNumber = 0;
    int modifiedEndLineNumberExclusive = 0;
};

// editor.ts:569 ITextEditorDiffInformation。
struct ITextEditorDiffInformation
{
    int documentVersion = 0;
    std::optional<URI> original;
    URI modified;
    std::vector<ITextEditorChange> changes;
};

// editor.ts:576 isTextEditorDiffInformationEqual(uriIdentityService, diff1, diff2)。
// 用 extUri().isEqual 比较 URI；changes 逐元素四元比较（对位基准 tuple 比较）。
inline bool isTextEditorDiffInformationEqual(const uriIdentity::IUriIdentityService &uriIdentityService,
                                             const std::optional<ITextEditorDiffInformation> &diff1,
                                             const std::optional<ITextEditorDiffInformation> &diff2)
{
    if (!diff1.has_value() || !diff2.has_value())
    {
        return !diff1.has_value() && !diff2.has_value();
    }
    if (diff1->documentVersion != diff2->documentVersion)
    {
        return false;
    }
    const auto &ext = uriIdentityService.extUri();
    if (!ext.isEqual(diff1->original.has_value() ? &*diff1->original : nullptr,
                     diff2->original.has_value() ? &*diff2->original : nullptr))
    {
        return false;
    }
    if (!ext.isEqual(&diff1->modified, &diff2->modified))
    {
        return false;
    }
    if (diff1->changes.size() != diff2->changes.size())
    {
        return false;
    }
    for (std::size_t i = 0; i < diff1->changes.size(); ++i)
    {
        const auto &a = diff1->changes[i];
        const auto &b = diff2->changes[i];
        if (a.originalStartLineNumber != b.originalStartLineNumber ||
            a.originalEndLineNumberExclusive != b.originalEndLineNumberExclusive ||
            a.modifiedStartLineNumber != b.modifiedStartLineNumber ||
            a.modifiedEndLineNumberExclusive != b.modifiedEndLineNumberExclusive)
        {
            return false;
        }
    }
    return true;
}

// editor.ts:34 IBaseUntypedEditorInput：options?/label?/description?。
struct IBaseUntypedEditorInput
{
    std::optional<IEditorOptions> options;
    std::optional<QString> label;
    std::optional<QString> description;
};

// editor.ts:52 IBaseResourceEditorInput extends IBaseUntypedEditorInput：forceUntitled?。
struct IBaseResourceEditorInput : IBaseUntypedEditorInput
{
    std::optional<bool> forceUntitled;
};

// editor.ts:68 IBaseTextResourceEditorInput extends IBaseResourceEditorInput：
// options?: ITextEditorOptions / contents? / encoding? / languageId?。
struct IBaseTextResourceEditorInput : IBaseResourceEditorInput
{
    std::optional<ITextEditorOptions> options;
    std::optional<QString> contents;
    std::optional<QString> encoding;
    std::optional<QString> languageId;
};

// editor.ts:94 IResourceEditorInput extends IBaseResourceEditorInput：resource: URI。
struct IResourceEditorInput : IBaseResourceEditorInput
{
    URI resource;
};

// editor.ts:102 ITextResourceEditorInput extends IResourceEditorInput, IBaseTextResourceEditorInput：
// options?: ITextEditorOptions。
struct ITextResourceEditorInput : IResourceEditorInput, IBaseTextResourceEditorInput
{
    std::optional<ITextEditorOptions> options;
};

// editor.ts:114 IResourceEditorInputIdentifier：typeId / editorId | undefined / resource。
struct IResourceEditorInputIdentifier
{
    QString typeId;
    std::optional<QString> editorId;
    URI resource;
};

} // namespace nextpilot::plotscope::editor
