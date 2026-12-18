// 语言层——contributes.languages + files.associations，Scintilla 让出
// "后缀→语言"的所有权；编辑器归属则相反：产品里 Scintilla 是唯一的文本编辑器，
// minimal 的内置文本编辑器只在没有 Default 编辑器时兜底（裸壳装配）。
//
// 断言名即验收项名：
//   languages.pythonHasExtensions / language.byExtension / language.associationOverride /
//   scintilla.defaultEditor / textEditor.yieldsToDefaultEditor / textEditor.notCustomEditor
#include "workbench/contrib/files/browser/files.contribution.h"
#include "editor/common/services/languageService.h"
#include "platform/configuration/common/configurationService.h"
#include "workbench/common/views.h"
#include "workbench/contrib/files/browser/explorerFileContrib.h"
#include "workbench/services/editor/browser/editorResolverService.h"
#include "platform/extensions/common/extensions.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>
#include <QVariantMap>

#include "doctest_compat.h"

using namespace nextpilot::plotscope;

namespace {

workbench::IResourceEditorInput makeRef(const QString &resource)
{
    workbench::IResourceEditorInput ref;
    ref.resource = resource;
    ref.mime = QStringLiteral("text/plain");
    ref.label = resource;
    return ref;
}

// 只做"provider 在位"的占位实现：resolver 的裁决只看声明 + provider 是否存在，
// 不调用 provider 的方法，故空实现即可（对位基准 `editorInfo` 与工厂分离）。
class StubProvider final : public workbench::CustomTextEditorProvider
{
public:
    bool canOpen(const workbench::IResourceEditorInput &) const override { return true; }
    QWidget *createEditor(const workbench::IResourceEditorInput &, QWidget *) override { return nullptr; }
    std::shared_ptr<workbench::EditorInput> createInput(const workbench::IResourceEditorInput &) override
    {
        return nullptr;
    }
    QWidget *createView(const std::shared_ptr<workbench::EditorInput> &, const workbench::IResourceEditorInput &,
                        QWidget *) override
    {
        return nullptr;
    }
    bool save(const workbench::IResourceEditorInput &) override { return true; }
};

// 声明面入口：与 FilesContribution 的 ctor 共用同一份声明，不复刻字段。
workbench::IExtensionContributions scintillaContributes()
{
    workbench::IExtensionContributions doc;
    doc.owner = QStringLiteral("core.scintillaEditor");
    doc.customEditors.append(workbench::files::FilesContribution::editorDeclaration());
    return doc;
}

} // namespace

TEST_CASE("languages.pythonHasExtensions")
{
    // contributes.languages 解析：python 带 .py 后缀、别名与 mime，icon 双主题可缺省。
    const auto parsed = workbench::parseManifestContributes(
        QJsonDocument(QJsonObject{{QStringLiteral("languages"),
                                   QJsonArray{QJsonObject{
                                       {QStringLiteral("id"), QStringLiteral("python")},
                                       {QStringLiteral("extensions"), QJsonArray{QStringLiteral(".py")}},
                                       {QStringLiteral("aliases"), QJsonArray{QStringLiteral("Python")}},
                                       {QStringLiteral("mimetypes"), QJsonArray{QStringLiteral("text/x-python")}}}}}})
            .object(),
        QStringLiteral("core.languages"));
    REQUIRE(parsed.ok);
    REQUIRE(parsed.doc.languages.size() == 1);
    const workbench::ILanguageContribution &python = parsed.doc.languages.at(0);
    CHECK(python.id == QStringLiteral("python"));
    CHECK(python.extensions.contains(QStringLiteral(".py")));
    CHECK(python.aliases.contains(QStringLiteral("Python")));
    CHECK(python.mimetypes.contains(QStringLiteral("text/x-python")));
    // 语言不再承载数据格式：原始 contributes 只留 languages 一个键，不含数据格式条目
    // （格式归数据引擎，走 datatypes 扩展点）。
    CHECK(parsed.rawContributions.keys() == QStringList{QStringLiteral("languages")});
}

TEST_CASE("language.byExtension")
{
    // 语言判定三级的第一、二级：contributes.languages 的后缀/文件名命中。
    workbench::LanguageService languages;
    workbench::ILanguageContribution python;
    python.id = QStringLiteral("python");
    python.extensions = {QStringLiteral(".py")};
    languages.registerLanguage(python);
    workbench::ILanguageContribution lua;
    lua.id = QStringLiteral("lua");
    lua.extensions = {QStringLiteral(".lua")};
    lua.filenames = {QStringLiteral("init.lua")};
    languages.registerLanguage(lua);

    // 后缀命中，大小写不敏感（对位基准 getAssociationByPath 的 endsWith 语义）。
    CHECK(languages.guessLanguageIdByFilepathOrFirstLine(QStringLiteral("/work/a.py")) == QStringLiteral("python"));
    CHECK(languages.guessLanguageIdByFilepathOrFirstLine(QStringLiteral("/work/B.LUA")) == QStringLiteral("lua"));
    // filenames 精确匹配优先于后缀。
    CHECK(languages.guessLanguageIdByFilepathOrFirstLine(QStringLiteral("/etc/init.lua")) == QStringLiteral("lua"));
    // 全不中回落 plaintext（对位基准 _createAndGetLanguageIdentifier 的回落口径）。
    CHECK(languages.guessLanguageIdByFilepathOrFirstLine(QStringLiteral("/work/c.unknown")) ==
          QString::fromLatin1(workbench::kPlaintextLanguageId));
    // 未注册的 id 不算命中。
    CHECK_FALSE(languages.isRegisteredLanguageId(QStringLiteral("rust")));

    // 扩语言：VSCode 内置语言 id 的后缀/精确文件名判定，与 FilesContribution
    // 注册的数据同源（见该文件 reg(...) 调用）。
    const auto reg = [&languages](const QString &id, const QStringList &extensions, const QStringList &filenames = {}) {
        workbench::ILanguageContribution lang;
        lang.id = id;
        lang.extensions = extensions;
        lang.filenames = filenames;
        languages.registerLanguage(lang);
    };
    reg(QStringLiteral("cpp"), {QStringLiteral(".c"), QStringLiteral(".cpp"), QStringLiteral(".hpp")});
    reg(QStringLiteral("json"), {QStringLiteral(".json")});
    reg(QStringLiteral("yaml"), {QStringLiteral(".yaml"), QStringLiteral(".yml")});
    reg(QStringLiteral("markdown"), {QStringLiteral(".md")});
    reg(QStringLiteral("shellscript"), {QStringLiteral(".sh")});
    reg(QStringLiteral("cmake"), {}, {QStringLiteral("CMakeLists.txt")});
    reg(QStringLiteral("makefile"), {}, {QStringLiteral("Makefile")});
    CHECK(languages.guessLanguageIdByFilepathOrFirstLine(QStringLiteral("/p/main.cpp")) == QStringLiteral("cpp"));
    CHECK(languages.guessLanguageIdByFilepathOrFirstLine(QStringLiteral("/p/util.hpp")) == QStringLiteral("cpp"));
    CHECK(languages.guessLanguageIdByFilepathOrFirstLine(QStringLiteral("/p/data.JSON")) == QStringLiteral("json"));
    CHECK(languages.guessLanguageIdByFilepathOrFirstLine(QStringLiteral("/p/cfg.yml")) == QStringLiteral("yaml"));
    CHECK(languages.guessLanguageIdByFilepathOrFirstLine(QStringLiteral("/p/README.md")) == QStringLiteral("markdown"));
    CHECK(languages.guessLanguageIdByFilepathOrFirstLine(QStringLiteral("/p/run.sh")) == QStringLiteral("shellscript"));
    CHECK(languages.guessLanguageIdByFilepathOrFirstLine(QStringLiteral("/p/CMakeLists.txt")) ==
          QStringLiteral("cmake"));
    CHECK(languages.guessLanguageIdByFilepathOrFirstLine(QStringLiteral("/p/Makefile")) == QStringLiteral("makefile"));
}

TEST_CASE("language.associationOverride")
{
    // 第三级之上的用户覆盖：files.associations 的显式映射优先于 contributes.languages。
    configuration::ConfigurationService settings; // 内存存储，测试不落盘
    workbench::settings::ConfigurationService configuration(settings);
    workbench::LanguageService languages(&configuration);

    workbench::ILanguageContribution python;
    python.id = QStringLiteral("python");
    python.extensions = {QStringLiteral(".py")};
    languages.registerLanguage(python);
    workbench::ILanguageContribution lua;
    lua.id = QStringLiteral("lua");
    lua.extensions = {QStringLiteral(".lua")};
    languages.registerLanguage(lua);

    CHECK(languages.guessLanguageIdByFilepathOrFirstLine(QStringLiteral("/work/b.lua")) == QStringLiteral("lua"));

    // 用户把 *.lua 显式改成 python：第一级命中，压过后缀声明。
    settings.setValue(QStringLiteral("files.associations"),
                      QVariantMap{{QStringLiteral("*.lua"), QStringLiteral("python")}});
    languages.updateMime();
    CHECK(languages.guessLanguageIdByFilepathOrFirstLine(QStringLiteral("/work/b.lua")) == QStringLiteral("python"));

    // 含路径分隔符的 pattern 匹配完整路径，否则只匹配文件名（对位基准 globMatchesResource）。
    settings.setValue(QStringLiteral("files.associations"),
                      QVariantMap{{QStringLiteral("*/special/*.lua"), QStringLiteral("python")}});
    languages.updateMime();
    CHECK(languages.guessLanguageIdByFilepathOrFirstLine(QStringLiteral("/special/b.lua")) == QStringLiteral("python"));
    CHECK(languages.guessLanguageIdByFilepathOrFirstLine(QStringLiteral("/work/b.lua")) == QStringLiteral("lua"));
}

TEST_CASE("language.byFirstLine")
{
    // 第四级判定（对位基准 `getAssociationByFirstline`）：路径关联全不中时按首行内容嗅探。
    workbench::LanguageService languages;
    workbench::ILanguageContribution lua;
    lua.id = QStringLiteral("lua");
    lua.extensions = {QStringLiteral(".lua")};
    lua.firstLine = QStringLiteral("^#!.*\\blua\\b");
    languages.registerLanguage(lua);
    workbench::ILanguageContribution python;
    python.id = QStringLiteral("python");
    python.extensions = {QStringLiteral(".py")};
    python.firstLine = QStringLiteral("^#!.*\\bpython\\b");
    languages.registerLanguage(python);

    // 无后缀文件的脚本：靠首行 shebang 判出语言。
    CHECK(languages.guessLanguageIdByFilepathOrFirstLine(QStringLiteral("/work/run"),
                                                         QStringLiteral("#!/usr/bin/lua")) == QStringLiteral("lua"));
    CHECK(languages.guessLanguageIdByFilepathOrFirstLine(
              QStringLiteral("/work/run"), QStringLiteral("#!/usr/bin/env python")) == QStringLiteral("python"));
    // 首行不匹配 / 无首行 → 仍回落 plaintext。
    CHECK(languages.guessLanguageIdByFilepathOrFirstLine(QStringLiteral("/work/run"), QStringLiteral("echo hi")) ==
          QString::fromLatin1(workbench::kPlaintextLanguageId));
    CHECK(languages.guessLanguageIdByFilepathOrFirstLine(QStringLiteral("/work/run")) ==
          QString::fromLatin1(workbench::kPlaintextLanguageId));
    // 路径关联优先于首行嗅探：.lua 后缀命中后不再看首行。
    CHECK(languages.guessLanguageIdByFilepathOrFirstLine(
              QStringLiteral("/work/a.lua"), QStringLiteral("#!/usr/bin/env python3")) == QStringLiteral("lua"));
    // 坏正则不抛、直接跳过（对位基准 try/catch）。
    workbench::ILanguageContribution broken;
    broken.id = QStringLiteral("broken");
    broken.firstLine = QStringLiteral("([");
    languages.registerLanguage(broken);
    CHECK(languages.guessLanguageIdByFilepathOrFirstLine(QStringLiteral("/work/run"), QStringLiteral("whatever")) ==
          QString::fromLatin1(workbench::kPlaintextLanguageId));
}

TEST_CASE("scintilla.defaultEditor")
{
    // Scintilla 是全部本地文件的默认编辑器（default）；内置文本编辑器已退役，不再有 builtin 兜底。
    // 后缀→语言的所有权归 ILanguageService，不写在编辑器 selector 里。
    workbench::EditorResolverService resolver;
    StubProvider scintillaProvider;

    const auto scintillaHandle =
        resolver.registerEditor(workbench::files::FilesContribution::editorDeclaration(), &scintillaProvider);
    REQUIRE(scintillaHandle != nullptr);

    // 声明面：默认编辑器以 glob '*' + id='default' 注册（对位基准 test.ts:1563），优先级 default。
    // 哪种后缀配哪种语言不写在 selector 里，归 ILanguageService。
    const QList<workbench::IWebviewEditor> declared = resolver.customEditorsOf(QStringLiteral("core.scintillaEditor"));
    REQUIRE(declared.size() == 1);
    CHECK(declared.at(0).viewType == QStringLiteral("default"));
    CHECK(declared.at(0).priority == QStringLiteral("default"));
    REQUIRE(declared.at(0).selector.size() == 1);
    CHECK(declared.at(0).selector.at(0).filenamePattern == QStringLiteral("*"));
    CHECK(declared.at(0).selector.at(0).scheme.isEmpty());

    // .py 默认落到默认编辑器。
    const workbench::IResourceEditorInput pyRef = makeRef(QStringLiteral("/work/a.py"));
    CHECK(resolver.resolveEditor(pyRef) == QStringLiteral("default"));

    // 候选列表：默认编辑器本体在列（基准 Open With 候选含 default 并置顶）。
    const QList<workbench::IWebviewEditor> candidates = resolver.getEditors(pyRef);
    REQUIRE(candidates.size() == 1);
    CHECK(candidates.at(0).viewType == QStringLiteral("default"));
    CHECK(candidates.at(0).priority == QStringLiteral("default"));

    // 所有本地文件都走默认编辑器：.txt 也不例外（语言未注册时按纯文本显示）。
    CHECK(resolver.resolveEditor(makeRef(QStringLiteral("/work/readme.txt"))) == QStringLiteral("default"));
    // 排除 scheme 不走默认编辑器（settings: 归设置页，对位基准 globMatchesResource:484-489）。
    CHECK(resolver.resolveEditor(makeRef(QStringLiteral("settings:"))) != QStringLiteral("default"));

    // forceOpenAs：Reopen Editor With… 指定默认编辑器时走同一条解析结果。
    CHECK(resolver.resolveEditor(pyRef, QStringLiteral("default")) == QStringLiteral("default"));
}

TEST_CASE("textEditor.singleFileEditor")
{
    // 内置文本编辑器退役后只有一个 file 编辑器：`Reopen Editor With…` 不再出现第二个"文本编辑器"。
    workbench::EditorResolverService resolver;
    StubProvider scintillaProvider;
    REQUIRE(resolver.registerEditor(workbench::files::FilesContribution::editorDeclaration(), &scintillaProvider) !=
            nullptr);

    // 让位后本地文件的候选列表只剩默认编辑器一条。
    const QList<workbench::IWebviewEditor> candidates =
        resolver.getEditors(makeRef(QStringLiteral("/work/readme.txt")));
    REQUIRE(candidates.size() == 1);
    CHECK(candidates.at(0).viewType == QStringLiteral("default"));
}

TEST_CASE("language.vscodeAlignment")
{
    // 1:1 对齐 VSCode 1.148.0 `languagesAssociations.ts` 三处语义：
    //   ① 同级打平取后声明者（getAssociationByPath / getAssociationByFirstline 倒序遍历）；
    //   ② firstLine 扫全部注册关联；
    //   ③ glob '**' 可跨路径段、单 '*' 不跨（glob.parse）。
    workbench::LanguageService languages;

    // ① 后缀平局：两条语言都声明 .foo，后注册者胜（基准 issue 20074 "last wins"）。
    workbench::ILanguageContribution fooFirst;
    fooFirst.id = QStringLiteral("foo-first");
    fooFirst.extensions = {QStringLiteral(".foo")};
    languages.registerLanguage(fooFirst);
    workbench::ILanguageContribution fooSecond;
    fooSecond.id = QStringLiteral("foo-second");
    fooSecond.extensions = {QStringLiteral(".foo")};
    languages.registerLanguage(fooSecond);
    CHECK(languages.guessLanguageIdByFilepathOrFirstLine(QStringLiteral("/work/a.foo")) ==
          QStringLiteral("foo-second"));

    // ① filename 精确匹配大小写不敏感，且平局取后声明者。
    workbench::ILanguageContribution mkFirst;
    mkFirst.id = QStringLiteral("mk-first");
    mkFirst.filenames = {QStringLiteral("Makefile")};
    languages.registerLanguage(mkFirst);
    workbench::ILanguageContribution mkSecond;
    mkSecond.id = QStringLiteral("mk-second");
    mkSecond.filenames = {QStringLiteral("makefile")};
    languages.registerLanguage(mkSecond);
    CHECK(languages.guessLanguageIdByFilepathOrFirstLine(QStringLiteral("/work/MAKEFILE")) ==
          QStringLiteral("mk-second"));

    // ③ glob '**' 跨路径段：pattern 含分隔符时按完整 path 匹配。
    workbench::ILanguageContribution lua;
    lua.id = QStringLiteral("lua-deep");
    lua.filenamePatterns = {QStringLiteral("src/**/*.lua")};
    languages.registerLanguage(lua);
    CHECK(languages.guessLanguageIdByFilepathOrFirstLine(QStringLiteral("src/a/b/x.lua")) ==
          QStringLiteral("lua-deep"));
    CHECK(languages.guessLanguageIdByFilepathOrFirstLine(QStringLiteral("src/x.lua")) == QStringLiteral("lua-deep"));
    // 单 '*' 不跨分隔符：pkg/*.lua 不应命中 pkg/a/b.lua。
    workbench::ILanguageContribution flat;
    flat.id = QStringLiteral("lua-flat");
    flat.filenamePatterns = {QStringLiteral("pkg/*.lua")};
    languages.registerLanguage(flat);
    CHECK(languages.guessLanguageIdByFilepathOrFirstLine(QStringLiteral("pkg/a.lua")) == QStringLiteral("lua-flat"));
    CHECK(languages.guessLanguageIdByFilepathOrFirstLine(QStringLiteral("pkg/a/b.lua")) != QStringLiteral("lua-flat"));
}

TEST_CASE("textEditor.notCustomEditor")
{
    // 内置文本编辑器不再出现在 contributes.customEditors 声明面里（它是 Workbench 内置编辑器，
    // 对位基准 TextFileEditor）；声明面只剩 views/容器。
    const workbench::IExtensionContributions doc = workbench::files::fileExplorerContributes();
    CHECK(doc.customEditors.isEmpty());
    CHECK_FALSE(doc.views.isEmpty());

    // 唯一的内置编辑器声明即默认编辑器：id=default、selector='*'、priority=default。
    const workbench::IExtensionContributions scintilla = scintillaContributes();
    REQUIRE(scintilla.customEditors.size() == 1);
    CHECK(scintilla.customEditors.at(0).viewType == QStringLiteral("default"));
    CHECK(scintilla.customEditors.at(0).priority == QStringLiteral("default"));
}

// ---------------------------------------------------------------------------
// 默认编辑器归位 'default' + 五档优先级 1:1 对位 VSCode 1.148.0。
// ---------------------------------------------------------------------------

TEST_CASE("editorPriority.rankVscodeAlignment")
{
    // 五档 rank 逐项断言，数值逐字对齐 priorityToRank（editorResolverService.ts:465-481）。
    using workbench::editorPriorityToRank;
    using workbench::RegisteredEditorPriority;
    CHECK(editorPriorityToRank(RegisteredEditorPriority::Exclusive) == 5);
    CHECK(editorPriorityToRank(RegisteredEditorPriority::Default) == 4);
    CHECK(editorPriorityToRank(RegisteredEditorPriority::Builtin) == 3);
    CHECK(editorPriorityToRank(RegisteredEditorPriority::Option) == 1);
    CHECK(editorPriorityToRank(RegisteredEditorPriority::Explicit) == 0);
}

namespace {
// 构造一条合成编辑器声明并挂占位 provider（不携带 default 特殊语义）。
void declareAndRegister(workbench::EditorResolverService &resolver, const QString &viewType, const QString &glob,
                        workbench::RegisteredEditorPriority priority, StubProvider &provider,
                        const QString &owner = QStringLiteral("test.ext"))
{
    workbench::IExtensionContributions doc;
    doc.owner = owner;
    workbench::IWebviewEditor e;
    e.viewType = viewType;
    e.owner = owner;
    e.priority = workbench::editorPriorityToString(priority);
    workbench::ContributedEditorSelector sel;
    sel.filenamePattern = glob;
    e.selector.append(sel);
    doc.customEditors.append(e);
    REQUIRE(resolver.validate(doc, owner));
    resolver.declare(doc, owner);
    REQUIRE(resolver.registerEditor(viewType, &provider, owner) != nullptr);
}
} // namespace

TEST_CASE("editorResolver.specificityOrderIndependent")
{
    // 同档两条 selector（*.csv 与 *），具体者胜；注册顺序对调结论不变（与注册顺序无关）。
    const workbench::IResourceEditorInput ref = makeRef(QStringLiteral("/work/data.csv"));
    {
        workbench::EditorResolverService resolver;
        StubProvider generic, specific;
        declareAndRegister(resolver, QStringLiteral("editor.generic"), QStringLiteral("*"),
                           workbench::RegisteredEditorPriority::Default, generic);
        declareAndRegister(resolver, QStringLiteral("editor.csv"), QStringLiteral("*.csv"),
                           workbench::RegisteredEditorPriority::Default, specific);
        CHECK(resolver.resolveEditor(ref) == QStringLiteral("editor.csv"));
    }
    {
        workbench::EditorResolverService resolver;
        StubProvider specific, generic; // 对调注册顺序
        declareAndRegister(resolver, QStringLiteral("editor.csv"), QStringLiteral("*.csv"),
                           workbench::RegisteredEditorPriority::Default, specific);
        declareAndRegister(resolver, QStringLiteral("editor.generic"), QStringLiteral("*"),
                           workbench::RegisteredEditorPriority::Default, generic);
        CHECK(resolver.resolveEditor(ref) == QStringLiteral("editor.csv"));
    }
}

TEST_CASE("editorResolver.exclusiveShortCircuit")
{
    // exclusive 命中 → getEditors 候选为空，默认裁决直接取它（不再看 default 档）。
    workbench::EditorResolverService resolver;
    StubProvider exclusive, normal;
    declareAndRegister(resolver, QStringLiteral("editor.exclusive"), QStringLiteral("*.bin"),
                       workbench::RegisteredEditorPriority::Exclusive, exclusive);
    declareAndRegister(resolver, QStringLiteral("editor.normal"), QStringLiteral("*.bin"),
                       workbench::RegisteredEditorPriority::Default, normal);
    const workbench::IResourceEditorInput ref = makeRef(QStringLiteral("/work/blob.bin"));
    CHECK(resolver.getEditors(ref).isEmpty());
    CHECK(resolver.resolveEditor(ref) == QStringLiteral("editor.exclusive"));
}

TEST_CASE("editorResolver.explicitNeedsAssociationOrForce")
{
    // explicit 无关联 → 默认裁决不接管；有 editorAssociations 命中 → 接管；forceOpenAs → 接管。
    configuration::ConfigurationService settings;
    workbench::settings::ConfigurationService configuration(settings);
    workbench::EditorResolverService resolver;
    resolver.setConfigurationService(&configuration);
    StubProvider explicitProvider, fallback;
    declareAndRegister(resolver, QStringLiteral("editor.explicit"), QStringLiteral("*.foo"),
                       workbench::RegisteredEditorPriority::Explicit, explicitProvider);
    declareAndRegister(resolver, QStringLiteral("editor.fallback"), QStringLiteral("*.foo"),
                       workbench::RegisteredEditorPriority::Builtin, fallback);
    const workbench::IResourceEditorInput ref = makeRef(QStringLiteral("/work/a.foo"));
    // 无关联：explicit(rank 0) 不进默认裁决，builtin 接管。
    CHECK(resolver.resolveEditor(ref) == QStringLiteral("editor.fallback"));
    // 显式强开：explicit 生效。
    CHECK(resolver.resolveEditor(ref, QStringLiteral("editor.explicit")) == QStringLiteral("editor.explicit"));

    // 用户关联命中 explicit：接管（对位基准 association 命中即生效）。
    settings.setValue(QStringLiteral("workbench.editorAssociations"),
                      QVariantMap{{QStringLiteral("*.foo"), QStringLiteral("editor.explicit")}});
    CHECK(resolver.resolveEditor(ref) == QStringLiteral("editor.explicit"));
}

TEST_CASE("editorResolver.defaultAssociationMigration")
{
    // 默认编辑器归位：关联写 "default" 返回默认编辑器本体；旧 id editor.scintilla 读时迁移到 default。
    configuration::ConfigurationService settings;
    workbench::settings::ConfigurationService configuration(settings);
    workbench::EditorResolverService resolver;
    resolver.setConfigurationService(&configuration);
    StubProvider defaultProvider;
    REQUIRE(resolver.registerEditor(workbench::files::FilesContribution::editorDeclaration(), &defaultProvider) !=
            nullptr);
    const workbench::IResourceEditorInput ref = makeRef(QStringLiteral("/work/a.py"));

    settings.setValue(QStringLiteral("workbench.editorAssociations"),
                      QVariantMap{{QStringLiteral("*.py"), QStringLiteral("default")}});
    CHECK(resolver.resolveEditor(ref) == QStringLiteral("default"));

    settings.setValue(QStringLiteral("workbench.editorAssociations"),
                      QVariantMap{{QStringLiteral("*.py"), QStringLiteral("editor.scintilla")}});
    CHECK(resolver.resolveEditor(ref) == QStringLiteral("default"));
    // 迁移不写回用户配置：原值仍是旧 id。
    CHECK(resolver.editorAssociationFor(ref) == QStringLiteral("default")); // 读回已归一
}

// ---------- w52：canSupportResource + conflictingDefault（一比一 VSCode 1.148.0）----------
namespace {
// 带 canSupportResource 的声明 + provider 注册（对位 registerEditor(editorInfo, options, factory)）。
void declareWithSupport(workbench::EditorResolverService &resolver, const QString &viewType, const QString &glob,
                        workbench::RegisteredEditorPriority priority, StubProvider &provider,
                        std::function<bool(const workbench::IResourceEditorInput &)> canSupport,
                        const QString &owner = QStringLiteral("test.ext"))
{
    workbench::IWebviewEditor e;
    e.viewType = viewType;
    e.displayName = viewType;
    e.owner = owner;
    e.priority = workbench::editorPriorityToString(priority);
    workbench::ContributedEditorSelector sel;
    sel.filenamePattern = glob;
    e.selector.append(sel);
    e.canSupportResource = std::move(canSupport);
    workbench::IExtensionContributions doc;
    doc.owner = owner;
    doc.customEditors.append(e);
    REQUIRE(resolver.validate(doc, owner));
    resolver.declare(doc, owner);
    REQUIRE(resolver.registerEditor(viewType, &provider, owner) != nullptr);
}
} // namespace

TEST_CASE("editorResolver.canSupportResourceFiltersCandidates")
{
    // 基准 findMatchingEditors:676 / getDefaultEditorSelection:777,786 / findEditor:806：
    // canSupportResource 返回 false 的编辑器不得进入候选、默认裁决与显式强开。
    workbench::EditorResolverService resolver;
    StubProvider good, bad;
    declareWithSupport(
        resolver, QStringLiteral("editor.good"), QStringLiteral("*.py"), workbench::RegisteredEditorPriority::Default,
        good, [](const workbench::IResourceEditorInput &r) { return r.resource.endsWith(QStringLiteral(".py")); });
    declareWithSupport(resolver, QStringLiteral("editor.bad"), QStringLiteral("*"),
                       workbench::RegisteredEditorPriority::Default, bad,
                       [](const workbench::IResourceEditorInput &) { return false; });

    const workbench::IResourceEditorInput py = makeRef(QStringLiteral("/work/a.py"));
    const workbench::IResourceEditorInput txt = makeRef(QStringLiteral("/work/a.txt"));

    // 默认裁决：.py 只有 good 放行 → 选 good；.txt good 不放行、bad 也不放行 → 空。
    CHECK(resolver.resolveEditor(py) == QStringLiteral("editor.good"));
    CHECK(resolver.resolveEditor(txt).isEmpty());
    // 候选列表：.py 只见 good（bad 被 canSupportResource 过滤）。
    const auto picks = resolver.getEditors(py);
    REQUIRE(picks.size() == 1);
    CHECK(picks.at(0).viewType == QStringLiteral("editor.good"));
    // 显式强开 bad：canSupportResource 不放行 → 拒绝（基准 findEditor:806）。
    CHECK(resolver.resolveEditor(py, QStringLiteral("editor.bad")).isEmpty());
}

TEST_CASE("editorResolver.conflictingDefaultRequiresMultipleCandidates")
{
    // 基准 :787-789：无用户关联 + 可用默认候选 >1 → conflictingDefault=true。
    {
        workbench::EditorResolverService resolver;
        StubProvider a, b;
        declareAndRegister(resolver, QStringLiteral("editor.a"), QStringLiteral("*.py"),
                           workbench::RegisteredEditorPriority::Default, a);
        declareAndRegister(resolver, QStringLiteral("editor.b"), QStringLiteral("*.py"),
                           workbench::RegisteredEditorPriority::Default, b);
        CHECK(resolver.hasConflictingDefault(makeRef(QStringLiteral("/work/a.py"))));
    }
    {
        // canSupportResource 把候选收敛到 1 个 → 不冲突。
        workbench::EditorResolverService resolver;
        StubProvider good, bad;
        declareWithSupport(resolver, QStringLiteral("editor.good"), QStringLiteral("*.py"),
                           workbench::RegisteredEditorPriority::Default, good,
                           [](const workbench::IResourceEditorInput &) { return true; });
        declareWithSupport(resolver, QStringLiteral("editor.bad"), QStringLiteral("*.py"),
                           workbench::RegisteredEditorPriority::Default, bad,
                           [](const workbench::IResourceEditorInput &) { return false; });
        CHECK_FALSE(resolver.hasConflictingDefault(makeRef(QStringLiteral("/work/a.py"))));
    }
    {
        // 用户已设关联 → 不冲突（基准 :787 associationsFromSetting.length === 0）。
        configuration::ConfigurationService settings;
        workbench::settings::ConfigurationService configuration(settings);
        workbench::EditorResolverService resolver;
        resolver.setConfigurationService(&configuration);
        StubProvider a, b;
        declareAndRegister(resolver, QStringLiteral("editor.a"), QStringLiteral("*.py"),
                           workbench::RegisteredEditorPriority::Default, a);
        declareAndRegister(resolver, QStringLiteral("editor.b"), QStringLiteral("*.py"),
                           workbench::RegisteredEditorPriority::Default, b);
        settings.setValue(QStringLiteral("workbench.editorAssociations"),
                          QVariantMap{{QStringLiteral("*.py"), QStringLiteral("editor.a")}});
        CHECK_FALSE(resolver.hasConflictingDefault(makeRef(QStringLiteral("/work/a.py"))));
    }
}

TEST_CASE("editorResolver.noBuiltinFallbackForDefault")
{
    // 纯一比一：association=="default" 但无 id=default 编辑器 → 返回空，不再回落 Builtin。
    configuration::ConfigurationService settings;
    workbench::settings::ConfigurationService configuration(settings);
    workbench::EditorResolverService resolver;
    resolver.setConfigurationService(&configuration);
    StubProvider builtin;
    declareAndRegister(resolver, QStringLiteral("editor.builtin"), QStringLiteral("*.py"),
                       workbench::RegisteredEditorPriority::Builtin, builtin);
    settings.setValue(QStringLiteral("workbench.editorAssociations"),
                      QVariantMap{{QStringLiteral("*.py"), QStringLiteral("default")}});
    const workbench::IResourceEditorInput ref = makeRef(QStringLiteral("/work/a.py"));
    CHECK(resolver.resolveEditor(ref).isEmpty());
}
