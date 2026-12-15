// A0-M6d 回归：WorkbenchThemeService 实现 IThemeService，主题状态与取色走实例；
// 全局 QSS 不再生成 SARibbon/ADS 选择器。

#include "workbenchThemeService.h"
#include "workbench/services/themes/common/themeExtensionPoints.h"
#include "platform/theme/common/themeService.h"
#include "platform/theme/common/colorUtils.h"
#include "platform/configuration/common/configuration.h"
#include "platform/configuration/common/configurationService.h"
#include "editor/common/services/languageService.h"                               // 文件图标 languageIds 兜底层测试
#include "workbench/services/extensions/common/extensionContributions.h" // DatatypesRegistry datatype 兜底层测试

#include <QApplication>
#include <QColor>
#include <QString>

#include <cstdio>

#include "doctest_compat.h"

TEST_CASE("test theme service")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication app(_argc, _argv);

    nextpilot::plotscope::configuration::ConfigurationService settings;
    nextpilot::plotscope::workbench::WorkbenchThemeService theme(settings);

    // 默认 light（产品决策：绘图为主，浅色底利于辨识；偏离 VSCode Dark Modern，见 §16 A4）；
    // id 是 string；接口取到的就是实例本身。
    check(theme.currentTheme() == QStringLiteral("light"), "default theme id is light");
    nextpilot::plotscope::workbench::IThemeService *service = &theme;
    check(service->currentTheme() == QStringLiteral("light"), "IThemeService currentTheme");

    int changes = 0;
    QString lastId;
    auto connection = theme.onDidChangeTheme([&](const QString &id) {
        ++changes;
        lastId = id;
    });
    // 默认已是 light，切到 dark 才能产生一次真实变更事件。
    theme.setTheme(QStringLiteral("dark"));
    check(theme.currentTheme() == QStringLiteral("dark"), "setTheme dark");
    check(changes == 1 && lastId == QStringLiteral("dark"), "onDidChangeTheme id");

    // ColorId 对位基准 colors/*.ts（registerColor 注册，IColorTheme.getColor 解析）。
    for (const char *token : {"editor.background", "dropdown.background", "tree.indentGuidesStroke", "focusBorder",
                              "button.foreground", "foreground", "descriptionForeground", "disabledForeground"})
    {
        const QColor color = service->color(QString::fromLatin1(token));
        check(color.isValid() && color != QColor(QStringLiteral("#FF00FF")), "builtin token color valid");
    }

    // 主题服务不再产出第三方选择器：Ribbon/ADS 选择器归绑定器。
    const QString qss = theme.styleSheet();
    check(!qss.contains(QStringLiteral("SARibbonBar")), "theme qss has no SARibbonBar selector");
    check(!qss.contains(QStringLiteral("ads--")), "theme qss has no ADS selector");

    // ---- 基准色表机制断言（ColorRegistry + IColorTheme.getColor）----
    namespace themeApi = nextpilot::plotscope::theme;
    themeApi::ensureBuiltinColors(); // 幂等

    // registerColor 注册 + resolveDefaultColor 按 theme.type 解析（对位 colorUtils.ts:220）。
    themeApi::ColorDefaults custom;
    custom.light = themeApi::ColorValue{QColor(QStringLiteral("#010203"))};
    custom.dark = themeApi::ColorValue{QColor(QStringLiteral("#040506"))};
    themeApi::registerColor("test.custom", custom, "test only");
    const auto lightDefault = themeApi::resolveDefaultColorForScheme(themeApi::ColorScheme::LIGHT, "test.custom");
    const auto darkDefault = themeApi::resolveDefaultColorForScheme(themeApi::ColorScheme::DARK, "test.custom");
    check(lightDefault.has_value() && *lightDefault == QColor(QStringLiteral("#010203")), "resolveDefaultColor light");
    check(darkDefault.has_value() && *darkDefault == QColor(QStringLiteral("#040506")), "resolveDefaultColor dark");

    // 基准真实 ColorId 已注册（1:1 对位 colors/*.ts）。
    check(themeApi::resolveDefaultColorForScheme(themeApi::ColorScheme::DARK, "foreground").has_value(),
          "baseline foreground registered");
    check(themeApi::resolveDefaultColorForScheme(themeApi::ColorScheme::DARK, "editor.background").has_value(),
          "baseline editor.background registered");

    // IColorTheme.getColor：useDefault=false 在未覆盖时返回空（对位 themeService.ts:55）。
    check(!theme.getColor("foreground", false).has_value(), "getColor useDefault=false no override");
    check(theme.getColor("foreground", true).has_value(), "getColor useDefault=true fallback");
    check(!theme.defines("foreground"), "defines false for registry default");

    // 未知 token 哨兵（本仓诊断契约：洋红，一眼可见）。
    check(theme.color(QStringLiteral("no_such_token")) == QColor(QStringLiteral("#FF00FF")),
          "unknown token magenta sentinel");

    QObject::disconnect(connection);
    theme.setTheme(QStringLiteral("light"));
    check(theme.currentTheme() == QStringLiteral("light"), "setTheme light");

    // --- 主题深度项：colorCustomizations 覆盖链（对位 workbench.colorCustomizations）---
    using namespace nextpilot::plotscope::workbench;
    const QString token = QStringLiteral("editor.background");
    const QColor before = theme.color(token);
    IColorCustomizations customizations;
    customizations.insert(token, QStringLiteral("#123456"));
    theme.setColorCustomizations(customizations);
    check(theme.color(token) == QColor(QStringLiteral("#123456")), "colorCustomizations overrides token");
    check(theme.defines(token), "defines true for customized token");
    check(theme.colorCustomizations().value(token) == QStringLiteral("#123456"), "colorCustomizations readback");
    // 清除覆盖后回落原默认色。
    theme.setColorCustomizations(IColorCustomizations{});
    check(theme.color(token) == before, "colorCustomizations cleared falls back to default");

    // --- 主题包注册表（对位 IThemeExtensionPoint + ThemeExtensionRegistry）---
    auto &registry = ThemeExtensionRegistry::instance();
    const QString themeId = QStringLiteral("test.theme.deep");
    registry.deregisterTheme(themeId); // 清残留（进程级单例）
    int registered = 0;
    auto regSub = registry.onDidRegisterTheme()([&](const QString &) { ++registered; });
    IThemeExtensionPoint point;
    point.id = themeId;
    point.label = QStringLiteral("Deep Test");
    point.path = QStringLiteral("themes/deep.json");
    point.uiTheme = nextpilot::plotscope::theme::ThemeTypeSelector::VS_DARK;
    registry.registerTheme(point);
    check(registered == 1, "ThemeExtensionRegistry onDidRegisterTheme");
    check(registry.getThemes().size() >= 1, "ThemeExtensionRegistry getThemes");
    check(registry.getTheme(themeId).has_value(), "ThemeExtensionRegistry getTheme");
    check(registry.getTheme(themeId)->path == QStringLiteral("themes/deep.json"), "theme extension path");
    // 先到者为准：重复注册不覆盖、不发事件。
    IThemeExtensionPoint dup = point;
    dup.path = QStringLiteral("other.json");
    registry.registerTheme(dup);
    check(registered == 1, "duplicate theme register no event");
    check(registry.getTheme(themeId)->path == QStringLiteral("themes/deep.json"), "first registration wins");
    int deregistered = 0;
    auto deregSub = registry.onDidDeregisterTheme()([&](const QString &) { ++deregistered; });
    registry.deregisterTheme(themeId);
    check(deregistered == 1, "ThemeExtensionRegistry onDidDeregisterTheme");
    check(!registry.getTheme(themeId).has_value(), "theme deregistered");
    regSub->dispose();
    deregSub->dispose();

    // --- icon theme 契约结构（对位 IFileIconTheme / IProductIconTheme）---
    IFileIconTheme fileIcons;
    fileIcons.id = QStringLiteral("file-icons.test");
    fileIcons.hasFileIcons = true;
    fileIcons.hasFolderIcons = true;
    check(fileIcons.hasFileIcons && fileIcons.hasFolderIcons, "IFileIconTheme fields");
    IProductIconTheme productIcons;
    productIcons.id = QStringLiteral("product-icons.test");
    check(productIcons.id == QStringLiteral("product-icons.test"), "IProductIconTheme id");

    // --- 文件类型图标：对位 getIconClasses + Seti 官方三张关联表（vs-seti-icon-theme.json）---
    // 层级与基准 fileIconThemeData 的 CSS 级联等价：
    //   fileNames（basename 精确）> fileExtensions（全后缀组合，官方键序内后命中者优先）
    //   > languageIds（detectLanguageId：model 特定语言优先 → 路径推断；
    //     主题 languageIds 覆盖层优先于 contributes.languages[].icon 兜底）。

    // 无语言服务（headless）：只有 fileNames/fileExtensions 层，与基准无 languageService 一致。
    check(WorkbenchThemeService::fileIconIdFor("README.md") == QStringLiteral("info"), "fileNames readme.md -> info");
    check(WorkbenchThemeService::fileIconIdFor("header.h") == QStringLiteral("c"),
          "fileExtensions h -> c（官方 _c_1 同字形归一）");
    check(WorkbenchThemeService::fileIconIdFor("foo.hpp") == QStringLiteral("cpp"),
          "fileExtensions hpp -> cpp（官方 _cpp_1）");
    check(WorkbenchThemeService::fileIconIdFor("/a/b/pkg.eslintrc.js") == QStringLiteral("eslint"),
          "多段后缀 eslintrc.js + 取 basename（键==真后缀组合，键序内后命中者优先）");
    check(WorkbenchThemeService::fileIconIdFor("x.stylelintrc.yml") == QStringLiteral("stylelint"),
          "多段后缀 stylelintrc.yml 覆盖单段（复合选择器：键==真后缀才命中）");
    check(WorkbenchThemeService::fileIconIdFor("app.js.map") == QStringLiteral("javascript"),
          "多段后缀 js.map 命中 app.js.map（键==真后缀，js.map 文件本身组合只有 map 不命中）");
    check(WorkbenchThemeService::fileIconIdFor("cfg.yml") == QStringLiteral("default"),
          "yml 单段非官方键，无语言服务时走语言层落 default");
    check(WorkbenchThemeService::fileIconIdFor("app.spec.ts") == QStringLiteral("typescript"),
          "多段后缀 spec.ts（官方 _typescript_1 同字形归一）");
    check(WorkbenchThemeService::fileIconIdFor("CMakeLists.txt") == QStringLiteral("makefile"),
          "fileNames CMakeLists.txt -> makefile（官方映射 _makefile_3，非 default）");
    check(WorkbenchThemeService::fileIconIdFor("blob.unknownext") == QStringLiteral("default"),
          "无语言服务未知扩展 -> default");
    check(WorkbenchThemeService::fileIconIdFor(QString()) == QStringLiteral("default"), "empty -> default");

    // 有语言服务：languageIds 覆盖层。官方 .py/.json/.md/.sh/.lua 均不在 fileExtensions，
    // 真实 VSCode 里这些图标全靠 detectLanguageId -> 主题 languageIds 层。
    LanguageService languages;
    const auto lang = [](const char *id, QStringList exts, QStringList files = {}, const char *icon = nullptr) {
        ILanguageContribution def;
        def.id = QString::fromLatin1(id);
        def.extensions = exts;
        def.filenames = files;
        if (icon)
            def.iconLight = def.iconDark = QString::fromLatin1(icon);
        return def;
    };
    check(languages.registerLanguage(lang("python", {".py"})), "register python");
    check(languages.registerLanguage(lang("javascript", {".js"})), "register javascript");
    check(languages.registerLanguage(lang("markdown", {".md"})), "register markdown");
    check(languages.registerLanguage(lang("yaml", {".yml", ".yaml"})), "register yaml");
    check(languages.registerLanguage(lang("shellscript", {".sh", ".bash"})), "register shellscript");
    check(languages.registerLanguage(lang("makefile", {}, {"makefile"})), "register makefile");
    check(WorkbenchThemeService::fileIconIdFor("main.py", &languages) == QStringLiteral("python"),
          "languageIds 覆盖层 python");
    check(WorkbenchThemeService::fileIconIdFor("notes.md", &languages) == QStringLiteral("markdown"),
          "languageIds 覆盖层 markdown");
    check(WorkbenchThemeService::fileIconIdFor("cfg.yml", &languages) == QStringLiteral("yml"),
          "languageIds 覆盖层 yaml -> yml");
    check(WorkbenchThemeService::fileIconIdFor("build.sh", &languages) == QStringLiteral("shell"),
          "languageIds 覆盖层 shellscript -> shell");
    check(WorkbenchThemeService::fileIconIdFor("/a/b/Makefile", &languages) == QStringLiteral("makefile"),
          "filename 关联 -> languageIds makefile");
    check(WorkbenchThemeService::fileIconIdFor("Dockerfile", &languages) == QStringLiteral("default"),
          "未注册语言 -> plaintext 不兜底");
    check(WorkbenchThemeService::fileIconIdFor("dist/js.map", &languages) == QStringLiteral("default"),
          "裸 js.map 真后缀组合只有 map（键==真后缀不命中），路径推断 plaintext -> default");

    // detectLanguageId 的 model 特定语言优先段（基准：model.getLanguageId() 非 plaintext
    // 优先，否则 guessLanguageIdByFilepathOrFirstLine）。
    check(WorkbenchThemeService::fileIconIdFor("blob.unknownext", &languages, QStringLiteral("python")) ==
              QStringLiteral("python"),
          "model 特定语言优先于路径推断");
    check(WorkbenchThemeService::fileIconIdFor("blob.unknownext", &languages,
                                               QString::fromLatin1(kPlaintextLanguageId)) == QStringLiteral("default"),
          "model plaintext 回落路径推断");

    // coveredLanguages 外兜底：语言不在主题 languageIds 表时才用
    // contributes.languages[].icon（基准 !coveredLanguages[languageId] 才生成规则）。
    check(languages.registerLanguage(lang("mylang", {".mygame"}, {}, "config")), "register mylang");
    check(WorkbenchThemeService::fileIconIdFor("level.mygame", &languages) == QStringLiteral("config"),
          "coveredLanguages 外走 contributes.languages[].icon");

    // --- datatype 层（contributes.datatypes，仓内扩展点）：数据格式不是语言 ---
    // `.csv`/`.ulg`/`.mdf4` 是数据格式（归 DatatypesRegistry），不进 ILanguageService；
    // `.csv` 官方 Seti fe 表覆盖走第 2 层，其余格式仅当声明携带 icon 时在第 4 层兜底。
    DatatypesRegistry datatypes;
    IExtensionContributions dtContributes;
    dtContributes.owner = QStringLiteral("test");
    ILanguageContribution ulog;
    ulog.id = QStringLiteral("ulog");
    ulog.extensions = QStringList{QStringLiteral(".ulg"), QStringLiteral(".ulog")};
    ulog.iconLight = ulog.iconDark = QStringLiteral("db");
    dtContributes.datatypes << ulog;
    datatypes.declare(dtContributes);
    check(WorkbenchThemeService::fileIconIdFor("flight.ulg", nullptr, {}, &datatypes) == QStringLiteral("db"),
          "datatype 层：.ulg 走 contributes.datatypes[].icon（不是语言）");
    check(WorkbenchThemeService::fileIconIdFor("log.ulg") == QStringLiteral("default"),
          "无 datatype 注册表时 .ulg 落 default（格式不冒充语言兜底）");
    check(WorkbenchThemeService::fileIconIdFor("data.csv") == QStringLiteral("csv"),
          "官方 Seti fe 表已覆盖 .csv，datatype 层不抢（fe 优先级更高）");
    // 注：fileIconFor 加载 :/icons 资源，本测试 target 不含 icons.qrc（图标资源随 ps_workbench_browser
    // 进入产品二进制），彩色图标的实际渲染由 GUI 冒烟截图验证，此处只断言映射纯逻辑。
}
