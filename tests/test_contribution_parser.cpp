// ContributionParser 单测：
//   commands + menus.commandPalette + 三坏输入；
//   viewsContainers / views / menus 其余 place / colors / statusbar +  畸形用例。
// 只链 ps_registry + Qt6::Core，不碰工作台、不碰命令层。

#include "workbench/common/contributions.h"

#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>

#include <cstdio>

#include "doctest_compat.h"

using namespace nextpilot::plotscope::workbench;
namespace configuration = nextpilot::plotscope::configuration;

namespace {

QJsonObject fromJson(const char *s) { return QJsonDocument::fromJson(QByteArray(s)).object(); }

bool hasIssueContaining(const ParseResult &r, const QString &needle)
{
    for (const auto &i : r.issues)
        if (i.message.contains(needle))
            return true;
    return false;
}

// menus 在基准是 `{[context]: IMenu[]}`，commandPalette 只是 place 之一；本仓不再另立
// contributes.commandPalette 字段，故按 place 过滤 menuItems 取同一批项。
QList<IMenu> commandPaletteItems(const IExtensionContributions &contributions)
{
    QList<IMenu> out;
    for (const auto &menu : contributions.menuItems)
        if (menu.place == QStringLiteral("commandPalette"))
            out.append(menu);
    return out;
}
} // namespace

TEST_CASE("test contribution parser")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QCoreApplication app(_argc, _argv);

    // ===== commands + menus.commandPalette =====
    {
        ParseResult r = parseManifestContributes(fromJson(R"({
            "commands": [
                {"command":"hello.say","title":"说你好","category":"测试","icon":"chat","order":10},
                {"command":"hello.bye","title":"再见"}
            ],
            "menus": {
                "commandPalette": [
                    {"command":"hello.say","group":"z@1","when":"editor == canvas"},
                    {"command":"hello.bye"}
                ]
            }
        })"),
                                                 QStringLiteral("plotscope.hello"));
        CHECK(r.ok);
        CHECK(r.issues.isEmpty());
        CHECK(r.doc.commands.size() == 2);
        CHECK(commandPaletteItems(r.doc).size() == 2);
        CHECK(commandPaletteItems(r.doc).at(0).group == QLatin1String("z@1"));
    }

    // ===== viewsContainers / views 正常解析 =====
    {
        ParseResult r = parseManifestContributes(fromJson(R"({
            "viewsContainers": [
                {"id":"plot.side","title":"绘图","area":"sidebar","icon":"plot","order":30},
                {"id":"plot.panel","title":"日志","area":"panel"}
            ],
            "views": [
                {"id":"plot.props","name":"属性","container":"plot.side","when":"editor == canvas","order":5}
            ]
        })"),
                                                 QStringLiteral("plot"));
        CHECK(r.ok);
        CHECK(r.doc.viewContainers.size() == 2);
        CHECK(r.doc.viewContainers.at(0).id == QLatin1String("plot.side"));
        CHECK(r.doc.viewContainers.at(0).area == QLatin1String("sidebar"));
        CHECK(r.doc.viewContainers.at(0).order == 30);
        CHECK(r.doc.views.size() == 1);
        CHECK(r.doc.views.at(0).name == QStringLiteral("属性"));
        CHECK(r.doc.views.at(0).container == QLatin1String("plot.side"));
    }

    // ===== menus 其余 place（view/title / view/item/context / menubar / editor/context） =====
    {
        ParseResult r = parseManifestContributes(fromJson(R"({
            "menus": {
                "view/title": [{"command":"plot.reset","when":"view == plot.props","group":"navigation@1"}],
                "view/item/context": [{"command":"plot.del","when":"item.kind == curve"}],
                "menubar/plot": [{"command":"plot.new","label":"新建","icon":"plus","order":10}],
                "editor/context": [{"command":"plot.copy"}]
            }
        })"),
                                                 QStringLiteral("plot"));
        CHECK(r.ok);
        CHECK(r.doc.menuItems.size() == 4);
        // QJsonObject 按 key 字母序遍历，不依赖插入序——按 place 查找断言。
        auto findPlace = [&r](const QString &p) -> const IMenu * {
            for (const auto &it : r.doc.menuItems)
                if (it.place == p)
                    return &it;
            return nullptr;
        };
        const auto *vt = findPlace(QStringLiteral("view/title"));
        CHECK(vt != nullptr && vt->when == QLatin1String("view == plot.props"));
        CHECK(findPlace(QStringLiteral("view/item/context")) != nullptr);
        const auto *mb = findPlace(QStringLiteral("menubar/plot"));
        CHECK(mb != nullptr && mb->label == QStringLiteral("新建"));
        CHECK(findPlace(QStringLiteral("editor/context")) != nullptr);
    }

    // ===== colors 正常解析；statusbar 非官方贡献点，按未知键拒收 =====
    // VSCode IExtensionContributions（platform/extensions/common/extensions.ts:251）无 statusbar：
    // 状态栏项走运行时 createStatusBarItem/addEntry，manifest 里的 statusbar 必须被拒收防回归。
    {
        ParseResult r = parseManifestContributes(fromJson(R"({
            "colors": {"plot.cursor":{"dark":"#f2b134","light":"#1A73E8"}},
            "statusbar": [{"id":"plot.cursor.time","side":"right","priority":20,"text":"游标: --"}]
        })"),
                                                 QStringLiteral("plot"));
        CHECK(!r.ok);
        CHECK(hasIssueContaining(r, QStringLiteral("未知 contributes 键")));
        CHECK(r.doc.colors.size() == 1);
        CHECK(r.doc.colors.at(0).dark == QLatin1String("#f2b134"));
    }

    // ===== M3-a：customEditors 正常解析 =====
    {
        ParseResult r = parseManifestContributes(fromJson(R"({
            "customEditors": [
                {"viewType":"canvas","displayName":"画布","priority":"default",
                 "selector":[{"mime":"application/x-pschema"},{"filenamePattern":"*.pschema"}]}
            ]
        })"),
                                                 QStringLiteral("plot"));
        CHECK(r.ok);
        CHECK(r.doc.customEditors.size() == 1);
        const auto &e = r.doc.customEditors.at(0);
        CHECK(e.viewType == QLatin1String("canvas"));
        CHECK(e.displayName == QStringLiteral("画布"));
        CHECK(e.priority == nextpilot::plotscope::workbench::EditorPriority::Default);
        CHECK(e.selector.size() == 2);
        CHECK(e.selector.at(0).mime == QLatin1String("application/x-pschema"));
        CHECK(e.selector.at(1).filenamePattern == QLatin1String("*.pschema"));
    }

    // ===== M3-a：selector 必填（校验前移到 claimId 之前，裁定 52442966/52443049）=====
    // 先到者缺 selector / 全非法 → 整条拒且不占坑；后到者同 viewType 合法 → 递补保留。
    {
        ParseResult r = parseManifestContributes(fromJson(R"({
            "customEditors": [
                {"viewType":"web","displayName":"第一"},
                {"viewType":"web","displayName":"第二","selector":[{"mime":"text/html"}]},
                {"displayName":"缺 viewType"},
                {"viewType":"bad.sel","selector":[{"mime":""}]},
                {"viewType":"bad.arr","selector":"oops"}
            ]
        })"),
                                                 QStringLiteral("dup.owner"));
        CHECK(!r.ok);
        // web 第一条被整条拒且未占坑：不得出现第二条「重复 id」诊断。
        CHECK(!hasIssueContaining(r, QStringLiteral("重复")));
        CHECK(hasIssueContaining(r, QStringLiteral("缺 viewType")));
        CHECK(hasIssueContaining(r, QStringLiteral("selector 缺失或非法")));
        CHECK(hasIssueContaining(r, QStringLiteral("selector 全非法")));
        CHECK(r.doc.customEditors.size() == 1);
        CHECK(r.doc.customEditors.at(0).displayName == QStringLiteral("第二"));
    }

    // ===== configuration 正常解析（enum/minimum/maximum/pattern 各一例 + scope 缺省 window）=====
    {
        ParseResult r = parseManifestContributes(fromJson(R"({
            "configuration": [
                {"title":"绘图","iconId":"plot","order":10,
                 "properties":{
                    "plot.lineWidth":{"type":"number","default":2,"minimum":1,"maximum":10,"order":1,"category":"曲线"},
                    "plot.cursorMode":{"type":"string","default":"cross",
                        "enum":["cross","line","none"],"enumDescriptions":["十字","整线","隐藏"],"order":2},
                    "plot.title":{"type":"string","default":"","pattern":"^[^\\n]*$","order":3},
                    "plot.trace.format":{"type":"string","default":"json","order":4},
                    "plot.trace.raw":{"type":"string","default":"x","editPresentation":"multilineText","order":5},
                    "plot.workspace.only":{"type":"boolean","default":false,"scope":"resource","order":6}
                 }}
            ]
        })"),
                                                 QStringLiteral("plot"));
        CHECK(r.ok);
        CHECK(r.doc.configurations.size() == 1);
        const auto &spec = r.doc.configurations.at(0);
        CHECK(spec.title == QStringLiteral("绘图"));
        CHECK(spec.order == 10);
        CHECK(spec.properties.size() == 6);
        const auto *lw = [&spec]() -> const IConfigurationPropertySchema * {
            for (const auto &p : spec.properties)
                if (p.key == QLatin1String("plot.lineWidth"))
                    return &p;
            return nullptr;
        }();
        CHECK(lw != nullptr);
        CHECK(lw->type == QLatin1String("number"));
        CHECK(lw->hasMinimum && lw->minimum == 1.0);
        CHECK(lw->hasMaximum && lw->maximum == 10.0);
        CHECK(lw->category == QStringLiteral("曲线"));
        const auto *cursor = [&spec]() -> const IConfigurationPropertySchema * {
            for (const auto &p : spec.properties)
                if (p.key == QLatin1String("plot.cursorMode"))
                    return &p;
            return nullptr;
        }();
        CHECK(cursor != nullptr);
        CHECK(cursor->enumValues.size() == 3);
        CHECK(cursor->enumValues.at(0) == QLatin1String("cross"));
        CHECK(cursor->enumDescriptions.at(1) == QStringLiteral("整线"));
        const auto *title = [&spec]() -> const IConfigurationPropertySchema * {
            for (const auto &p : spec.properties)
                if (p.key == QLatin1String("plot.title"))
                    return &p;
            return nullptr;
        }();
        CHECK(title != nullptr && title->pattern == QLatin1String("^[^\\n]*$"));
        const auto *ws = [&spec]() -> const IConfigurationPropertySchema * {
            for (const auto &p : spec.properties)
                if (p.key == QLatin1String("plot.workspace.only"))
                    return &p;
            return nullptr;
        }();
        CHECK(ws != nullptr && ws->scope == std::optional(configuration::ConfigurationScope::Resource));
        const auto *raw = [&spec]() -> const IConfigurationPropertySchema * {
            for (const auto &p : spec.properties)
                if (p.key == QLatin1String("plot.trace.raw"))
                    return &p;
            return nullptr;
        }();
        CHECK(raw != nullptr && raw->editPresentation == EditPresentationTypes::Multiline);
        // scope 缺省 = window（VSCode ConfigurationScope）
        const auto *fmt = [&spec]() -> const IConfigurationPropertySchema * {
            for (const auto &p : spec.properties)
                if (p.key == QLatin1String("plot.trace.format"))
                    return &p;
            return nullptr;
        }();
        CHECK(fmt != nullptr && fmt->scope == std::optional(configuration::ConfigurationScope::Window));
    }

    // ===== scope 六值域：application/machine/window/resource/language-overridable/
    // machine-overridable 全部可解析；域外值拒该条 =====
    {
        ParseResult r = parseManifestContributes(fromJson(R"({
            "configuration": [
                {"title":"S","properties":{
                    "s.application":{"type":"boolean","scope":"application"},
                    "s.machine":{"type":"boolean","scope":"machine"},
                    "s.window":{"type":"boolean","scope":"window"},
                    "s.resource":{"type":"boolean","scope":"resource"},
                    "s.lang":{"type":"boolean","scope":"language-overridable"},
                    "s.machovr":{"type":"boolean","scope":"machine-overridable"}
                 }}
            ]
        })"),
                                                 QStringLiteral("s.ok"));
        CHECK(r.ok);
        CHECK(r.doc.configurations.size() == 1);
        CHECK(r.doc.configurations.at(0).properties.size() == 6);
        for (const auto &p : r.doc.configurations.at(0).properties)
            CHECK(p.scope.has_value());
        ParseResult bad = parseManifestContributes(fromJson(R"({
            "configuration": [
                {"title":"B","properties":{"s.bad":{"type":"boolean","scope":"user"}}},
                {"title":"G","properties":{"s.good":{"type":"boolean","default":true}}}
            ]
        })"),
                                                   QStringLiteral("s.bad"));
        CHECK(hasIssueContaining(bad, QStringLiteral("scope")));
        // 被拒条目不占坑：后到合法条目递补（整条校验通过后再占唯一名）。
        bool goodKept = false;
        for (const auto &s : bad.doc.configurations)
            for (const auto &p : s.properties)
                goodKept |= p.key == QLatin1String("s.good");
        CHECK(goodKept);
    }

    // ===== 重复点号键拒 + 诊断（先到者保留，seenIds 共用）=====
    {
        ParseResult r = parseManifestContributes(fromJson(R"({
            "configuration": [
                {"title":"A","properties":{"plot.dup":{"type":"number","default":1}}},
                {"title":"B","properties":{"plot.dup":{"type":"number","default":2}}}
            ]
        })"),
                                                 QStringLiteral("dup.cfg"));
        CHECK(!r.ok);
        CHECK(hasIssueContaining(r, QStringLiteral("重复")));
        // 后到节点因唯一属性被跳过而整节点拒（无合法属性），只剩先到节点。
        CHECK(r.doc.configurations.size() == 1);
        const auto *first = &r.doc.configurations.at(0);
        const auto *kept = [&r]() -> const IConfigurationPropertySchema * {
            for (const auto &s : r.doc.configurations)
                for (const auto &p : s.properties)
                    if (p.key == QLatin1String("plot.dup"))
                        return &p;
            return nullptr;
        }();
        CHECK(kept == &first->properties.at(0));
        CHECK(kept->defaultValue.toDouble() == 1.0);
    }

    // ===== 布局节点 tab/section/horizontal 拒该节点 + 被拒条目不占坑（后到合法递补）=====
    {
        ParseResult r = parseManifestContributes(fromJson(R"({
            "configuration": [
                {"title":"坏","tab":"通用","properties":{"plot.bad":{"type":"number"}}},
                {"title":"好","properties":{"plot.bad":{"type":"number","default":5}}}
            ]
        })"),
                                                 QStringLiteral("layout.cfg"));
        CHECK(!r.ok);
        CHECK(hasIssueContaining(r, QStringLiteral("布局节点")));
        // 第一节点被整条拒且 plot.bad 未占坑：第二条合法递补，不得出现「重复」诊断。
        CHECK(!hasIssueContaining(r, QStringLiteral("重复")));
        CHECK(r.doc.configurations.size() == 1);
        CHECK(r.doc.configurations.at(0).title == QStringLiteral("好"));
    }

    // ===== 缺 type / enum 非数组 → 拒该条；properties 非对象 → 拒节点 =====
    {
        ParseResult r = parseManifestContributes(fromJson(R"({
            "configuration": [
                {"title":"a","properties":{"plot.a":{"default":1}}},
                {"title":"b","properties":{"plot.b":{"type":"number","enum":"oops"}}},
                {"title":"c","properties":[]}
            ]
        })"),
                                                 QStringLiteral("bad.cfg"));
        CHECK(!r.ok);
        CHECK(hasIssueContaining(r, QStringLiteral("缺 type")));
        CHECK(hasIssueContaining(r, QStringLiteral("enum 必须是数组")));
        CHECK(hasIssueContaining(r, QStringLiteral("properties 缺失或非法")));
        CHECK(r.doc.configurations.isEmpty());
    }

    // ===== 点号键与命令 id 共用 seenIds（跨类型重复也拒）=====
    {
        ParseResult r = parseManifestContributes(fromJson(R"({
            "commands":[{"command":"plot.dup","title":"命令"}],
            "configuration":[{"title":"c","properties":{"plot.dup":{"type":"number"}}}]
        })"),
                                                 QStringLiteral("cross.cfg"));
        CHECK(!r.ok);
        CHECK(hasIssueContaining(r, QStringLiteral("重复")));
        CHECK(r.doc.configurations.isEmpty());
    }

    // ===== area:"central" 拒载 + 诊断（中央区只接受编辑器，防回归）=====
    {
        ParseResult r = parseManifestContributes(fromJson(R"({
            "viewsContainers": [
                {"id":"bad.central","title":"中央","area":"central"},
                {"id":"ok.side","title":"侧栏","area":"sidebar"}
            ]
        })"),
                                                 QStringLiteral("central.owner"));
        CHECK(!r.ok);
        CHECK(hasIssueContaining(r, QStringLiteral("中央区只接受编辑器")));
        CHECK(r.doc.viewContainers.size() == 1);
        CHECK(r.doc.viewContainers.at(0).id == QLatin1String("ok.side"));
        // 被拒条目不占坑：同 id 的合法条目可递补。
        ParseResult r2 = parseManifestContributes(fromJson(R"({
            "viewsContainers": [
                {"id":"dup.area","title":"坏","area":"central"},
                {"id":"dup.area","title":"好","area":"auxiliaryBar"}
            ]
        })"),
                                                  QStringLiteral("central.recoup"));
        CHECK(!r2.ok);
        CHECK(r2.doc.viewContainers.size() == 1);
        CHECK(r2.doc.viewContainers.at(0).area == QLatin1String("auxiliaryBar"));
    }

    // ===== 坏输入 1：重复 command id → 后到者跳过 + issue，不覆盖 =====
    {
        ParseResult r = parseManifestContributes(fromJson(R"({
            "commands": [{"command":"dup","title":"第一"},{"command":"dup","title":"第二"}]
        })"),
                                                 QStringLiteral("dup.owner"));
        CHECK(!r.ok);
        CHECK(hasIssueContaining(r, QStringLiteral("重复")));
        CHECK(r.doc.commands.size() == 1);
        CHECK(r.doc.commands.at(0).title == QStringLiteral("第一"));
    }

    // ===== 坏输入 2a：commands 非数组 → 整条拒收 =====
    {
        ParseResult r =
            parseManifestContributes(fromJson(R"({"commands": {"command":"oops"}})"), QStringLiteral("bad.owner"));
        CHECK(!r.ok);
        CHECK(hasIssueContaining(r, QStringLiteral("必须是数组")));
        CHECK(r.doc.commands.isEmpty());
    }

    // ===== 坏输入 2b：contributes 为空 → 整条拒收 =====
    {
        ParseResult r = parseManifestContributes(QJsonObject(), QStringLiteral("empty.owner"));
        CHECK(!r.ok);
        CHECK(hasIssueContaining(r, QStringLiteral("整条拒收")));
        CHECK(r.doc.isEmpty());
    }

    // ===== 坏输入 3：未知键 / 未知字段 → 跳过 + 诊断，其余照常 =====
    // editor/context 已是合法 place，改用 bogusPlace 触发"未支持"诊断。
    {
        ParseResult r = parseManifestContributes(fromJson(R"({
            "bogusTop": 1,
            "commands": [{"command":"ok.cmd","title":"正常","unknownField":"x"}],
            "menus": {
                "bogusPlace": [{"command":"later"}],
                "commandPalette": [{"command":"ok.cmd","bogus":9}]
            }
        })"),
                                                 QStringLiteral("mixed.owner"));
        CHECK(!r.ok);
        CHECK(hasIssueContaining(r, QStringLiteral("未知 contributes 键")));
        CHECK(hasIssueContaining(r, QStringLiteral("命令条目未知字段")));
        CHECK(hasIssueContaining(r, QStringLiteral("未支持的菜单 place")));
        CHECK(hasIssueContaining(r, QStringLiteral("菜单条目未知字段")));
        CHECK(r.doc.commands.size() == 1);
        CHECK(commandPaletteItems(r.doc).size() == 1);
    }

    // ===== 缺 id → 跳过该条 + issue =====
    {
        ParseResult r =
            parseManifestContributes(fromJson(R"({"commands":[{"title":"无 id"}]})"), QStringLiteral("noid.owner"));
        CHECK(!r.ok);
        CHECK(hasIssueContaining(r, QStringLiteral("缺 command")));
        CHECK(r.doc.commands.isEmpty());
    }

    // =====  畸形用例 1：place 非法 =====
    {
        ParseResult r = parseManifestContributes(fromJson(R"({"menus":{"mystery":[{"command":"x"}]}})"),
                                                 QStringLiteral("bad.place"));
        CHECK(!r.ok);
        CHECK(hasIssueContaining(r, QStringLiteral("未支持的菜单 place")));
        CHECK(r.doc.menuItems.isEmpty());
    }

    // =====  畸形用例 2：views 非数组 / 空 id =====
    {
        ParseResult r =
            parseManifestContributes(fromJson(R"({"views":[{"name":"无 id"}]})"), QStringLiteral("bad.view"));
        CHECK(!r.ok);
        CHECK(hasIssueContaining(r, QStringLiteral("缺 id")));
        CHECK(r.doc.views.isEmpty());
    }

    // =====  畸形用例 3：跨类型重复 id（容器 id == view id）→ 后到者跳过 =====
    {
        ParseResult r = parseManifestContributes(fromJson(R"({
            "viewsContainers":[{"id":"dup.id","title":"容器"}],
            "views":[{"id":"dup.id","name":"视图"}]
        })"),
                                                 QStringLiteral("cross.dup"));
        CHECK(!r.ok);
        CHECK(hasIssueContaining(r, QStringLiteral("重复 id")));
        // 全局 id 唯一：二者合计恰好保留 1 条（哪个先到取决于 QJsonObject key 序）。
        CHECK(r.doc.views.size() + r.doc.viewContainers.size() == 1);
    }

    // ===== languages（编辑器语言，对位 VSCode contributes.languages）基准字段全解析 =====
    {
        ParseResult r = parseManifestContributes(fromJson(R"({
            "languages": [
                {"id":"python","extensions":[".py"],"aliases":["Python"],"mimetypes":["text/x-python"]},
                {"id":"makefile","filenames":["Makefile"],"filenamePatterns":["*.mk"],
                 "configuration":"./makefile-language.json",
                 "icon":{"light":"./make-light.svg","dark":"./make-dark.svg"}}
            ]
        })"),
                                                 QStringLiteral("core.languages"));
        CHECK(r.ok);
        CHECK(r.issues.isEmpty());
        CHECK(r.doc.languages.size() == 2);
        CHECK(r.doc.languages.at(0).id == QLatin1String("python"));
        CHECK(r.doc.languages.at(0).extensions.size() == 1);
        CHECK(r.doc.languages.at(0).aliases.size() == 1);
        CHECK(r.doc.languages.at(0).mimetypes.size() == 1);
        CHECK(r.doc.languages.at(1).filenames.size() == 1);
        CHECK(r.doc.languages.at(1).filenamePatterns.size() == 1);
        CHECK(r.doc.languages.at(1).configuration == QLatin1String("./makefile-language.json"));
        CHECK(r.doc.languages.at(1).iconLight == QLatin1String("./make-light.svg"));
        CHECK(r.doc.languages.at(1).iconDark == QLatin1String("./make-dark.svg"));
    }

    // ===== languages 畸形：icon 缺 dark 整条拒收（对位基准 isValidLanguageExtensionPoint）=====
    {
        ParseResult r = parseManifestContributes(
            fromJson(R"({"languages":[{"id":"broken","extensions":[".b"],"icon":{"light":"./l.svg"}}]})"),
            QStringLiteral("bad.lang.icon"));
        CHECK(!r.ok);
        CHECK(r.doc.languages.isEmpty());
    }

    // ===== datatypes（数据格式声明层）正常解析 =====
    {
        ParseResult r = parseManifestContributes(fromJson(R"({
            "datatypes": [
                {"id":"ulog","extensions":[".ulg",".ulog"],"firstLine":"^ULog","aliases":["ULog"]},
                {"id":"mdf4","extensions":[".mf4"],"configuration":"./mdf4-datatype.json"}
            ]
        })"),
                                                 QStringLiteral("toolbox.formats"));
        CHECK(r.ok);
        CHECK(r.issues.isEmpty());
        CHECK(r.doc.languages.isEmpty()); // 数据格式不再落 languages
        CHECK(r.doc.datatypes.size() == 2);
        CHECK(r.doc.datatypes.at(0).id == QLatin1String("ulog"));
        CHECK(r.doc.datatypes.at(0).extensions.size() == 2);
        CHECK(r.doc.datatypes.at(0).firstLine == QLatin1String("^ULog"));
        CHECK(r.doc.datatypes.at(0).aliases.size() == 1);
        CHECK(r.doc.datatypes.at(1).configuration == QLatin1String("./mdf4-datatype.json"));
    }

    // ===== datatypes 畸形：非数组整条拒收 + languages 专属字段被拒 =====
    {
        ParseResult r = parseManifestContributes(fromJson(R"({"datatypes":{"id":"bad"}})"), QStringLiteral("bad.dt1"));
        CHECK(!r.ok);
        CHECK(hasIssueContaining(r, QStringLiteral("datatypes 必须是数组")));
        CHECK(r.doc.datatypes.isEmpty());

        // filenames 是 languages 专属字段：datatypes 里出现按未知字段告警并跳过该字段。
        ParseResult r2 = parseManifestContributes(
            fromJson(R"({"datatypes":[{"id":"csv","extensions":[".csv"],"filenames":["x"]}]})"),
            QStringLiteral("bad.dt2"));
        CHECK(r2.doc.datatypes.size() == 1);
        CHECK(r2.doc.datatypes.at(0).filenames.isEmpty());
        CHECK(hasIssueContaining(r2, QStringLiteral("数据格式条目未知字段")));
    }

    // ===== languages 畸形：非数组整条拒收 =====
    {
        ParseResult r = parseManifestContributes(fromJson(R"({"languages":{"id":"bad"}})"), QStringLiteral("bad.lang"));
        CHECK(!r.ok);
        CHECK(hasIssueContaining(r, QStringLiteral("languages 必须是数组")));
        CHECK(r.doc.languages.isEmpty());
    }

    // ===== languages 畸形：缺 id 拒该条 =====
    {
        ParseResult r =
            parseManifestContributes(fromJson(R"({"languages":[{"extensions":[".x"]}]})"), QStringLiteral("bad.lang2"));
        CHECK(!r.ok);
        CHECK(r.doc.languages.isEmpty());
    }

    // ===== DatatypesRegistry：contributes.datatypes 的消费端（谁解析这种字节）=====
    {
        ParseResult r = parseManifestContributes(fromJson(R"({
            "datatypes": [
                {"id":"ulog","extensions":[".ulg",".ulog"],"firstLine":"ULog"},
                {"id":"csv","extensions":[".csv"]}
            ]
        })"),
                                                 QStringLiteral("toolbox.formats"));
        DatatypesRegistry catalog;
        catalog.declare(r.doc);
        CHECK(catalog.formats().size() == 2);
        CHECK(catalog.formatForSuffix(QLatin1String("ulg")) == QLatin1String("ulog"));
        CHECK(catalog.formatForSuffix(QLatin1String(".CSV")) == QLatin1String("csv"));
        CHECK(catalog.formatForPath(QLatin1String("/data/flight.ULG")) == QLatin1String("ulog"));
        CHECK(catalog.formatForSuffix(QLatin1String(".bin")).isEmpty());
        CHECK(catalog.sniffFormat(QByteArray("ULog v2.0 payload")) == QLatin1String("ulog"));
        CHECK(catalog.sniffFormat(QByteArray("random bytes")) != QLatin1String("ulog"));
        CHECK(catalog.suffixes().size() == 3);
        const ILanguageContribution *e = catalog.entry(QLatin1String("ulog"));
        CHECK(e != nullptr);
        CHECK(e->provider == QLatin1String("toolbox.formats"));
        catalog.clear();
        CHECK(catalog.formats().isEmpty());
    }
}
