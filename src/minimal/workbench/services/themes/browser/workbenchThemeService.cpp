#include "workbenchThemeService.h"
#include "base/browser/ui/themeIconRenderer.h"
#include "platform/theme/common/theme.h"
#include "platform/theme/common/colorUtils.h"
#include "workbench/common/theme.h" // workbench 色表自注册（对位基准 theme.ts 模块加载即注册）

#include "platform/configuration/common/configuration.h"
#include "platform/configuration/common/configurationService.h"
#include "editor/common/services/languageService.h" // ILanguageService 文件图标 languageIds 兜底层
#include "platform/extensions/common/extensions.h"  // DatatypesRegistry 文件图标 datatype 兜底层

#include <QApplication>
#include <QDebug>
#include <QFile>
#include <QHash>
#include <QList>
#include <QStyleFactory>

#include <optional>
#include <utility>

using namespace nextpilot::plotscope::foundation;
using namespace nextpilot::plotscope::configuration;

namespace nextpilot::plotscope::workbench {

namespace {
// 当前实例登记：只供绘制委托的静态兼容入口转发，主题/token 状态都在实例里。
// 用列表而不是单指针，避免两个实例生命周期重叠时后建者析构把存活实例静默降级。
QList<WorkbenchThemeService *> s_instances;
WorkbenchThemeService *currentInstance() { return s_instances.isEmpty() ? nullptr : s_instances.constLast(); }
} // namespace

namespace {
namespace themeApi = nextpilot::plotscope::theme;

// palette() 用到的 ColorId（对位 VSCode colors/*.ts 真实 ColorId；色表本体在 ColorRegistry）。
const QString kEditorBg = QStringLiteral("editor.background");
const QString kPanel = QStringLiteral("dropdown.background");
const QString kInputBg = QStringLiteral("input.background");
const QString kForeground = QStringLiteral("foreground");
const QString kDescriptionFg = QStringLiteral("descriptionForeground");
const QString kDisabledFg = QStringLiteral("disabledForeground");
const QString kIndentGuide = QStringLiteral("tree.indentGuidesStroke");
const QString kFocusBorder = QStringLiteral("focusBorder");
const QString kButtonFg = QStringLiteral("button.foreground");

// QSS 模板：颜色一律写成 $(token) 占位符，渲染时由 mapStyleSheet 替换。
// 不给 QWidget 通配背景，只给顶层容器与明确命名的面板；
// 子控件默认透明，避免 QLabel 在 dock 选中行上盖出色块。
const QString kGlobalQss = QStringLiteral(R"(
QMainWindow, QDialog {
    background: $(editor.background);
    color: $(foreground);
}
QWidget#dockPanel, QFrame#panel {
    background: $(dropdown.background);
    color: $(foreground);
}
QMenu, QToolTip {
    background: $(dropdown.background);
    color: $(foreground);
    /* 基准 menu.border 深/浅都是 null：菜单不描边，靠底色与阴影分层。 */
    border: none;
}
QLabel, QCheckBox, QRadioButton, QGroupBox {
    color: $(foreground);
}
QLabel[secondary="true"], QLabel#textDim {
    color: $(descriptionForeground);
}
QLineEdit, QTextEdit, QPlainTextEdit, QSpinBox, QDoubleSpinBox, QComboBox {
    background: $(input.background);
    color: $(foreground);
    border: 1px solid $(panel.border);
    border-radius: 3px;
    padding: 2px 4px;
    selection-background-color: $(list.activeSelectionBackground);
    selection-color: $(list.activeSelectionForeground);
}
QLineEdit:focus, QTextEdit:focus, QPlainTextEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus {
    border-color: $(focusBorder);
}
QPushButton {
    background: $(dropdown.background);
    color: $(foreground);
    border: 1px solid $(panel.border);
    border-radius: 3px;
    padding: 4px 10px;
}
QPushButton:hover { border-color: $(focusBorder); }
QPushButton:checked, QPushButton:pressed {
    background: $(focusBorder);
    color: $(button.foreground);
}
/* 列表/树/表格不吃自己的底色：基准里这些视图是透明的，底色由所在 part
   （sideBar.background / panel.background）透出来，写死 input.background
   反而比所在区域亮一档、看着像另一块面板。 */
QTreeWidget, QTreeView, QTableView, QListView {
    background: transparent;
    color: $(foreground);
    border: none;
    gridline-color: $(panel.border);
    selection-background-color: $(list.activeSelectionBackground);
    selection-color: $(list.activeSelectionForeground);
}
QHeaderView::section {
    background: $(dropdown.background);
    color: $(descriptionForeground);
    border: 0;
    border-bottom: 1px solid $(panel.border);
    padding: 3px 6px;
}
QScrollBar:vertical, QScrollBar:horizontal {
    background: $(dropdown.background);
}
QScrollBar::handle {
    background: $(tree.indentGuidesStroke);
    border-radius: 3px;
}
QScrollBar::handle:hover { background: $(disabledForeground); }
QScrollBar::add-line, QScrollBar::sub-line { height: 0; width: 0; }
QStatusBar { color: $(descriptionForeground); }
QSplitter::handle { background: $(panel.border); }
)");

QString themeName(WorkbenchThemeService::Theme theme)
{
    return theme == theme::ColorScheme::DARK ? QStringLiteral("dark") : QStringLiteral("light");
}

} // namespace

WorkbenchThemeService::WorkbenchThemeService(ConfigurationService &settings, QObject *parent)
    : QObject(parent), m_settings(settings)
{
    // 对位 colorRegistry.ts 模块加载即注册所有 colors/*：platform 色表由 ensureBuiltinColors
    // 聚合，workbench 色表由 workbench/common/theme.ts（本仓 theme.cpp）自己注册。
    themeApi::ensureBuiltinColors();
    themeApi::colors::registerWorkbenchColors();
    m_current = load();
    if (!s_instances.isEmpty())
        qWarning() << "[WorkbenchThemeService] multiple instances; static delegate follows the newest one";
    s_instances.append(this);
    // 对位 VSCode 的装配注入：主题服务由装配层登记为进程当前实例，业务模块只读回。
    setCurrentThemeService(this);
}

WorkbenchThemeService::~WorkbenchThemeService()
{
    s_instances.removeAll(this);
    if (currentThemeService() == this)
        setCurrentThemeService(nullptr);
}

QString WorkbenchThemeService::currentTheme() const { return currentName(); }

void WorkbenchThemeService::setTheme(const QString &id)
{
    if (id == QStringLiteral("dark"))
        setTheme(theme::ColorScheme::DARK);
    else if (id == QStringLiteral("light"))
        setTheme(theme::ColorScheme::LIGHT);
    else
        qWarning() << "[WorkbenchThemeService] unknown theme id" << id;
}

QMetaObject::Connection WorkbenchThemeService::onDidChangeTheme(std::function<void(const QString &themeId)> listener)
{
    return connect(this, &WorkbenchThemeService::themeChanged, this,
                   [listener = std::move(listener)](Theme theme) { listener(themeName(theme)); });
}

QString WorkbenchThemeService::currentName() const { return themeName(m_current); }

WorkbenchThemeService::Theme WorkbenchThemeService::load() const
{
    // 产品决策（偏离 VSCode 1.148.0 Dark Modern 深色首屏）：本产品以绘图为主而非写代码，
    // 浅色底更利于图形/曲线辨识，故无用户配置时默认 light。如实标注为对基准的有意偏离，
    // 不包装成 1:1 对齐（对齐口径）。
    // 已有配置仍按用户选择读取，不覆盖（尊重 user settings）。
    const QString name = m_settings.value(QString::fromLatin1(kThemeKey), QStringLiteral("light")).toString();
    return name == QStringLiteral("light") ? theme::ColorScheme::LIGHT : theme::ColorScheme::DARK;
}

void WorkbenchThemeService::persist() const
{
    m_settings.setValue(QString::fromLatin1(kThemeKey), themeName(m_current));
}

void WorkbenchThemeService::applyCurrent()
{
    apply();
    emit themeChanged(m_current);
}

void WorkbenchThemeService::setTheme(Theme theme)
{
    if (theme == m_current)
        return;
    m_current = theme;
    persist();
    applyCurrent();
}

void WorkbenchThemeService::toggle()
{
    setTheme(m_current == theme::ColorScheme::DARK ? theme::ColorScheme::LIGHT : theme::ColorScheme::DARK);
}

WorkbenchThemeService::Theme WorkbenchThemeService::activeTheme()
{
    WorkbenchThemeService *instance = currentInstance();
    return instance ? instance->current() : theme::ColorScheme::LIGHT;
}

QColor WorkbenchThemeService::themeColor(const QString &token)
{
    WorkbenchThemeService *instance = currentInstance();
    return instance ? instance->color(token) : color(theme::ColorScheme::LIGHT, token);
}

QIcon WorkbenchThemeService::iconFor(const nextpilot::plotscope::base::ThemeIcon &icon)
{
    // 基准里颜色由 CSS 变量解析；Qt 侧在这里把 `ThemeIcon.color` 解成实色再交给渲染件
    // （渲染件是已批准的 Qt 适配特例，见 base/browser/ui/themeIconRenderer.h）。
    const QString token = icon.color ? icon.color->id : QStringLiteral("foreground");
    return nextpilot::plotscope::base::renderThemeIcon(icon, themeColor(token));
}

namespace {
// 官方 Seti 关联数据（extensions/theme-seti/icons/vs-seti-icon-theme.json @ vscode 4691025，
// MIT，逐键照抄）。基准 fileIconThemeData 按这三张表生成 CSS 规则，同特异性下由源顺序
// 竞争胜出：languageIds 规则 < fileExtensions 规则 < fileNames 规则；组内键序即源序。
// 函数式等价：fileNames 精确命中 > fileExtensions（表序内后命中者优先）> languageIds。
// 值经 iconDefinitions 的 fontCharacter 字形分组归一：同字形的 `_name`/`_name_1`/
// `_name_light` 变体合并为规范名 `name`——即资源名 `:/icons/filetype_<name>_light|dark.svg`
// 的资源名。本仓只内置 Seti 图标资源子集，官方命中但资源缺失的键由 fileIconFor 的
// 存在性检查落 default，不悄悄改写官方映射。
struct SetiAssoc
{
    const char *key;
    const char *icon;
};
constexpr SetiAssoc kSetiFileNames[] = {
    {"mix", "hex"},
    {"karma.conf.js", "karma"},
    {"karma.conf.cjs", "karma"},
    {"karma.conf.mjs", "karma"},
    {"karma.conf.coffee", "karma"},
    {"readme.md", "info"},
    {"readme.txt", "info"},
    {"readme", "info"},
    {"changelog.md", "clock"},
    {"changelog.txt", "clock"},
    {"changelog", "clock"},
    {"changes.md", "clock"},
    {"changes.txt", "clock"},
    {"changes", "clock"},
    {"version.md", "clock"},
    {"version.txt", "clock"},
    {"version", "clock"},
    {"mvnw", "maven"},
    {"pom.xml", "maven"},
    {"tsconfig.json", "tsconfig"},
    {"vite.config.js", "vite"},
    {"vite.config.ts", "vite"},
    {"vite.config.mjs", "vite"},
    {"vite.config.mts", "vite"},
    {"vite.config.cjs", "vite"},
    {"vite.config.cts", "vite"},
    {"swagger.json", "json"},
    {"swagger.yml", "json"},
    {"swagger.yaml", "json"},
    {"mime.types", "config"},
    {"jenkinsfile", "jenkins"},
    {"babel.config.js", "babel"},
    {"babel.config.json", "babel"},
    {"babel.config.cjs", "babel"},
    {"build", "bazel"},
    {"build.bazel", "bazel"},
    {"workspace", "bazel"},
    {"workspace.bazel", "bazel"},
    {"bower.json", "bower"},
    {"docker-healthcheck", "docker"},
    {"eslint.config.js", "eslint"},
    {"firebase.json", "firebase"},
    {"geckodriver", "firefox"},
    {"gruntfile.js", "grunt"},
    {"gruntfile.babel.js", "grunt"},
    {"gruntfile.coffee", "grunt"},
    {"gulpfile", "gulp"},
    {"gulpfile.js", "gulp"},
    {"ionic.config.json", "ionic"},
    {"ionic.project", "ionic"},
    {"platformio.ini", "platformio"},
    {"rollup.config.js", "rollup"},
    {"sass-lint.yml", "sass"},
    {"stylelint.config.js", "stylelint"},
    {"stylelint.config.cjs", "stylelint"},
    {"stylelint.config.mjs", "stylelint"},
    {"yarn.clean", "yarn"},
    {"yarn.lock", "yarn"},
    {"webpack.config.js", "webpack"},
    {"webpack.config.cjs", "webpack"},
    {"webpack.config.mjs", "webpack"},
    {"webpack.config.ts", "webpack"},
    {"webpack.config.build.js", "webpack"},
    {"webpack.config.build.cjs", "webpack"},
    {"webpack.config.build.mjs", "webpack"},
    {"webpack.config.build.ts", "webpack"},
    {"webpack.common.js", "webpack"},
    {"webpack.common.cjs", "webpack"},
    {"webpack.common.mjs", "webpack"},
    {"webpack.common.ts", "webpack"},
    {"webpack.dev.js", "webpack"},
    {"webpack.dev.cjs", "webpack"},
    {"webpack.dev.mjs", "webpack"},
    {"webpack.dev.ts", "webpack"},
    {"webpack.prod.js", "webpack"},
    {"webpack.prod.cjs", "webpack"},
    {"webpack.prod.mjs", "webpack"},
    {"webpack.prod.ts", "webpack"},
    {"license", "license"},
    {"licence", "license"},
    {"license.txt", "license"},
    {"licence.txt", "license"},
    {"license.md", "license"},
    {"licence.md", "license"},
    {"copying", "license"},
    {"copying.txt", "license"},
    {"copying.md", "license"},
    {"compiling", "license"},
    {"compiling.txt", "license"},
    {"compiling.md", "license"},
    {"contributing", "license"},
    {"contributing.txt", "license"},
    {"contributing.md", "license"},
    {"qmakefile", "makefile"},
    {"omakefile", "makefile"},
    {"cmakelists.txt", "makefile"},
    {"procfile", "heroku"},
    {"todo", "todo"},
    {"todo.txt", "todo"},
    {"todo.md", "todo"},
    {"npm-debug.log", "npm_ignored"},
};

// 官方 fileExtensions（vs-seti-icon-theme.json @ vscode 4691025，键序=源序，组内后命中者优先）
constexpr SetiAssoc kSetiFileExtensions[] = {
    {"bsl", "bsl"},
    {"mdo", "mdo"},
    {"cls", "salesforce"},
    {"apex", "salesforce"},
    {"asm", "asm"},
    {"s", "asm"},
    {"bicep", "bicep"},
    {"bzl", "bazel"},
    {"bazel", "bazel"},
    {"build", "bazel"},
    {"workspace", "bazel"},
    {"bazelignore", "bazel"},
    {"bazelversion", "bazel"},
    {"h", "c"},
    {"aspx", "html"},
    {"ascx", "html"},
    {"asax", "html"},
    {"master", "html"},
    {"hh", "cpp"},
    {"hpp", "cpp"},
    {"hxx", "cpp"},
    {"h++", "cpp"},
    {"edn", "clojure"},
    {"cfc", "coldfusion"},
    {"cfm", "coldfusion"},
    {"litcoffee", "coffee"},
    {"config", "config"},
    {"cr", "crystal"},
    {"ecr", "crystal_embedded"},
    {"slang", "crystal_embedded"},
    {"cson", "json"},
    {"css.map", "css"},
    {"sss", "css"},
    {"csv", "csv"},
    {"xls", "xls"},
    {"xlsx", "xls"},
    {"cuh", "cu"},
    {"hu", "cu"},
    {"cake", "cake"},
    {"ctp", "cake_php"},
    {"d", "d"},
    {"doc", "word"},
    {"docx", "word"},
    {"ejs", "ejs"},
    {"ex", "elixir"},
    {"exs", "elixir_script"},
    {"elm", "elm"},
    {"ico", "favicon"},
    {"gitconfig", "git"},
    {"gitkeep", "git"},
    {"gitattributes", "git"},
    {"gitmodules", "git"},
    {"slide", "go"},
    {"article", "go"},
    {"gd", "godot"},
    {"godot", "godot"},
    {"tres", "godot"},
    {"tscn", "godot"},
    {"gradle", "gradle"},
    {"gsp", "grails"},
    {"gql", "graphql"},
    {"graphql", "graphql"},
    {"graphqls", "graphql"},
    {"hack", "hacklang"},
    {"haml", "haml"},
    {"hs", "haskell"},
    {"lhs", "haskell"},
    {"hx", "haxe"},
    {"hxs", "haxe"},
    {"hxp", "haxe"},
    {"hxml", "haxe"},
    {"jade", "jade"},
    {"class", "java"},
    {"classpath", "java"},
    {"js.map", "javascript"},
    {"cjs.map", "javascript"},
    {"mjs.map", "javascript"},
    {"spec.js", "javascript"},
    {"spec.cjs", "javascript"},
    {"spec.mjs", "javascript"},
    {"test.js", "javascript"},
    {"test.cjs", "javascript"},
    {"test.mjs", "javascript"},
    {"es", "javascript"},
    {"es5", "javascript"},
    {"es7", "javascript"},
    {"jinja", "jinja"},
    {"jinja2", "jinja"},
    {"kt", "kotlin"},
    {"kts", "kotlin"},
    {"liquid", "liquid"},
    {"ls", "livescript"},
    {"argdown", "argdown"},
    {"ad", "argdown"},
    {"mustache", "mustache"},
    {"stache", "mustache"},
    {"nim", "nim"},
    {"nims", "nim"},
    {"github-issues", "github"},
    {"ipynb", "notebook"},
    {"njk", "nunjucks"},
    {"nunjucks", "nunjucks"},
    {"nunjs", "nunjucks"},
    {"nunj", "nunjucks"},
    {"njs", "nunjucks"},
    {"nj", "nunjucks"},
    {"npm-debug.log", "npm"},
    {"npmignore", "npm"},
    {"npmrc", "npm"},
    {"ml", "ocaml"},
    {"mli", "ocaml"},
    {"cmx", "ocaml"},
    {"cmxa", "ocaml"},
    {"odata", "odata"},
    {"php.inc", "php"},
    {"pipeline", "pipeline"},
    {"pddl", "pddl"},
    {"plan", "plan"},
    {"happenings", "happenings"},
    {"prisma", "prisma"},
    {"pp", "puppet"},
    {"epp", "puppet"},
    {"purs", "purescript"},
    {"spec.jsx", "react"},
    {"test.jsx", "react"},
    {"cjsx", "react"},
    {"spec.tsx", "react"},
    {"test.tsx", "react"},
    {"re", "reasonml"},
    {"res", "rescript"},
    {"resi", "rescript"},
    {"r", "R"},
    {"rmd", "R"},
    {"erb", "html_erb"},
    {"erb.html", "html_erb"},
    {"html.erb", "html_erb"},
    {"sass", "sass"},
    {"springbeans", "spring"},
    {"slim", "slim"},
    {"smarty.tpl", "smarty"},
    {"tpl", "smarty"},
    {"sbt", "sbt"},
    {"scala", "scala"},
    {"sol", "ethereum"},
    {"styl", "stylus"},
    {"svelte", "svelte"},
    {"soql", "db"},
    {"tf", "terraform"},
    {"tf.json", "terraform"},
    {"tfvars", "terraform"},
    {"tfvars.json", "terraform"},
    {"dtx", "tex"},
    {"ins", "tex"},
    {"toml", "config"},
    {"twig", "twig"},
    {"spec.ts", "typescript"},
    {"test.ts", "typescript"},
    {"vala", "vala"},
    {"vapi", "vala"},
    {"component", "html"},
    {"vue", "vue"},
    {"wasm", "wasm"},
    {"wat", "wat"},
    {"pro", "prolog"},
    {"zig", "zig"},
    {"jar", "zip"},
    {"zip", "zip"},
    {"wgt", "wgt"},
    {"ai", "illustrator"},
    {"psd", "photoshop"},
    {"pdf", "pdf"},
    {"eot", "font"},
    {"ttf", "font"},
    {"woff", "font"},
    {"woff2", "font"},
    {"otf", "font"},
    {"avif", "image"},
    {"gif", "image"},
    {"jpg", "image"},
    {"jpeg", "image"},
    {"png", "image"},
    {"pxm", "image"},
    {"svg", "svg"},
    {"svgx", "image"},
    {"tiff", "image"},
    {"webp", "image"},
    {"sublime-project", "sublime"},
    {"sublime-workspace", "sublime"},
    {"mov", "video"},
    {"ogv", "video"},
    {"webm", "video"},
    {"avi", "video"},
    {"mpg", "video"},
    {"mp4", "video"},
    {"mp3", "audio"},
    {"ogg", "audio"},
    {"wav", "audio"},
    {"flac", "audio"},
    {"3ds", "svg"},
    {"3dm", "svg"},
    {"stl", "svg"},
    {"obj", "svg"},
    {"dae", "svg"},
    {"babelrc", "babel"},
    {"babelrc.js", "babel"},
    {"babelrc.cjs", "babel"},
    {"bazelrc", "bazel"},
    {"bowerrc", "bower"},
    {"dockerignore", "docker"},
    {"codeclimate.yml", "code-climate"},
    {"eslintrc", "eslint"},
    {"eslintrc.js", "eslint"},
    {"eslintrc.cjs", "eslint"},
    {"eslintrc.yaml", "eslint"},
    {"eslintrc.yml", "eslint"},
    {"eslintrc.json", "eslint"},
    {"eslintignore", "eslint"},
    {"firebaserc", "firebase"},
    {"gitlab-ci.yml", "gitlab"},
    {"jshintrc", "javascript"},
    {"jscsrc", "javascript"},
    {"stylelintrc", "stylelint"},
    {"stylelintrc.json", "stylelint"},
    {"stylelintrc.yaml", "stylelint"},
    {"stylelintrc.yml", "stylelint"},
    {"stylelintrc.js", "stylelint"},
    {"stylelintignore", "stylelint"},
    {"direnv", "config"},
    {"static", "config"},
    {"slugignore", "config"},
    {"tmp", "clock"},
    {"htaccess", "config"},
    {"key", "lock"},
    {"cert", "lock"},
    {"cer", "lock"},
    {"crt", "lock"},
    {"pem", "lock"},
    {"ds_store", "ignored"},
};

// 官方 languageIds（vs-seti-icon-theme.json @ vscode 4691025，键序=源序，组内后命中者优先）
constexpr SetiAssoc kSetiLanguageIds[] = {
    {"bat", "windows"},
    {"clojure", "clojure"},
    {"coffeescript", "coffee"},
    {"jsonc", "json"},
    {"json", "json"},
    {"c", "c"},
    {"cpp", "cpp"},
    {"cuda-cpp", "cu"},
    {"csharp", "c-sharp"},
    {"css", "css"},
    {"dart", "dart"},
    {"dockerfile", "docker"},
    {"dotenv", "config"},
    {"ignore", "git"},
    {"fsharp", "f-sharp"},
    {"git-commit", "git"},
    {"go", "go2"},
    {"groovy", "grails"},
    {"handlebars", "mustache"},
    {"html", "html"},
    {"properties", "config"},
    {"java", "java"},
    {"javascriptreact", "react"},
    {"javascript", "javascript"},
    {"julia", "julia"},
    {"tex", "tex"},
    {"latex", "tex"},
    {"less", "less"},
    {"lua", "lua"},
    {"makefile", "makefile"},
    {"markdown", "markdown"},
    {"objective-c", "c"},
    {"objective-cpp", "cpp"},
    {"perl", "perl"},
    {"php", "php"},
    {"powershell", "powershell"},
    {"jade", "pug"},
    {"python", "python"},
    {"r", "R"},
    {"razor", "html"},
    {"ruby", "ruby"},
    {"rust", "rust"},
    {"scss", "sass"},
    {"search-result", "code-search"},
    {"shellscript", "shell"},
    {"sql", "db"},
    {"swift", "swift"},
    {"typescript", "typescript"},
    {"typescriptreact", "react"},
    {"xml", "xml"},
    {"dockercompose", "docker"},
    {"yaml", "yml"},
    {"argdown", "argdown"},
    {"bicep", "bicep"},
    {"elixir", "elixir"},
    {"elm", "elm"},
    {"erb", "html_erb"},
    {"github-issues", "github"},
    {"gradle", "gradle"},
    {"godot", "godot"},
    {"haml", "haml"},
    {"haskell", "haskell"},
    {"haxe", "haxe"},
    {"jinja", "jinja"},
    {"kotlin", "kotlin"},
    {"mustache", "mustache"},
    {"nunjucks", "nunjucks"},
    {"ocaml", "ocaml"},
    {"rescript", "rescript"},
    {"sass", "sass"},
    {"stylus", "stylus"},
    {"terraform", "terraform"},
    {"todo", "todo"},
    {"vala", "vala"},
    {"vue", "vue"},
    {"jsonl", "json"},
    {"postcss", "css"},
    {"django-html", "html"},
    {"blade", "php"},
    {"prompt", "markdown"},
    {"instructions", "markdown"},
    {"chatagent", "markdown"},
    {"skill", "markdown"},
};

// fileNames 层：完整 basename 精确命中（对位 `${name}-name-file-icon`，键即 basename，
// 基准 classSelectorPart 的空白转义不影响函数式匹配——官方键无含空格者）。
const char *setiFileNameAssoc(const QString &name)
{
    for (const SetiAssoc &a : kSetiFileNames)
        if (name == QLatin1String(a.key))
            return a.icon;
    return nullptr;
}

// fileExtensions 层：键必须恰好等于文件名的某个真后缀组合（不含全名），表序内后命中者优先。
// 对位基准的复合选择器语义：key 的规则把自身全部后缀段 AND 在同一元素上
// （`.js\.map-ext-file-icon.map-ext-file-icon.ext-file-icon.file-icon`），文件侧挂自己的
// 全后缀组合类（getIconClasses 的 `dotSegments.slice(i).join('.')`，i>=1，不含全名）——
// 故只有键 == 文件真后缀时才命中，键不向文件侧展开（`js.map` 文件的组合只有 `map`，
// 不会命中 `js.map` 键，改走语言层）。同特异性规则 CSS 源顺序后者胜，逐键扫描保留最后命中。
// 255 上限同基准（超长文件名不生成组合，避免指数展开）。
const char *setiFileExtAssoc(const QString &name)
{
    if (name.length() > 255)
        return nullptr;
    const QStringList dotSegments = name.split(QLatin1Char('.'));
    const char *hit = nullptr;
    for (const SetiAssoc &a : kSetiFileExtensions)
    {
        for (int i = 1; i < dotSegments.size(); ++i)
        {
            if (dotSegments.mid(i).join(QLatin1Char('.')) == QLatin1String(a.key))
            {
                hit = a.icon; // 表序内后命中者优先（对位 CSS 源顺序后者胜）
                break;
            }
        }
    }
    return hit;
}

// languageIds 覆盖层：基准把主题 languageIds 命中的语言记入 coveredLanguages，
// 这类语言不再生成 contributes.languages[].icon 的兜底规则——即主题映射优先于语言声明图标。
const char *setiLanguageIdAssoc(const QString &languageId)
{
    for (const SetiAssoc &a : kSetiLanguageIds)
        if (languageId == QLatin1String(a.key))
            return a.icon;
    return nullptr;
}

} // namespace

QString WorkbenchThemeService::fileIconIdFor(const QString &pathOrName, const ILanguageService *languages,
                                             const QString &modelLanguageId, const DatatypesRegistry *datatypes)
{
    if (pathOrName.isEmpty())
        return QStringLiteral("default");
    // 只取最后一段并小写化（对位 getIconClasses 的 fileIconDirectoryRegex 取 basename +
    // fileIconSelectorEscape 前的 toLowerCase）。
    const QString name = pathOrName.mid(pathOrName.lastIndexOf(QLatin1Char('/')) + 1).toLower();

    // 1) fileNames 层：完整 basename 精确命中（对位 `${name}-name-file-icon`，CSS 最高优先）。
    if (const char *icon = setiFileNameAssoc(name))
        return QString::fromLatin1(icon);

    // 2) fileExtensions 层：全后缀组合 + 官方键序内后命中者优先（对位 `-ext-file-icon` 规则）。
    if (const char *icon = setiFileExtAssoc(name))
        return QString::fromLatin1(icon);

    // 3) languageIds 层（对位 detectLanguageId + `<langId>-lang-file-icon` 规则）。
    //    detectLanguageId：打开 model 的特定语言（非 plaintext）优先，否则按路径推断——
    //    modelLanguageId 为空时即纯路径口径（资源管理器/未打开文件的行为）。
    //    无语言服务时退化为只有 1)/2) 层（基准无 languageService 时同样如此）。
    if (languages)
    {
        QString langId = modelLanguageId;
        if (langId.isEmpty() || langId == QLatin1String(kPlaintextLanguageId))
            langId = languages->guessLanguageIdByFilepathOrFirstLine(pathOrName);
        if (!langId.isEmpty() && langId != QLatin1String(kPlaintextLanguageId))
        {
            // 3a) 主题 languageIds 覆盖层（基准 coveredLanguages 内：Seti 已声明的映射优先，
            //     不再生成语言声明图标规则）。`.sh`/`.sql`/`.lua`/`.py` 等官方不在
            //     fileExtensions 的扩展全靠此层。
            if (const char *icon = setiLanguageIdAssoc(langId))
                return QString::fromLatin1(icon);
            // 3b) contributes.languages[].icon 兜底（coveredLanguages 外）。
            //     icon 声明值约定为 seti 基础图标名（如 "python"/"config"）；空=该语言未声明。
            const QString iconId = languages->iconForLanguage(langId, activeTheme() == theme::ColorScheme::DARK);
            if (!iconId.isEmpty())
                return iconId;
        }
    }
    // 4) contributes.datatypes 图标层（仓内扩展点，基准无对位物）。`.csv`/`.ulg`/`.mdf4`
    //    这类数据格式不是语言（声明归 datatypes），不进 ILanguageService；
    //    `.csv` 官方 Seti fe 表已覆盖走 2)，其余格式仅当声明携带 icon 时在此覆盖 default。
    if (datatypes)
    {
        const int dot = name.lastIndexOf(QLatin1Char('.'));
        if (dot >= 0)
        {
            const QString formatId = datatypes->formatForSuffix(name.mid(dot));
            if (!formatId.isEmpty())
            {
                if (const ILanguageContribution *entry = datatypes->entry(formatId))
                {
                    // icon 取法与 iconForLanguage 同口径：当前主题支优先，空则回退另一支。
                    const QString primary =
                        activeTheme() == theme::ColorScheme::DARK ? entry->iconDark : entry->iconLight;
                    const QString other =
                        activeTheme() == theme::ColorScheme::DARK ? entry->iconLight : entry->iconDark;
                    if (!primary.isEmpty())
                        return primary;
                    if (!other.isEmpty())
                        return other;
                }
            }
        }
    }
    return QStringLiteral("default");
}

QIcon WorkbenchThemeService::fileIconFor(const QString &pathOrName, const ILanguageService *languages,
                                         const QString &modelLanguageId, const DatatypesRegistry *datatypes)
{
    const QString id = fileIconIdFor(pathOrName, languages, modelLanguageId, datatypes);
    const QString suffix = activeTheme() == theme::ColorScheme::DARK ? QStringLiteral("dark") : QStringLiteral("light");
    const QString path = QStringLiteral(":/icons/filetype_%1_%2.svg").arg(id, suffix);
    if (!QFile::exists(path))
        return QIcon(QStringLiteral(":/icons/filetype_default_%1.svg").arg(suffix));
    // 文件图标自带 Seti 官方配色，直接加载保留原色——不走 renderThemeIcon 的单色重着色
    // （对位基准：文件图标主题图标的 fontColor 不被 workbench.colorCustomizations 覆盖）。
    return QIcon(path);
}

QColor WorkbenchThemeService::resolvedColor(const QString &token)
{
    WorkbenchThemeService *instance = currentInstance();
    return instance ? instance->color(token) : color(theme::ColorScheme::LIGHT, token);
}

void WorkbenchThemeService::setExtensionTokens(const QList<nextpilot::plotscope::workbench::ThemeTokenSpec> &tokens)
{
    // 基础表由装配期直接灌入；owner 表由 contributes.themeTokens 挂载（VSCode 扩展色路径）。
    // 两者分开存，主题刷新只替换基础表，不冲掉扩展声明。
    m_baseExtTokens = tokens;
    rebuildExtensionTokens();
}

void WorkbenchThemeService::rebuildExtensionTokens()
{
    m_extTokens.clear();
    const auto insert = [this](const nextpilot::plotscope::workbench::ThemeTokenSpec &spec) {
        QColor c(spec.fallback);
        if (!c.isValid())
            return; // 兜底色非法就不登记：宁可不出现，也不登记一个洋红
        m_extTokens.insert(spec.id, c);
    };
    for (const auto &spec : m_baseExtTokens)
        insert(spec);
    for (const auto &declared : m_ownerExtTokens)
        for (const auto &spec : declared)
            insert(spec);
}

void WorkbenchThemeService::registerExtensionTokens(
    const QString &owner, const QList<nextpilot::plotscope::workbench::ThemeTokenSpec> &tokens)
{
    if (owner.isEmpty())
        return;
    m_ownerExtTokens.insert(owner, tokens);
    rebuildExtensionTokens();
}

void WorkbenchThemeService::registerExtensionColors(const QString &owner,
                                                    const QList<nextpilot::plotscope::workbench::IColor> &colors)
{
    if (owner.isEmpty())
        return;
    m_ownerExtColors.insert(owner, colors);
    rebuildExtensionColors();
}

void WorkbenchThemeService::rebuildExtensionColors()
{
    m_extColors.clear();
    for (const auto &declaredList : m_ownerExtColors)
        for (const auto &declared : declaredList)
        {
            const QColor light(declared.light);
            const QColor dark(declared.dark);
            if (light.isValid() && dark.isValid())
                m_extColors.insert(declared.id, qMakePair(light, dark));
        }
}

void WorkbenchThemeService::unregisterExtensionColors(const QString &owner)
{
    if (m_ownerExtColors.remove(owner) == 0)
        return;
    rebuildExtensionColors();
}

void WorkbenchThemeService::unregisterExtensionTokens(const QString &owner)
{
    if (m_ownerExtTokens.remove(owner) == 0)
        return;
    rebuildExtensionTokens();
}

// ---- IColorTheme（themeService.ts:43；唯一声明在 platform/theme/common/themeService.h）----

themeApi::ColorScheme WorkbenchThemeService::type() const { return m_current; }

QString WorkbenchThemeService::label() const { return currentName(); }

std::optional<ITokenStyle> WorkbenchThemeService::getTokenStyleMetadata(const QString &, const QStringList &,
                                                                        const QString &) const
{
    return std::nullopt; // 本仓无语义高亮的 token 着色规则来源，未实现。
}

bool WorkbenchThemeService::defines(const themeApi::ColorIdentifier &id) const
{
    // 基准 defines：主题是否显式给出该色（覆盖注册表默认）。
    // 本仓：用户 customizations / 扩展 contributes 命中即定义。
    return m_colorCustomizations.contains(id) || m_extTokens.contains(id) || m_extColors.contains(id);
}

std::optional<QColor> WorkbenchThemeService::getColor(const themeApi::ColorIdentifier &id, bool useDefault) const
{
    // 对位基准 IColorTheme.getColor：主题覆盖优先；未命中且 useDefault 则回退 registry defaults。
    // 优先级（对位 themeConfiguration 的 colorCustomizations 覆盖规则）：
    //   0) 用户 workbench.colorCustomizations（最高，用户意图）
    //   1) 扩展语义 token（兜底色）
    //   2) 扩展 contributes.colors（dark/light 双值）
    auto customIt = m_colorCustomizations.constFind(id);
    if (customIt != m_colorCustomizations.constEnd())
        return QColor(customIt.value());
    auto tokenIt = m_extTokens.constFind(id);
    if (tokenIt != m_extTokens.constEnd())
        return tokenIt.value();
    auto colorIt = m_extColors.constFind(id);
    if (colorIt != m_extColors.constEnd())
        return m_current == themeApi::ColorScheme::DARK ? colorIt.value().second : colorIt.value().first;
    if (!useDefault)
        return std::nullopt;
    // 回退：ColorRegistry 默认色（基准 resolveDefaultColor）。
    return themeApi::getColorRegistry().resolveDefaultColor(id, *this);
}

void WorkbenchThemeService::setColorCustomizations(const IColorCustomizations &customizations)
{
    if (m_colorCustomizations == customizations)
        return;
    m_colorCustomizations = customizations;
    // 对位基准：设置变更触发主题重应用（onDidChangeTheme），让所有消费方刷新取色。
    applyCurrent();
}

QColor WorkbenchThemeService::color(const QString &token) const
{
    // 便捷包装（本仓 IThemeService::color 返回 QColor）：委托 getColor，未知色给洋红哨兵。
    return getColor(token).value_or(QColor(QStringLiteral("#FF00FF")));
}

QColor WorkbenchThemeService::color(Theme theme, const QString &token)
{
    // 指定主题离线解析：按 scheme 查 registry defaults。
    return themeApi::resolveDefaultColorForScheme(theme, token).value_or(QColor(QStringLiteral("#FF00FF")));
}

QColor WorkbenchThemeService::seriesColor(int index, Theme theme)
{
    // 数据系列色（charts.* 系列）：按索引循环取基准 charts 色板。
    static const char *kSeries[] = {"charts.blue",   "charts.red",    "charts.green", "charts.orange",
                                    "charts.purple", "charts.yellow", "charts.lines", "charts.foreground"};
    const QString id = QString::fromLatin1(kSeries[((index % 8) + 8) % 8]);
    const QColor base = themeApi::resolveDefaultColorForScheme(theme, id).value_or(QColor());
    return adaptColor(base, theme);
}

QColor WorkbenchThemeService::adaptColor(const QColor &c, Theme theme)
{
    // 按主题微调保证可读：对位基准 lessProminent/lighten/darken 的 HSL 变换。
    return theme == themeApi::ColorScheme::DARK ? themeApi::colorLighten(c, 0.18) : themeApi::colorDarken(c, 0.12);
}

QString WorkbenchThemeService::mapStyleSheet(const QString &fragment) const
{
    QString out = fragment;
    // 遍历 registry 全部 ColorContribution，把 $(ColorId) 换成当前主题实色。
    for (const themeApi::ColorContribution &c : themeApi::getColorRegistry().getColors())
        out.replace(QStringLiteral("$(") + c.id + QStringLiteral(")"), color(c.id).name());
    return out;
}

QString WorkbenchThemeService::styleSheet() const { return mapStyleSheet(kGlobalQss); }

QPalette WorkbenchThemeService::palette() const
{
    // Fusion 风格完全服从 palette，故画布/SARibbon 等吃 palette 的控件靠它换肤。
    QPalette p;
    p.setColor(QPalette::Window, color(kEditorBg));
    p.setColor(QPalette::WindowText, color(kForeground));
    p.setColor(QPalette::Base, color(kInputBg));
    p.setColor(QPalette::AlternateBase, color(kPanel));
    p.setColor(QPalette::Text, color(kForeground));
    p.setColor(QPalette::Button, color(kPanel));
    p.setColor(QPalette::ButtonText, color(kForeground));
    p.setColor(QPalette::Light, color(kDescriptionFg));
    p.setColor(QPalette::Midlight, color(kPanel));
    p.setColor(QPalette::Mid, color(kIndentGuide));
    p.setColor(QPalette::Dark, color(kEditorBg));
    p.setColor(QPalette::Highlight, color(kFocusBorder));
    p.setColor(QPalette::HighlightedText, color(kButtonFg));
    p.setColor(QPalette::ToolTipBase, color(kPanel));
    p.setColor(QPalette::ToolTipText, color(kForeground));
    p.setColor(QPalette::PlaceholderText, color(kDisabledFg));
    p.setColor(QPalette::Disabled, QPalette::Text, color(kDisabledFg));
    p.setColor(QPalette::Disabled, QPalette::ButtonText, color(kDisabledFg));
    p.setColor(QPalette::Disabled, QPalette::WindowText, color(kDisabledFg));
    return p;
}

void WorkbenchThemeService::apply()
{
    auto *app = qobject_cast<QApplication *>(QCoreApplication::instance());
    if (!app)
        return;
    // Fusion：完全服从 palette 的风格，避免原生风格残留浅色；配色全部走 token。
    if (auto *fusion = QStyleFactory::create(QStringLiteral("Fusion")))
        app->setStyle(fusion);
    app->setPalette(palette());
    app->setStyleSheet(styleSheet());
}

} // namespace nextpilot::plotscope::workbench
