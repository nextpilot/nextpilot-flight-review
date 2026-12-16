#pragma once

#include "base/browser/ui/breadcrumbs/breadcrumbsWidget.h"
#include "editor/common/languages.h"

#include <QHash>
#include <QStringList>

namespace nextpilot::plotscope::editor {
class OutlineModelService;
} // namespace nextpilot::plotscope::editor

namespace nextpilot::plotscope::workbench {
class ICodeEditor;
class IConfigurationService;
} // namespace nextpilot::plotscope::workbench

namespace nextpilot::plotscope::scintillaeditor {

using ::nextpilot::plotscope::editor::SymbolKind;

// 面包屑符号路径逻辑层：对位 VSCode `breadcrumbsModel.ts` / `outlineModel.ts` 的
// 符号路径构造——从文档符号树中找出覆盖当前光标行的嵌套符号链（从外到内）。
// 纯函数，不依赖 UI；文件段由 widget 层加（本仓单文件编辑器场景，对应基准 filePath 段）。

struct BreadcrumbSymbol
{
    QString name;
    ::nextpilot::plotscope::editor::SymbolKind kind = ::nextpilot::plotscope::editor::SymbolKind::Variable;
    int line = 1;                     // selectionRange 起始行（1 基），点击 reveal 用。
    QList<BreadcrumbSymbol> children; // 子符号，供 picker 弹层列出候选。
};

// SymbolKind → breadcrumbs.show<Kind> 配置项名，26 项一一对应。
inline QString breadcrumbKindConfigName(::nextpilot::plotscope::editor::SymbolKind kind)
{
    switch (kind)
    {
        case SymbolKind::File: return QStringLiteral("showFiles");
        case SymbolKind::Module: return QStringLiteral("showModules");
        case SymbolKind::Namespace: return QStringLiteral("showNamespaces");
        case SymbolKind::Package: return QStringLiteral("showPackages");
        case SymbolKind::Class: return QStringLiteral("showClasses");
        case SymbolKind::Method: return QStringLiteral("showMethods");
        case SymbolKind::Property: return QStringLiteral("showProperties");
        case SymbolKind::Field: return QStringLiteral("showFields");
        case SymbolKind::Constructor: return QStringLiteral("showConstructors");
        case SymbolKind::Enum: return QStringLiteral("showEnums");
        case SymbolKind::Interface: return QStringLiteral("showInterfaces");
        case SymbolKind::Function: return QStringLiteral("showFunctions");
        case SymbolKind::Variable: return QStringLiteral("showVariables");
        case SymbolKind::Constant: return QStringLiteral("showConstants");
        case SymbolKind::String: return QStringLiteral("showStrings");
        case SymbolKind::Number: return QStringLiteral("showNumbers");
        case SymbolKind::Boolean: return QStringLiteral("showBooleans");
        case SymbolKind::Array: return QStringLiteral("showArrays");
        case SymbolKind::Object: return QStringLiteral("showObjects");
        case SymbolKind::Key: return QStringLiteral("showKeys");
        case SymbolKind::Null: return QStringLiteral("showNull");
        case SymbolKind::EnumMember: return QStringLiteral("showEnumMembers");
        case SymbolKind::Struct: return QStringLiteral("showStructs");
        case SymbolKind::Event: return QStringLiteral("showEvents");
        case SymbolKind::Operator: return QStringLiteral("showOperators");
        case SymbolKind::TypeParameter: return QStringLiteral("showTypeParameters");
    }
    return QString();
}

// SymbolKind → codicon 图标 id（对位 SymbolKinds.toIcon）。多 kind 共用同一字形，
// 与 VSCode codiconsLibrary 的别名关系一致。
inline QString breadcrumbSymbolIconId(::nextpilot::plotscope::editor::SymbolKind kind)
{
    switch (kind)
    {
        case SymbolKind::File: return QStringLiteral("symbolFile");
        // 基准 Codicon.symbolModule/Package/Namespace/Object 同为字形 0xea8b（字体 glyph 名
        // symbol-namespace），不是 symbolMisc(0xeb63，个人像字形)。
        case SymbolKind::Module:
        case SymbolKind::Package:
        case SymbolKind::Namespace:
        case SymbolKind::Object: return QStringLiteral("symbolModule");
        case SymbolKind::Class: return QStringLiteral("symbolClass");
        case SymbolKind::Method:
        case SymbolKind::Function:
        case SymbolKind::Constructor: return QStringLiteral("symbolMethod");
        case SymbolKind::Property: return QStringLiteral("symbolProperty");
        case SymbolKind::Field: return QStringLiteral("symbolField");
        case SymbolKind::Enum: return QStringLiteral("symbolEnum");
        case SymbolKind::Interface: return QStringLiteral("symbolInterface");
        case SymbolKind::Variable: return QStringLiteral("symbolVariable");
        case SymbolKind::Constant: return QStringLiteral("symbolConstant");
        case SymbolKind::String: return QStringLiteral("symbolString");
        case SymbolKind::Number: return QStringLiteral("symbolNumeric");
        case SymbolKind::Boolean:
        case SymbolKind::Null: return QStringLiteral("symbolBoolean");
        case SymbolKind::Array: return QStringLiteral("symbolArray");
        case SymbolKind::Key: return QStringLiteral("symbolKey");
        case SymbolKind::EnumMember: return QStringLiteral("symbolEnumMember");
        case SymbolKind::Struct: return QStringLiteral("symbolStructure");
        case SymbolKind::Event: return QStringLiteral("symbolEvent");
        case SymbolKind::Operator: return QStringLiteral("symbolOperator");
        case SymbolKind::TypeParameter: return QStringLiteral("symbolParameter");
    }
    return QStringLiteral("symbolProperty");
}

// BreadcrumbSymbol → 面包屑控件值对象。base 层不认识业务符号枚举，图标 id 与 type 排序键
// 在这里算好再交给控件（对位基准：base 的 BreadcrumbsItem 由上层实现，渲染器只取图标 id）。
inline BreadcrumbsItem toBreadcrumbsItem(const BreadcrumbSymbol &symbol)
{
    BreadcrumbsItem item;
    item.name = symbol.name;
    item.iconId = breadcrumbSymbolIconId(symbol.kind);
    item.kindRank = static_cast<int>(symbol.kind);
    item.line = symbol.line;
    for (const BreadcrumbSymbol &child : symbol.children)
        item.children.append(toBreadcrumbsItem(child));
    return item;
}

inline QList<BreadcrumbsItem> toBreadcrumbsItems(const QList<BreadcrumbSymbol> &symbols)
{
    QList<BreadcrumbsItem> items;
    for (const BreadcrumbSymbol &symbol : symbols)
        items.append(toBreadcrumbsItem(symbol));
    return items;
}

// 某符号是否显示。config 缺省视为 true（未注册时用默认值）；遇到首个被过滤项即截断整条链。
inline bool isBreadcrumbSymbolShown(::nextpilot::plotscope::editor::SymbolKind kind, const QHash<QString, bool> &config)
{
    const QString name = breadcrumbKindConfigName(kind);
    if (name.isEmpty())
        return true;
    auto it = config.constFind(name);
    return it == config.constEnd() || it.value();
}

// DocumentSymbol → BreadcrumbSymbol，递归带上子树（供 picker 弹层列候选）。
inline BreadcrumbSymbol toBreadcrumbSymbol(const ::nextpilot::plotscope::editor::DocumentSymbol &symbol)
{
    BreadcrumbSymbol out{symbol.name, symbol.kind, symbol.selectionRange.startLineNumber, {}};
    for (const auto &child : symbol.children)
        out.children.append(toBreadcrumbSymbol(child));
    return out;
}

// 在符号树中深度优先找覆盖 line 的最深符号链。range.startLineNumber..endLineNumber 含端点。
// 返回从最外层到最内层的符号；无覆盖时返回空（面包屑只显示文件段）。
// shown 按 SymbolKind 过滤：被过滤的符号截断其后的内层链（对位 _computeBreadcrumbs 的 break）。
inline QList<BreadcrumbSymbol> findBreadcrumbPath(const QList<::nextpilot::plotscope::editor::DocumentSymbol> &symbols,
                                                  int line, const QHash<QString, bool> &shown = QHash<QString, bool>())
{
    for (const auto &symbol : symbols)
    {
        if (line < symbol.range.startLineNumber || line > symbol.range.endLineNumber)
            continue;
        if (!isBreadcrumbSymbolShown(symbol.kind, shown))
            return {};
        QList<BreadcrumbSymbol> path;
        BreadcrumbSymbol crumb = toBreadcrumbSymbol(symbol);
        crumb.children = [&]() {
            QList<BreadcrumbSymbol> visible;
            for (const auto &child : symbol.children)
                if (isBreadcrumbSymbolShown(child.kind, shown))
                    visible.append(toBreadcrumbSymbol(child));
            return visible;
        }();
        path.append(crumb);
        const QList<BreadcrumbSymbol> childPath = findBreadcrumbPath(symbol.children, line, shown);
        for (const BreadcrumbSymbol &child : childPath)
            path.append(child);
        return path;
    }
    return {};
}

// 面包屑模型：对位 VSCode `breadcrumbsModel.ts` 的 BreadcrumbsModel。
//
// 基准每编辑器组持一个 BreadcrumbsControl，control 每次 update 新建一个 model
// （`this._model.value = new BreadcrumbsModel(uri, activeEditorPane)`），由 model 把
// 「文件 + 覆盖当前光标的符号链」算成 getElements()；breadcrumbs.filePath / symbolPath /
// show<Kind> 的取舍都落在这里。
//
// 本仓把基准的 editorPane 换成 ICodeEditor 契约面：workbench 层只认编辑器接口，
// 从它取 uri / 语言 / 当前行；符号模型由构造注入的 OutlineModelService 提供——
// 与基准从 editorPane + IOutlineModelService 取的是同一批数据，实现类不出现在这里。
class BreadcrumbsModel
{
public:
    BreadcrumbsModel(::nextpilot::plotscope::workbench::ICodeEditor *editor,
                     ::nextpilot::plotscope::workbench::IConfigurationService *configuration,
                     ::nextpilot::plotscope::editor::OutlineModelService *outlineService);

    // 对位 `resource: URI`：本仓编辑器承载单文件模型，取 modelUri()。
    QString resource() const;

    // 对位 `getFileName()`：breadcrumbs.filePath=off 时返回空（文件段不显示）。
    QString fileName() const;

    // 对位 `isRelative()`：本仓无 workspace 多根相对路径，恒 false。
    bool isRelative() const { return false; }

    // 对位 `hasSymbols()`。
    bool hasSymbols() const;

    // 对位 `getElements()` 的符号段：覆盖当前光标行的符号链（已按 show<Kind> 过滤、
    // 已按 breadcrumbs.symbolPath 取 off/last 语义）。文件段由 fileName() 单独给出，
    // 因为 base 控件的 setPath 把文件段与符号段分开渲染。
    QList<BreadcrumbsItem> getElements() const;

private:
    // 覆盖当前光标行的符号链（位置序，外到内）。
    QList<BreadcrumbSymbol> symbolPath() const;
    // breadcrumbs.show<Kind> 是否显示该符号类型。
    bool kindShown(::nextpilot::plotscope::editor::SymbolKind kind) const;
    QString configString(const QString &key, const QString &fallback) const;

    ::nextpilot::plotscope::workbench::ICodeEditor *m_editor = nullptr;
    ::nextpilot::plotscope::workbench::IConfigurationService *m_configuration = nullptr;
    ::nextpilot::plotscope::editor::OutlineModelService *m_outlineService = nullptr;
};

} // namespace nextpilot::plotscope::scintillaeditor
