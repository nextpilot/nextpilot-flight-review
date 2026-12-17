#include "platform/extensions/common/extensions.h"
#include "platform/actions/common/actions.h" // place 白名单走单表，不重复枚举

namespace nextpilot::plotscope::workbench {

bool editorPriorityFromString(const QString &text, EditorPriority *out)
{
    if (out == nullptr)
        return false;
    // 五档全覆盖，字符串逐字对齐 RegisteredEditorPriority（editorResolverService.ts:144-154）。
    if (text.compare(QLatin1String("exclusive"), Qt::CaseInsensitive) == 0)
    {
        *out = EditorPriority::Exclusive;
        return true;
    }
    if (text.compare(QLatin1String("default"), Qt::CaseInsensitive) == 0)
    {
        *out = EditorPriority::Default;
        return true;
    }
    if (text.compare(QLatin1String("builtin"), Qt::CaseInsensitive) == 0)
    {
        *out = EditorPriority::Builtin;
        return true;
    }
    if (text.compare(QLatin1String("option"), Qt::CaseInsensitive) == 0)
    {
        *out = EditorPriority::Option;
        return true;
    }
    if (text.compare(QLatin1String("explicit"), Qt::CaseInsensitive) == 0)
    {
        *out = EditorPriority::Explicit;
        return true;
    }
    return false;
}

QString editorPriorityToString(EditorPriority priority)
{
    switch (priority)
    {
        case EditorPriority::Exclusive: return QStringLiteral("exclusive");
        case EditorPriority::Default: return QStringLiteral("default");
        case EditorPriority::Builtin: return QStringLiteral("builtin");
        case EditorPriority::Option: return QStringLiteral("option");
        case EditorPriority::Explicit: return QStringLiteral("explicit");
    }
    return QStringLiteral("default");
}

namespace {
void addIssue(ParseResult &r, const QString &keyPath, const QString &msg)
{
    r.ok = false;
    r.issues.append(ParseIssue{keyPath, msg});
}

// 顶层已知键：commands / commandPalette / viewsContainers / views / menus / colors /
// customEditors / configuration / languages（对位 VSCode contributes.languages）/ datatypes（数据格式声明层）。
// 注意：VSCode IExtensionContributions（platform/extensions/common/extensions.ts:251）
// 无 statusbar 声明点——状态栏项走运行时 createStatusBarItem/addEntry，故本表不含 statusbar。
bool isKnownTopKey(const QString &key)
{
    static const QSet<QString> allowed = {
        QStringLiteral("commands"),      QStringLiteral("menus"),     QStringLiteral("viewsContainers"),
        QStringLiteral("views"),         QStringLiteral("colors"),    QStringLiteral("customEditors"),
        QStringLiteral("configuration"), QStringLiteral("languages"), QStringLiteral("datatypes")};
    return allowed.contains(key);
}

bool isKnownCommandField(const QString &key)
{
    static const QSet<QString> allowed = {QStringLiteral("command"), QStringLiteral("title"),
                                          QStringLiteral("category"), QStringLiteral("icon"), QStringLiteral("order")};
    return allowed.contains(key);
}

// menus 条目通用字段。
bool isKnownMenuField(const QString &key)
{
    static const QSet<QString> allowed = {QStringLiteral("command"), QStringLiteral("group"), QStringLiteral("when"),
                                          QStringLiteral("label"),   QStringLiteral("icon"),  QStringLiteral("order")};
    return allowed.contains(key);
}

bool isKnownViewContainerField(const QString &key)
{
    static const QSet<QString> allowed = {QStringLiteral("id"), QStringLiteral("title"), QStringLiteral("area"),
                                          QStringLiteral("icon"), QStringLiteral("order")};
    return allowed.contains(key);
}

bool isKnownViewField(const QString &key)
{
    static const QSet<QString> allowed = {QStringLiteral("id"),   QStringLiteral("name"), QStringLiteral("container"),
                                          QStringLiteral("icon"), QStringLiteral("when"), QStringLiteral("order")};
    return allowed.contains(key);
}

bool isKnownCustomEditorField(const QString &key)
{
    static const QSet<QString> allowed = {QStringLiteral("viewType"), QStringLiteral("displayName"),
                                          QStringLiteral("selector"), QStringLiteral("priority")};
    return allowed.contains(key);
}

bool isKnownSelectorField(const QString &key)
{
    static const QSet<QString> allowed = {QStringLiteral("mime"), QStringLiteral("filenamePattern"),
                                          QStringLiteral("scheme")};
    return allowed.contains(key);
}

// languages 条目字段（对位 VSCode ILanguageExtensionPoint：id/extensions/firstLine/aliases/configuration）。
bool isKnownLanguageField(const QString &key)
{
    static const QSet<QString> allowed = {QStringLiteral("id"),        QStringLiteral("extensions"),
                                          QStringLiteral("filenames"), QStringLiteral("filenamePatterns"),
                                          QStringLiteral("firstLine"), QStringLiteral("aliases"),
                                          QStringLiteral("mimetypes"), QStringLiteral("configuration"),
                                          QStringLiteral("icon")};
    return allowed.contains(key);
}

// datatypes 条目字段（数据格式声明：无 filenames/filenamePatterns/mimetypes/icon，
// 格式发现只靠后缀 + 首行特征）。
bool isKnownDatatypeField(const QString &key)
{
    static const QSet<QString> allowed = {QStringLiteral("id"), QStringLiteral("extensions"),
                                          QStringLiteral("firstLine"), QStringLiteral("aliases"),
                                          QStringLiteral("configuration")};
    return allowed.contains(key);
}

// contributes.languages[].icon 的逐字段校验（对位基准 `isValidLanguageExtensionPoint`：
// icon 必须是含 light 与 dark 两个 string 的 object，缺一即整条语言拒收）。
bool readLanguageIcon(const QJsonObject &obj, const QString &path, ILanguageContribution *out, ParseResult *result)
{
    if (!obj.contains(QStringLiteral("icon")))
        return true;
    const QJsonValue icon = obj.value(QStringLiteral("icon"));
    if (!icon.isObject())
    {
        addIssue(*result, path + QStringLiteral(".icon"),
                 QStringLiteral("icon 必须是含 light/dark 的 object，语言条目跳过"));
        return false;
    }
    const QJsonObject iconObj = icon.toObject();
    for (const char *field : {"light", "dark"})
    {
        const QJsonValue v = iconObj.value(QString::fromLatin1(field));
        if (!v.isString() || v.toString().isEmpty())
        {
            addIssue(*result, path + QStringLiteral(".icon.") + QString::fromLatin1(field),
                     QStringLiteral("icon 的 light/dark 必须是非空 string，语言条目跳过"));
            return false;
        }
    }
    out->iconLight = iconObj.value(QStringLiteral("light")).toString();
    out->iconDark = iconObj.value(QStringLiteral("dark")).toString();
    return true;
}

// configuration 条目字段（白名单 + title/iconId/order/properties 容器字段）。
bool isKnownConfigurationField(const QString &key)
{
    static const QSet<QString> allowed = {QStringLiteral("id"), QStringLiteral("title"), QStringLiteral("iconId"),
                                          QStringLiteral("order"), QStringLiteral("properties")};
    return allowed.contains(key);
}

// configuration 属性字段白名单（type/default/enum/enumDescriptions/minimum/
// maximum/pattern/description/markdownDescription/scope/order/editPresentation + category）。
bool isKnownConfigurationPropertyField(const QString &key)
{
    static const QSet<QString> allowed = {QStringLiteral("type"),
                                          QStringLiteral("default"),
                                          QStringLiteral("enum"),
                                          QStringLiteral("enumDescriptions"),
                                          QStringLiteral("minimum"),
                                          QStringLiteral("maximum"),
                                          QStringLiteral("pattern"),
                                          QStringLiteral("description"),
                                          QStringLiteral("markdownDescription"),
                                          QStringLiteral("scope"),
                                          QStringLiteral("order"),
                                          QStringLiteral("editPresentation"),
                                          QStringLiteral("category")};
    return allowed.contains(key);
}

// ：tab/section/horizontal 这类布局节点禁入 configuration——排版归工作台。
bool isForbiddenLayoutNode(const QString &key)
{
    static const QSet<QString> forbidden = {QStringLiteral("tab"), QStringLiteral("section"),
                                            QStringLiteral("horizontal")};
    return forbidden.contains(key);
}

// ：viewsContainers/views 只能落 sidebar/panel(bottom)/auxiliary/ribbon——
// 中央区只接受编辑器。area 恒无 "central"，出现即拒该条 + 诊断（防回归）。
bool isKnownContainerArea(const QString &area)
{
    static const QSet<QString> allowed = {QStringLiteral("sidebar"), QStringLiteral("panel"),
                                          QStringLiteral("auxiliaryBar"), QStringLiteral("ribbon")};
    return area.isEmpty() || allowed.contains(area);
}

// 校验 id 字段：空/非字符串 → 记 issue 返回 false。
bool requireId(const QJsonObject &obj, const QString &path, const QString &field, ParseResult &r)
{
    const QJsonValue v = obj.value(field);
    if (!v.isString() || v.toString().isEmpty())
    {
        addIssue(r, path + QLatin1Char('.') + field, QStringLiteral("缺 %1（或类型不符），跳过该条").arg(field));
        return false;
    }
    return true;
}

// 读一个整数字段（number/string 兼容），非法保持默认 0。
int readInt(const QJsonObject &obj, const QString &key)
{
    const QJsonValue v = obj.value(key);
    if (v.isDouble() || v.isString())
        return v.toVariant().toInt();
    return 0;
}

QStringList readStringList(const QJsonObject &obj, const QString &key)
{
    QStringList out;
    const QJsonValue v = obj.value(key);
    if (!v.isArray())
        return out;
    for (const QJsonValue &item : v.toArray())
        if (item.isString())
            out.append(item.toString());
    return out;
}
} // namespace

ParseResult parseManifestContributes(const QJsonObject &contributes, const QString &owner)
{
    ParseResult result;
    result.doc.owner = owner;

    // 畸形 JSON：contributes 本身不是对象 → 整条拒收。
    if (contributes.isEmpty())
    {
        addIssue(result, QStringLiteral("contributes"), QStringLiteral("contributes 为空或非对象，整条拒收"));
        return result;
    }

    // 全局 id 唯一：命令 / 视图 / 容器 / 颜色 / 状态栏 id 共用一张表。
    QSet<QString> seenIds;
    auto claimId = [&seenIds, &result](const QString &id, const QString &path) -> bool {
        if (id.isEmpty())
            return false;
        if (seenIds.contains(id))
        {
            addIssue(result, path, QStringLiteral("重复 id，后到者跳过（先到者保留）"));
            return false;
        }
        seenIds.insert(id);
        return true;
    };

    for (auto top = contributes.constBegin(); top != contributes.constEnd(); ++top)
    {
        const QString key = top.key();
        if (!isKnownTopKey(key))
        {
            addIssue(result, key, QStringLiteral("未知 contributes 键，跳过"));
            continue;
        }

        // ---------- commands ----------
        if (key == QLatin1String("commands"))
        {
            if (!top.value().isArray())
            {
                addIssue(result, QStringLiteral("commands"), QStringLiteral("commands 必须是数组，整条拒收"));
                continue;
            }
            const QJsonArray arr = top.value().toArray();
            for (int i = 0; i < arr.size(); ++i)
            {
                const QString path = QStringLiteral("commands[%1]").arg(i);
                if (!arr.at(i).isObject())
                {
                    addIssue(result, path, QStringLiteral("命令条目必须是对象，跳过"));
                    continue;
                }
                const QJsonObject obj = arr.at(i).toObject();
                for (auto f = obj.constBegin(); f != obj.constEnd(); ++f)
                    if (!isKnownCommandField(f.key()))
                        addIssue(result, path + QLatin1Char('.') + f.key(), QStringLiteral("命令条目未知字段，跳过"));

                if (!requireId(obj, path, QStringLiteral("command"), result))
                    continue;
                const QString id = obj.value(QStringLiteral("command")).toString();
                if (!claimId(id, path + QStringLiteral(".command")))
                    continue;

                ICommand c;
                c.command = id;
                c.title = obj.value(QStringLiteral("title")).toString();
                c.category = obj.value(QStringLiteral("category")).toString();
                c.icon = obj.value(QStringLiteral("icon")).toString();
                c.order = readInt(obj, QStringLiteral("order"));
                result.doc.commands.append(c);
            }
        }
        // ---------- menus ----------
        else if (key == QLatin1String("menus"))
        {
            if (!top.value().isObject())
            {
                addIssue(result, QStringLiteral("menus"), QStringLiteral("menus 必须是对象，整条拒收"));
                continue;
            }
            const QJsonObject menus = top.value().toObject();
            for (auto place = menus.constBegin(); place != menus.constEnd(); ++place)
            {
                const QString placeKey = place.key();
                // place 白名单以 actions.h 的 place→MenuId 单表为唯一真源（对位基准
                // menusExtensionPoint.ts 的 place 表），不再两处手写枚举。
                if (!isKnownMenuPlace(placeKey))
                {
                    addIssue(result, QStringLiteral("menus.") + placeKey, QStringLiteral("未支持的菜单 place，跳过"));
                    continue;
                }
                if (!place.value().isArray())
                {
                    addIssue(result, QStringLiteral("menus.") + placeKey,
                             QStringLiteral("菜单 place 必须是数组，整条拒收"));
                    continue;
                }
                const QJsonArray arr = place.value().toArray();
                for (int i = 0; i < arr.size(); ++i)
                {
                    const QString path = QStringLiteral("menus.%1[%2]").arg(placeKey).arg(i);
                    if (!arr.at(i).isObject())
                    {
                        addIssue(result, path, QStringLiteral("菜单条目必须是对象，跳过"));
                        continue;
                    }
                    const QJsonObject obj = arr.at(i).toObject();
                    for (auto f = obj.constBegin(); f != obj.constEnd(); ++f)
                        if (!isKnownMenuField(f.key()))
                            addIssue(result, path + QLatin1Char('.') + f.key(),
                                     QStringLiteral("菜单条目未知字段，跳过"));

                    if (!requireId(obj, path, QStringLiteral("command"), result))
                        continue;
                    // 对位基准 contributions.menus: { [context]: IMenu[] }——commandPalette 只是
                    // place 之一，与其余 place 共用 IMenu，不再保留专用结构。
                    IMenu item;
                    item.place = placeKey;
                    item.command = obj.value(QStringLiteral("command")).toString();
                    item.group = obj.value(QStringLiteral("group")).toString();
                    item.when = obj.value(QStringLiteral("when")).toString();
                    item.label = obj.value(QStringLiteral("label")).toString();
                    item.icon = obj.value(QStringLiteral("icon")).toString();
                    item.order = readInt(obj, QStringLiteral("order"));
                    result.doc.menuItems.append(item);
                }
            }
        }
        // ---------- viewsContainers ----------
        else if (key == QLatin1String("viewsContainers"))
        {
            if (!top.value().isArray())
            {
                addIssue(result, key, QStringLiteral("viewsContainers 必须是数组，整条拒收"));
                continue;
            }
            const QJsonArray arr = top.value().toArray();
            for (int i = 0; i < arr.size(); ++i)
            {
                const QString path = QStringLiteral("viewsContainers[%1]").arg(i);
                if (!arr.at(i).isObject())
                {
                    addIssue(result, path, QStringLiteral("容器条目必须是对象，跳过"));
                    continue;
                }
                const QJsonObject obj = arr.at(i).toObject();
                for (auto f = obj.constBegin(); f != obj.constEnd(); ++f)
                    if (!isKnownViewContainerField(f.key()))
                        addIssue(result, path + QLatin1Char('.') + f.key(), QStringLiteral("容器条目未知字段，跳过"));
                if (!requireId(obj, path, QStringLiteral("id"), result))
                    continue;
                const QString id = obj.value(QStringLiteral("id")).toString();
                // area 白名单：中央区只接受编辑器；非法 area 拒该条且不占坑。
                const QString area = obj.value(QStringLiteral("area")).toString();
                if (!isKnownContainerArea(area))
                {
                    addIssue(result, path + QStringLiteral(".area"),
                             QStringLiteral("area 只认 sidebar/bottom/auxiliary/ribbon，"
                                            "中央区只接受编辑器，拒该条"));
                    continue;
                }
                if (!claimId(id, path + QStringLiteral(".id")))
                    continue;
                IViewContainer c;
                c.id = id;
                c.title = obj.value(QStringLiteral("title")).toString();
                c.area = area;
                c.icon = obj.value(QStringLiteral("icon")).toString();
                c.order = readInt(obj, QStringLiteral("order"));
                result.doc.viewContainers.append(c);
            }
        }
        // ---------- views ----------
        else if (key == QLatin1String("views"))
        {
            if (!top.value().isArray())
            {
                addIssue(result, key, QStringLiteral("views 必须是数组，整条拒收"));
                continue;
            }
            const QJsonArray arr = top.value().toArray();
            for (int i = 0; i < arr.size(); ++i)
            {
                const QString path = QStringLiteral("views[%1]").arg(i);
                if (!arr.at(i).isObject())
                {
                    addIssue(result, path, QStringLiteral("视图条目必须是对象，跳过"));
                    continue;
                }
                const QJsonObject obj = arr.at(i).toObject();
                for (auto f = obj.constBegin(); f != obj.constEnd(); ++f)
                    if (!isKnownViewField(f.key()))
                        addIssue(result, path + QLatin1Char('.') + f.key(), QStringLiteral("视图条目未知字段，跳过"));
                if (!requireId(obj, path, QStringLiteral("id"), result))
                    continue;
                const QString id = obj.value(QStringLiteral("id")).toString();
                if (!claimId(id, path + QStringLiteral(".id")))
                    continue;
                IView v;
                v.id = id;
                v.name = obj.value(QStringLiteral("name")).toString();
                v.container = obj.value(QStringLiteral("container")).toString();
                v.icon = obj.value(QStringLiteral("icon")).toString();
                v.when = obj.value(QStringLiteral("when")).toString();
                v.order = readInt(obj, QStringLiteral("order"));
                result.doc.views.append(v);
            }
        }
        // ---------- colors ----------
        else if (key == QLatin1String("colors"))
        {
            if (!top.value().isObject())
            {
                addIssue(result, key, QStringLiteral("colors 必须是对象，整条拒收"));
                continue;
            }
            const QJsonObject colors = top.value().toObject();
            for (auto token = colors.constBegin(); token != colors.constEnd(); ++token)
            {
                const QString path = QStringLiteral("colors.%1").arg(token.key());
                if (!token.value().isObject())
                {
                    addIssue(result, path, QStringLiteral("颜色 token 必须是对象，跳过"));
                    continue;
                }
                if (!claimId(token.key(), path))
                    continue;
                const QJsonObject obj = token.value().toObject();
                IColor c;
                c.id = token.key();
                c.dark = obj.value(QStringLiteral("dark")).toString();
                c.light = obj.value(QStringLiteral("light")).toString();
                result.doc.colors.append(c);
            }
        }
        // ---------- languages（编辑器语言层，对位 VSCode contributes.languages）----------
        else if (key == QLatin1String("languages"))
        {
            if (!top.value().isArray())
            {
                addIssue(result, key, QStringLiteral("languages 必须是数组，整条拒收"));
                continue;
            }
            const QJsonArray arr = top.value().toArray();
            for (int i = 0; i < arr.size(); ++i)
            {
                const QString path = QStringLiteral("languages[%1]").arg(i);
                if (!arr.at(i).isObject())
                {
                    addIssue(result, path, QStringLiteral("语言条目必须是对象，跳过"));
                    continue;
                }
                const QJsonObject obj = arr.at(i).toObject();
                for (auto f = obj.constBegin(); f != obj.constEnd(); ++f)
                    if (!isKnownLanguageField(f.key()))
                        addIssue(result, path + QLatin1Char('.') + f.key(), QStringLiteral("语言条目未知字段，跳过"));
                if (!requireId(obj, path, QStringLiteral("id"), result))
                    continue;
                const QString id = obj.value(QStringLiteral("id")).toString();
                if (!claimId(id, path + QStringLiteral(".id")))
                    continue;
                ILanguageContribution lang;
                lang.id = id;
                lang.extensions = readStringList(obj, QStringLiteral("extensions"));
                lang.filenames = readStringList(obj, QStringLiteral("filenames"));
                lang.filenamePatterns = readStringList(obj, QStringLiteral("filenamePatterns"));
                lang.firstLine = obj.value(QStringLiteral("firstLine")).toString();
                lang.aliases = readStringList(obj, QStringLiteral("aliases"));
                lang.mimetypes = readStringList(obj, QStringLiteral("mimetypes"));
                lang.configuration = obj.value(QStringLiteral("configuration")).toString();
                // icon 逐字段校验（对位基准 isValidLanguageExtensionPoint）：坏 icon 整条拒收。
                if (!readLanguageIcon(obj, path, &lang, &result))
                    continue;
                result.doc.languages.append(lang);
            }
        }
        // ---------- datatypes（数据格式声明层）----------
        else if (key == QLatin1String("datatypes"))
        {
            if (!top.value().isArray())
            {
                addIssue(result, key, QStringLiteral("datatypes 必须是数组，整条拒收"));
                continue;
            }
            const QJsonArray arr = top.value().toArray();
            for (int i = 0; i < arr.size(); ++i)
            {
                const QString path = QStringLiteral("datatypes[%1]").arg(i);
                if (!arr.at(i).isObject())
                {
                    addIssue(result, path, QStringLiteral("数据格式条目必须是对象，跳过"));
                    continue;
                }
                const QJsonObject obj = arr.at(i).toObject();
                for (auto f = obj.constBegin(); f != obj.constEnd(); ++f)
                    if (!isKnownDatatypeField(f.key()))
                        addIssue(result, path + QLatin1Char('.') + f.key(),
                                 QStringLiteral("数据格式条目未知字段，跳过"));
                if (!requireId(obj, path, QStringLiteral("id"), result))
                    continue;
                const QString id = obj.value(QStringLiteral("id")).toString();
                if (!claimId(id, path + QStringLiteral(".id")))
                    continue;
                ILanguageContribution datatype;
                datatype.id = id;
                datatype.extensions = readStringList(obj, QStringLiteral("extensions"));
                datatype.firstLine = obj.value(QStringLiteral("firstLine")).toString();
                datatype.aliases = readStringList(obj, QStringLiteral("aliases"));
                datatype.configuration = obj.value(QStringLiteral("configuration")).toString();
                result.doc.datatypes.append(datatype);
            }
        }
        // ---------- customEditors ----------
        else if (key == QLatin1String("customEditors"))
        {
            if (!top.value().isArray())
            {
                addIssue(result, key, QStringLiteral("customEditors 必须是数组，整条拒收"));
                continue;
            }
            const QJsonArray arr = top.value().toArray();
            for (int i = 0; i < arr.size(); ++i)
            {
                const QString path = QStringLiteral("customEditors[%1]").arg(i);
                if (!arr.at(i).isObject())
                {
                    addIssue(result, path, QStringLiteral("编辑器条目必须是对象，跳过"));
                    continue;
                }
                const QJsonObject obj = arr.at(i).toObject();
                for (auto f = obj.constBegin(); f != obj.constEnd(); ++f)
                    if (!isKnownCustomEditorField(f.key()))
                        addIssue(result, path + QLatin1Char('.') + f.key(), QStringLiteral("编辑器条目未知字段，跳过"));
                if (!requireId(obj, path, QStringLiteral("viewType"), result))
                    continue;
                const QString id = obj.value(QStringLiteral("viewType")).toString();
                // selector 是 VSCode required 字段：校验全部前移到 claimId 之前——
                // 整条被拒时不占 seenIds 坑，后到的同 viewType 合法条目可递补
                // （裁定 52443049；seenIds 命令/视图/颜色/状态栏/编辑器共用，无回退手段）。
                if (!obj.value(QStringLiteral("selector")).isArray())
                {
                    addIssue(result, path + QStringLiteral(".selector"), QStringLiteral("selector 缺失或非法，整条拒"));
                    continue;
                }
                IWebviewEditor e;
                e.viewType = id;
                e.displayName = obj.value(QStringLiteral("displayName")).toString();
                // priority 对位基准 contributes.customEditors schema（extensionPoint.ts:30-36）：
                // 只接受 default / option / explicit 三档，缺省 default。
                // builtin（宿主内置）与 exclusive（宿主独占）由宿主代码使用，manifest 声明即拒（不静默当 default）。
                const QJsonValue priorityValue = obj.value(QStringLiteral("priority"));
                if (!priorityValue.isUndefined())
                {
                    EditorPriority parsed = EditorPriority::Default;
                    if (!priorityValue.isString() || !editorPriorityFromString(priorityValue.toString(), &parsed) ||
                        parsed == EditorPriority::Builtin || parsed == EditorPriority::Exclusive)
                    {
                        addIssue(result, path + QStringLiteral(".priority"),
                                 QStringLiteral("priority 只接受 \"default\" / \"option\" / \"explicit\"，跳过该字段"));
                    }
                    else
                        e.priority = parsed;
                }
                const QJsonArray sels = obj.value(QStringLiteral("selector")).toArray();
                for (int j = 0; j < sels.size(); ++j)
                {
                    const QString selPath = path + QStringLiteral(".selector[%1]").arg(j);
                    if (!sels.at(j).isObject())
                    {
                        addIssue(result, selPath, QStringLiteral("selector 条目必须是对象，跳过"));
                        continue;
                    }
                    const QJsonObject sobj = sels.at(j).toObject();
                    for (auto f = sobj.constBegin(); f != sobj.constEnd(); ++f)
                        if (!isKnownSelectorField(f.key()))
                            addIssue(result, selPath + QLatin1Char('.') + f.key(),
                                     QStringLiteral("selector 条目未知字段，跳过"));
                    ContributedEditorSelector sel;
                    sel.mime = sobj.value(QStringLiteral("mime")).toString();
                    sel.filenamePattern = sobj.value(QStringLiteral("filenamePattern")).toString();
                    sel.scheme = sobj.value(QStringLiteral("scheme")).toString();
                    if (sel.mime.isEmpty() && sel.filenamePattern.isEmpty() && sel.scheme.isEmpty())
                    {
                        addIssue(result, selPath, QStringLiteral("selector 缺 mime / filenamePattern / scheme，跳过"));
                        continue;
                    }
                    e.selector.append(sel);
                }
                if (e.selector.isEmpty())
                {
                    addIssue(result, path + QStringLiteral(".selector"), QStringLiteral("selector 全非法，整条拒"));
                    continue;
                }
                if (!claimId(id, path + QStringLiteral(".viewType")))
                    continue;
                result.doc.customEditors.append(e);
            }
        }
        // ---------- configuration ----------
        else if (key == QLatin1String("configuration"))
        {
            if (!top.value().isArray())
            {
                addIssue(result, key, QStringLiteral("configuration 必须是数组，整条拒收"));
                continue;
            }
            const QJsonArray arr = top.value().toArray();
            for (int i = 0; i < arr.size(); ++i)
            {
                const QString path = QStringLiteral("configuration[%1]").arg(i);
                if (!arr.at(i).isObject())
                {
                    addIssue(result, path, QStringLiteral("configuration 条目必须是对象，跳过"));
                    continue;
                }
                const QJsonObject obj = arr.at(i).toObject();
                bool layoutRejected = false;
                for (auto f = obj.constBegin(); f != obj.constEnd(); ++f)
                {
                    if (isForbiddenLayoutNode(f.key()))
                    {
                        // ：布局节点禁入——诊断并拒该节点（整条），不是只跳字段。
                        addIssue(
                            result, path + QLatin1Char('.') + f.key(),
                            QStringLiteral("布局节点 %1 禁入 configuration，拒该节点（排版归工作台）").arg(f.key()));
                        layoutRejected = true;
                    }
                    else if (!isKnownConfigurationField(f.key()))
                    {
                        addIssue(result, path + QLatin1Char('.') + f.key(),
                                 QStringLiteral("configuration 条目未知字段，跳过"));
                    }
                }
                if (layoutRejected)
                    continue;
                if (!obj.value(QStringLiteral("properties")).isObject())
                {
                    addIssue(result, path + QStringLiteral(".properties"),
                             QStringLiteral("properties 缺失或非法，拒该节点"));
                    continue;
                }
                IConfigurationNode spec;
                spec.id = obj.value(QStringLiteral("id")).toString();
                spec.title = obj.value(QStringLiteral("title")).toString();
                spec.iconId = obj.value(QStringLiteral("iconId")).toString();
                spec.order = readInt(obj, QStringLiteral("order"));
                const QJsonObject props = obj.value(QStringLiteral("properties")).toObject();
                for (auto p = props.constBegin(); p != props.constEnd(); ++p)
                {
                    const QString propPath = path + QStringLiteral(".properties.") + p.key();
                    if (!p.value().isObject())
                    {
                        addIssue(result, propPath, QStringLiteral("属性条目必须是对象，跳过"));
                        continue;
                    }
                    const QJsonObject pobj = p.value().toObject();
                    bool propRejected = false;
                    for (auto f = pobj.constBegin(); f != pobj.constEnd(); ++f)
                    {
                        if (isForbiddenLayoutNode(f.key()))
                        {
                            addIssue(result, propPath + QLatin1Char('.') + f.key(),
                                     QStringLiteral("布局节点 %1 禁入 configuration 属性，拒该条").arg(f.key()));
                            propRejected = true;
                        }
                        else if (!isKnownConfigurationPropertyField(f.key()))
                        {
                            addIssue(result, propPath + QLatin1Char('.') + f.key(),
                                     QStringLiteral("配置属性未知字段，跳过"));
                        }
                    }
                    if (propRejected)
                        continue;
                    const QJsonValue typeV = pobj.value(QStringLiteral("type"));
                    if (!typeV.isString() || typeV.toString().isEmpty())
                    {
                        addIssue(result, propPath + QStringLiteral(".type"),
                                 QStringLiteral("缺 type（或类型不符），跳过该条"));
                        continue;
                    }
                    IConfigurationPropertySchema prop;
                    prop.key = p.key();
                    prop.type = typeV.toString();
                    prop.defaultValue = pobj.value(QStringLiteral("default"));
                    prop.pattern = pobj.value(QStringLiteral("pattern")).toString();
                    prop.description = pobj.value(QStringLiteral("description")).toString();
                    prop.markdownDescription = pobj.value(QStringLiteral("markdownDescription")).toString();
                    prop.order = readInt(pobj, QStringLiteral("order"));
                    // editPresentation：基准 EditPresentationTypes 值域 multilineText/singlelineText
                    //（configurationRegistry.ts:282），枚举承载，值域外拒该条。
                    const QString editPresentation = pobj.value(QStringLiteral("editPresentation")).toString();
                    if (editPresentation.isEmpty())
                    {
                        // 未声明 → 基准 undefined（optional 空）。
                    }
                    else if (editPresentation == QLatin1String("multilineText"))
                        prop.editPresentation = EditPresentationTypes::Multiline;
                    else if (editPresentation == QLatin1String("singlelineText"))
                        prop.editPresentation = EditPresentationTypes::Singleline;
                    else
                    {
                        addIssue(result, propPath + QStringLiteral(".editPresentation"),
                                 QStringLiteral("editPresentation 不在 multilineText/singlelineText 值域内，拒该条"));
                        continue;
                    }
                    prop.category = pobj.value(QStringLiteral("category")).toString();
                    // scope：VSCode ConfigurationScope 7 值域（缺省 window），非法值拒该条。
                    // 对位基准 configurationRegistry.ts:193/1235 全 7 值；用 parseScope 统一
                    // 解析（已知值映射，未知回落 window），白名单在此显式列出以支持"非法值拒该条"。
                    const QString scope = pobj.value(QStringLiteral("scope")).toString();
                    static const QSet<QString> allowedScopes = {QStringLiteral("application"),
                                                                QStringLiteral("machine"),
                                                                QStringLiteral("application-machine"),
                                                                QStringLiteral("window"),
                                                                QStringLiteral("resource"),
                                                                QStringLiteral("language-overridable"),
                                                                QStringLiteral("machine-overridable")};
                    if (scope.isEmpty())
                        prop.scope = configuration::ConfigurationScope::Window;
                    else if (!allowedScopes.contains(scope))
                    {
                        addIssue(result, propPath + QStringLiteral(".scope"),
                                 QStringLiteral("scope 不在 application/machine/application-machine/"
                                                "window/resource/language-overridable/"
                                                "machine-overridable 值域内，拒该条"));
                        continue;
                    }
                    else
                        prop.scope = configuration::parseScope(scope);
                    // enum / enumDescriptions：给了就必须是数组（类型不符 → 拒该条）。
                    if (pobj.contains(QStringLiteral("enum")))
                    {
                        if (!pobj.value(QStringLiteral("enum")).isArray())
                        {
                            addIssue(result, propPath + QStringLiteral(".enum"),
                                     QStringLiteral("enum 必须是数组，拒该条"));
                            continue;
                        }
                        for (const auto &v : pobj.value(QStringLiteral("enum")).toArray())
                            prop.enumValues.append(v.toVariant().toString());
                    }
                    if (pobj.contains(QStringLiteral("enumDescriptions")))
                    {
                        if (!pobj.value(QStringLiteral("enumDescriptions")).isArray())
                        {
                            addIssue(result, propPath + QStringLiteral(".enumDescriptions"),
                                     QStringLiteral("enumDescriptions 必须是数组，拒该条"));
                            continue;
                        }
                        for (const auto &v : pobj.value(QStringLiteral("enumDescriptions")).toArray())
                            prop.enumDescriptions.append(v.toString());
                    }
                    // minimum / maximum：给了就必须是数字。
                    if (pobj.contains(QStringLiteral("minimum")))
                    {
                        if (!pobj.value(QStringLiteral("minimum")).isDouble())
                        {
                            addIssue(result, propPath + QStringLiteral(".minimum"),
                                     QStringLiteral("minimum 必须是数字，拒该条"));
                            continue;
                        }
                        prop.minimum = pobj.value(QStringLiteral("minimum")).toDouble();
                        prop.hasMinimum = true;
                    }
                    if (pobj.contains(QStringLiteral("maximum")))
                    {
                        if (!pobj.value(QStringLiteral("maximum")).isDouble())
                        {
                            addIssue(result, propPath + QStringLiteral(".maximum"),
                                     QStringLiteral("maximum 必须是数字，拒该条"));
                            continue;
                        }
                        prop.maximum = pobj.value(QStringLiteral("maximum")).toDouble();
                        prop.hasMaximum = true;
                    }
                    // 整条校验通过后再 claimId：被拒条目不占坑，
                    // 后到的同 key 合法条目可递补；seenIds 与命令/视图/编辑器共用。
                    if (!claimId(prop.key, propPath))
                        continue;
                    spec.properties.append(prop);
                }
                if (spec.properties.isEmpty())
                {
                    addIssue(result, path + QStringLiteral(".properties"), QStringLiteral("无合法属性，拒该节点"));
                    continue;
                }
                result.doc.configurations.append(spec);
            }
        }
    }

    return result;
}

// === DatatypesRegistry：contributes.languages 的消费端（对位 VSCode LanguagesRegistry）===
namespace {
QString normalizeSuffix(QString suffix)
{
    suffix = suffix.trimmed().toLower();
    if (!suffix.isEmpty() && !suffix.startsWith(QLatin1Char('.')))
        suffix.prepend(QLatin1Char('.'));
    return suffix;
}
} // namespace

void DatatypesRegistry::declare(const IExtensionContributions &contributes)
{
    // 消费 contributes.datatypes：数据格式声明不进 contributes.languages，
    // 编辑器语言声明不承载解析器发现。
    for (const ILanguageContribution &lang : contributes.datatypes)
    {
        ILanguageContribution stamped = lang;
        if (stamped.provider.isEmpty())
            stamped.provider = contributes.owner;
        if (!m_byId.contains(stamped.id))
            m_order.append(stamped.id); // 位次先占（同 id 后声明者覆盖内容，顺序不变）
        m_byId.insert(stamped.id, stamped);
    }
}

QString DatatypesRegistry::formatForSuffix(const QString &suffix) const
{
    const QString key = normalizeSuffix(suffix);
    if (key.isEmpty())
        return QString();
    for (const QString &id : m_order)
        if (m_byId.value(id).extensions.contains(key, Qt::CaseInsensitive))
            return id;
    return QString();
}

QString DatatypesRegistry::formatForPath(const QString &path) const
{
    const qsizetype dot = path.lastIndexOf(QLatin1Char('.'));
    const qsizetype slash = qMax(path.lastIndexOf(QLatin1Char('/')), path.lastIndexOf(QLatin1Char('\\')));
    if (dot <= slash || dot < 0)
        return QString();
    return formatForSuffix(path.mid(dot));
}

QString DatatypesRegistry::sniffFormat(const QByteArray &firstLine) const
{
    if (firstLine.isEmpty())
        return QString();
    const QByteArray head = firstLine.left(256);
    for (const QString &id : m_order)
    {
        const QString pattern = m_byId.value(id).firstLine;
        if (pattern.isEmpty())
            continue;
        // firstLine 是轻量特征串（对位 VSCode languages.firstLine 的正则语义），
        // 本仓用子串命中，避免引入正则引擎依赖；完整正则匹配留给具体 parser 的 sniff。
        if (head.contains(pattern.toUtf8()))
            return id;
    }
    return QString();
}

QStringList DatatypesRegistry::formats() const { return m_order; }

QStringList DatatypesRegistry::suffixes() const
{
    QStringList out;
    for (const QString &id : m_order)
        for (const QString &ext : m_byId.value(id).extensions)
        {
            const QString key = normalizeSuffix(ext);
            if (!key.isEmpty() && !out.contains(key, Qt::CaseInsensitive))
                out.append(key);
        }
    return out;
}

const ILanguageContribution *DatatypesRegistry::entry(const QString &id) const
{
    auto it = m_byId.constFind(id);
    return it == m_byId.constEnd() ? nullptr : &it.value();
}

void DatatypesRegistry::clear()
{
    m_byId.clear();
    m_order.clear();
}

} // namespace nextpilot::plotscope::workbench
