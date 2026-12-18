// Scintilla 编辑器贡献：lexer 工厂、语言推断、编辑器注册与文件读写冒烟。
#include "workbench/contrib/files/browser/files.contribution.h"
#include "workbench/contrib/files/browser/editors/textFileEditor.h"
#include "ScintillaEditorWidget.h"
#include "base/browser/ui/breadcrumbs/breadcrumbsWidget.h"
#include "workbench/browser/parts/editor/breadcrumbsModel.h"
#include "ScintillaLexerFactory.h"
#include "editor/common/cursor/cursorMoveCommands.h"
#include "editor/contrib/documentSymbols/browser/documentSymbols.h"
#include "editor/browser/editorExtensions.h"
#include "editor/common/editorCommon.h"
#include "editor/common/services/languageService.h"
#include "editor/contrib/documentSymbols/browser/outlineModel.h"
#include "editor/contrib/codelens/browser/codelens.h"
#include "editor/common/model/bracketPairsTextModelPart/colorizedBracketPairsDecorationProvider.h"
#include "editor/contrib/stickyScroll/browser/stickyScrollProvider.h"
#include "platform/clipboard/browser/clipboardService.h"
#include "platform/commands/common/commands.h"
#include "platform/contextkey/browser/contextKeyService.h"
#include "platform/contextview/browser/contextView.h"
#include "platform/files/common/files.h"
#include "platform/files/common/fileService.h"
#include "platform/instantiation/common/instantiation.h"
#include "platform/theme/common/themeService.h"
#include "workbench/common/contributions.h"
#include "workbench/services/editor/browser/editorResolverService.h"
#include "workbench/services/statusbar/browser/statusbar.h"
#include "workbench/services/workingCopy/common/workingCopyService.h"

#include "platform/actions/common/actions.h" // MenuId::editorContext

#include "Scintilla.h"
#include "SciLexer.h"
#include "ILexer.h" // ILexer5::GetName：验证 lexer 工厂按 languageId 造出正确的 lexer 身份

#include <QApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QThread>
#include <QHash>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QTemporaryDir>
#include <QWidget>

#include <cstdio>
#include <cstdlib>
#include <memory>

#include "doctest_compat.h"

using namespace nextpilot::plotscope;

// 假主题服务：light/dark 两套 keyword 色，用于验证 widget 随主题切换刷新 Scintilla 样式。
// 未登记 token 返回洋红哨兵（与 WorkbenchThemeService::color 一致），以捕捉 widget 误用未登记 token。
class FakeThemeService final : public workbench::IThemeService
{
public:
    QString currentTheme() const override { return m_id; }
    QColor color(const QString &token) const override
    {
        const bool dark = m_id == QStringLiteral("dark");
        if (token == QStringLiteral("keyword"))
            return dark ? QColor(QStringLiteral("#569cd6")) : QColor(QStringLiteral("#0000ff"));
        if (token == QStringLiteral("editor.foreground"))
            return dark ? QColor(QStringLiteral("#d4d4d4")) : QColor(QStringLiteral("#333333"));
        if (token == QStringLiteral("editor.background"))
            return dark ? QColor(QStringLiteral("#1e1e1e")) : QColor(QStringLiteral("#ffffff"));
        if (token == QStringLiteral("editor.lineHighlightBackground"))
            return dark ? QColor(QStringLiteral("#282828")) : QColor(QStringLiteral("#eeeeee"));
        if (token == QStringLiteral("editor.selectionBackground"))
            return dark ? QColor(QStringLiteral("#264f78")) : QColor(QStringLiteral("#add6ff"));
        if (token == QStringLiteral("editorError.foreground"))
            return dark ? QColor(QStringLiteral("#f14c4c")) : QColor(QStringLiteral("#e51400"));
        if (token == QStringLiteral("tree.indentGuidesStroke"))
            return dark ? QColor(QStringLiteral("#585858")) : QColor(QStringLiteral("#a9a9a9"));
        // 面包屑 token（对位 editorColorRegistry.ts:365-378）。
        if (token == QStringLiteral("breadcrumb.foreground"))
            return dark ? QColor(QStringLiteral("#cccccccc")) : QColor(QStringLiteral("#cc616161"));
        if (token == QStringLiteral("breadcrumb.focusForeground"))
            return dark ? QColor(QStringLiteral("#e0e0e0")) : QColor(QStringLiteral("#4e4e4e"));
        // 与真实 WorkbenchThemeService 一致：未知 token → 洋红哨兵（而非无效色），
        // 这样 widget 若误用未登记 token，测试能当场发现。
        return QColor(QStringLiteral("#ff00ff"));
    }
    QMetaObject::Connection onDidChangeTheme(std::function<void(const QString &)> listener) override
    {
        m_listener = std::move(listener);
        return QMetaObject::Connection();
    }
    void switchTo(const QString &id)
    {
        m_id = id;
        if (m_listener)
            m_listener(id);
    }

private:
    QString m_id = QStringLiteral("dark");
    std::function<void(const QString &)> m_listener;
};

// 假状态栏服务：记录 updateEntry/flash 调用，验证 widget 的光标位置推送与外部变更提示。
// 只实现接口面（addEntry 返回空句柄即可）；声明式 registerSpec 由 contribution 负责，不在此测。
class FakeStatusbarService final : public workbench::IStatusbarService
{
public:
    workbench::IStatusbarEntryAccessor *addEntry(const workbench::IStatusbarEntry &, const QString &,
                                                 workbench::StatusbarAlignment, int) override
    {
        return nullptr;
    }
    bool isEntryVisible(const QString &) const override { return true; }
    void updateEntryVisibility(const QString &, bool) override {}
    base::IDisposable *overrideEntry(const QString &, const workbench::IStatusbarEntry &) override { return nullptr; }
    base::IDisposable *overrideStyle(const workbench::IStatusbarStyleOverride &) override { return nullptr; }
    void focus(bool) override {}
    void focusNextEntry() override {}
    void focusPreviousEntry() override {}
    bool isEntryFocused() const override { return false; }
    QHash<QString, QString> m_entries;
    void updateEntry(const QString &id, const QString &text) override
    {
        m_lastId = id;
        m_lastText = text;
        m_entries.insert(id, text);
        ++m_updateCount;
    }
    void flash(const QString &text) override
    {
        m_flashText = text;
        ++m_flashCount;
    }
    void dispose() override {}

    QString m_lastId;
    QString m_lastText;
    int m_updateCount = 0;
    QString m_flashText;
    int m_flashCount = 0;
};

// Scintilla 不自带后缀表，语言由 ILanguageService 判。本文件的产品路径都经它拿
// languageId，故测试给一份只含 lua/python 的语言服务，语义与 FilesContribution 一致。
namespace {
workbench::LanguageService *scintillaLanguages()
{
    static workbench::LanguageService *languages = [] {
        auto *service = new workbench::LanguageService();
        workbench::ILanguageContribution lua;
        lua.id = QStringLiteral("lua");
        lua.extensions = {QStringLiteral(".lua")};
        service->registerLanguage(lua);
        workbench::ILanguageContribution python;
        python.id = QStringLiteral("python");
        python.extensions = {QStringLiteral(".py")};
        service->registerLanguage(python);
        // 注册新语言，供"关键字真实着色"验证（防止只装 lexer 不下发 keyword 的假高亮）。
        const auto reg = [service](const QString &id, const QString &ext) {
            workbench::ILanguageContribution lang;
            lang.id = id;
            lang.extensions = {ext};
            service->registerLanguage(lang);
        };
        reg(QStringLiteral("javascript"), QStringLiteral(".js"));
        reg(QStringLiteral("typescript"), QStringLiteral(".ts"));
        reg(QStringLiteral("java"), QStringLiteral(".java"));
        reg(QStringLiteral("go"), QStringLiteral(".go"));
        reg(QStringLiteral("swift"), QStringLiteral(".swift"));
        reg(QStringLiteral("rust"), QStringLiteral(".rs"));
        reg(QStringLiteral("ruby"), QStringLiteral(".rb"));
        return service;
    }();
    return languages;
}

// 状态栏 6 项的呈现归 workbench 侧编辑器状态贡献（对位 editorStatus.ts 的 updateStatusbarItem）：
// 编辑器只发 statusChanged / statusMessage 两个事件，文案从 ICodeEditor 读取面取。测试按同一分工搭一份，
// 顺序同样 info 先、selection 最后。
void wireStatusbar(scintillaeditor::ScintillaEditorWidget &editor, workbench::IStatusbarService *statusbar)
{
    const auto push = [&editor, statusbar]() {
        if (!statusbar)
            return;
        const editor::ICodeEditor &code = editor;
        const QByteArray text = code.modelValue();
        int lines = 1;
        for (const char ch : text)
            if (ch == '\n')
                ++lines;
        statusbar->updateEntry(QStringLiteral("status.editor.info"),
                               QStringLiteral("%1 lines, %2 characters").arg(lines).arg(text.size()));
        statusbar->updateEntry(QStringLiteral("status.editor.encoding"), code.encoding());
        statusbar->updateEntry(QStringLiteral("status.editor.eol"), code.eol());
        statusbar->updateEntry(QStringLiteral("status.editor.mode"), code.languageId());
        statusbar->updateEntry(QStringLiteral("status.editor.indentation"),
                               code.insertSpaces() ? QStringLiteral("Spaces: %1").arg(code.tabSize())
                                                   : QStringLiteral("Tab Size: %1").arg(code.tabSize()));
        statusbar->updateEntry(QStringLiteral("status.editor.selection"),
                               QStringLiteral("Ln %1, Col %2").arg(code.currentLine()).arg(code.currentColumn()));
    };
    QObject::connect(&editor, &scintillaeditor::ScintillaEditorWidget::statusChanged, &editor, push);
    QObject::connect(&editor, &scintillaeditor::ScintillaEditorWidget::statusMessage, &editor,
                     [statusbar](const QString &message) {
                         if (statusbar)
                             statusbar->flash(message);
                     });
    push();
}
} // namespace

TEST_CASE("test scintilla editor")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication app(_argc, _argv);

    // lexer 工厂：只按 languageId 造（后缀→语言归 ILanguageService，
    // 本工厂不再自带 languageForPath 后缀表）。本产品语言集各生成 ILexer5，未知语言返回空。
    Scintilla::ILexer5 *lua = scintillaeditor::createLexer(QStringLiteral("lua"));
    CHECK(lua != nullptr);
    Scintilla::ILexer5 *python = scintillaeditor::createLexer(QStringLiteral("python"));
    CHECK(python != nullptr);
    // 扩语言：VSCode 内置语言 id → vendored Lexilla lexer。
    // C-like 语言（js/ts/java/go/swift）复用 lmCPP；rust/ruby 走各自独立 lexer。
    for (const char *id : {"c",
                           "cpp",
                           "csharp",
                           "json",
                           "jsonc",
                           "yaml",
                           "markdown",
                           "shellscript",
                           "bash",
                           "cmake",
                           "css",
                           "scss",
                           "html",
                           "xml",
                           "php",
                           "sql",
                           "ini",
                           "properties",
                           "makefile",
                           "diff",
                           "bat",
                           "javascript",
                           "javascriptreact",
                           "typescript",
                           "typescriptreact",
                           "java",
                           "go",
                           "swift",
                           "rust",
                           "ruby"})
        CHECK(scintillaeditor::createLexer(QString::fromLatin1(id)) != nullptr);
    CHECK(scintillaeditor::createLexer(QStringLiteral("plaintext")) == nullptr);

    // xml/php 从 lmHTML 拆成 Lexilla 独立模块；GetName() 精确验证三者身份不同，
    // 防止再次退化成"共用 hypertext lexer 导致高亮粒度粗"。三个名字来自 LexHTML.cxx：
    // lmHTML→"hypertext"、lmXML→"xml"、lmPHPSCRIPT→"phpscript"。
    {
        Scintilla::ILexer5 *html = scintillaeditor::createLexer(QStringLiteral("html"));
        Scintilla::ILexer5 *xml = scintillaeditor::createLexer(QStringLiteral("xml"));
        Scintilla::ILexer5 *php = scintillaeditor::createLexer(QStringLiteral("php"));
        REQUIRE(html != nullptr);
        REQUIRE(xml != nullptr);
        REQUIRE(php != nullptr);
        CHECK(QString::fromLatin1(html->GetName()) == QStringLiteral("hypertext"));
        CHECK(QString::fromLatin1(xml->GetName()) == QStringLiteral("xml"));
        CHECK(QString::fromLatin1(php->GetName()) == QStringLiteral("phpscript"));
        // 身份两两不同（回归：修复前 xml/php 都返回 "hypertext"）。
        CHECK(QString::fromLatin1(xml->GetName()) != QString::fromLatin1(html->GetName()));
        CHECK(QString::fromLatin1(php->GetName()) != QString::fromLatin1(html->GetName()));
        html->Release();
        xml->Release();
        php->Release();
    }

    // Rust/Ruby 走 Lexilla 独立 lexer；GetName() 精确验证它们是专属 lexer，
    // 而非退化成 lmCPP 或纯文本。lmRust→"rust"、lmRuby→"ruby"（来自 LexRust/LexRuby.cxx）。
    // C-like 语言（js/ts/java/go/swift）按 Lexilla 官方手段复用 lmCPP，身份为 "cpp"。
    {
        Scintilla::ILexer5 *rust = scintillaeditor::createLexer(QStringLiteral("rust"));
        Scintilla::ILexer5 *ruby = scintillaeditor::createLexer(QStringLiteral("ruby"));
        REQUIRE(rust != nullptr);
        REQUIRE(ruby != nullptr);
        CHECK(QString::fromLatin1(rust->GetName()) == QStringLiteral("rust"));
        CHECK(QString::fromLatin1(ruby->GetName()) == QStringLiteral("ruby"));
        rust->Release();
        ruby->Release();
        for (const char *id : {"javascript", "typescript", "java", "go", "swift"})
        {
            Scintilla::ILexer5 *clike = scintillaeditor::createLexer(QString::fromLatin1(id));
            REQUIRE(clike != nullptr);
            CHECK(QString::fromLatin1(clike->GetName()) == QStringLiteral("cpp"));
            clike->Release();
        }
    }

    // F12 反假高亮：真实文件经词法着色后，关键字位置的 style 必须是对应关键字样式（非 DEFAULT）。
    // 这验证"装了 lexer 且下发了 keyword 表"，而非只装 lexer 导致关键字裸色。
    {
        QTemporaryDir dir;
        REQUIRE(dir.isValid());
        // Rust：fn/let 是关键字 → SCE_RUST_WORD(6)
        const QString rsPath = dir.path() + QStringLiteral("/hello.rs");
        {
            QFile f(rsPath);
            REQUIRE(f.open(QIODevice::WriteOnly));
            f.write("fn main() { let x = 1; }\n");
        }
        workbench::IResourceEditorInput rsRef{rsPath, QStringLiteral("text/x-rust"), QStringLiteral("hello.rs")};
        scintillaeditor::ScintillaEditorWidget rs(nullptr, rsRef, nullptr, scintillaLanguages());
        rs.send(SCI_COLOURISE, 0, static_cast<sptr_t>(-1));
        CHECK(rs.send(SCI_GETSTYLEAT, 0) == SCE_RUST_WORD);  // fn @ pos 0
        CHECK(rs.send(SCI_GETSTYLEAT, 12) == SCE_RUST_WORD); // let @ pos 12

        // JavaScript：function 是 lmCPP 主关键字 → SCE_C_WORD(5)
        const QString jsPath = dir.path() + QStringLiteral("/app.js");
        {
            QFile f(jsPath);
            REQUIRE(f.open(QIODevice::WriteOnly));
            f.write("function foo() { return 1; }\n");
        }
        workbench::IResourceEditorInput jsRef{jsPath, QStringLiteral("text/javascript"), QStringLiteral("app.js")};
        scintillaeditor::ScintillaEditorWidget js(nullptr, jsRef, nullptr, scintillaLanguages());
        js.send(SCI_COLOURISE, 0, static_cast<sptr_t>(-1));
        CHECK(js.send(SCI_GETSTYLEAT, 0) == SCE_C_WORD); // function @ pos 0
    }

    // 编辑能力配置：折叠属性 + marker + 缩进引导线 + 括号高亮，均须真实下发到 Scintilla。
    {
        QTemporaryDir cfgDir;
        CHECK(cfgDir.isValid());
        const QString cfgPath = cfgDir.path() + QStringLiteral("/fold.lua");
        {
            QFile f(cfgPath);
            CHECK(f.open(QIODevice::WriteOnly));
            CHECK(f.write("if x then\n  local y = 1\nend\n") > 0);
        }
        workbench::IResourceEditorInput cfgRef{cfgPath, QStringLiteral("text/plain"), QStringLiteral("fold.lua")};
        scintillaeditor::ScintillaEditorWidget editor(nullptr, cfgRef, nullptr, scintillaLanguages());
        CHECK(editor.send(SCI_GETINDENTATIONGUIDES) == SC_IV_REAL);
        CHECK(editor.send(SCI_GETMARGINTYPEN, 1) == SC_MARGIN_SYMBOL);
        CHECK(editor.send(SCI_GETMARGINSENSITIVEN, 1) == 1);
        // 折叠 marker 已定义：读回的符号须等于设定的 BOXPLUS（非 EMPTY）。
        CHECK(editor.send(SCI_MARKERSYMBOLDEFINED, SC_MARKNUM_FOLDER) == SC_MARK_BOXPLUS);
        // ILexer5 强制着色后，lexer 应算出折叠头（"if x then" 行带 HEADERFLAG）。
        editor.send(SCI_COLOURISE, 0, static_cast<sptr_t>(-1));
        CHECK(editor.send(SCI_GETFOLDLEVEL, 0) & SC_FOLDLEVELHEADERFLAG);
    }

    // 主题皮肤跟随：构造时按 dark 取色，切到 light 后 widget 须实时刷新 Scintilla 样式。
    {
        QTemporaryDir themeDir;
        CHECK(themeDir.isValid());
        const QString themePath = themeDir.path() + QStringLiteral("/theme.lua");
        {
            QFile f(themePath);
            CHECK(f.open(QIODevice::WriteOnly));
            CHECK(f.write("local x = 1\n") > 0);
        }
        FakeThemeService theme;
        workbench::IResourceEditorInput themeRef{themePath, QStringLiteral("text/plain"), QStringLiteral("theme.lua")};
        scintillaeditor::ScintillaEditorWidget editor(&theme, themeRef, nullptr, scintillaLanguages());
        // 折行（对位 editor.action.toggleWordWrap）：默认关闭，切换后为 SC_WRAP_WORD。
        CHECK(!editor.isWordWrap());
        CHECK(editor.toggleWordWrap());
        CHECK(editor.send(SCI_GETWRAPMODE) == SC_WRAP_WORD);
        CHECK(!editor.toggleWordWrap());
        CHECK(editor.send(SCI_GETWRAPMODE) == SC_WRAP_NONE);
        // colorToScintilla 以 0xRRGGBB 下发；dark keyword 为 #569CD6。
        CHECK(editor.send(SCI_STYLEGETFORE, SCE_LUA_WORD) == 0x569CD6);
        theme.switchTo(QStringLiteral("light"));
        // 切 light 后 keyword 应变为 #0000FF，证明 onDidChangeTheme → applyTheme 生效。
        CHECK(editor.send(SCI_STYLEGETFORE, SCE_LUA_WORD) == 0x0000FF);
        // 背景（STYLE_DEFAULT）同样从 dark #1E1E1E → light #FFFFFF。
        CHECK(editor.send(SCI_STYLEGETBACK, STYLE_DEFAULT) == 0xFFFFFF);
        // 运算符用已登记 token（editor.foreground），不得取到洋红哨兵 #FF00FF。
        CHECK(editor.send(SCI_STYLEGETFORE, SCE_LUA_OPERATOR) == 0x333333);
        // 当前行高亮用已登记 token（editor.lineHighlightBackground），light 为 #EEEEEE。
        CHECK(editor.send(SCI_GETCARETLINEBACK) == 0xEEEEEE);
    }

    // Scintilla 接管所有本地文件（scheme=file），语言只决定 lexer、不决定能否打开。
    workbench::files::TextFileEditor provider(nullptr, nullptr, nullptr, nullptr, scintillaLanguages());
    workbench::IResourceEditorInput luaRef{QStringLiteral("x.lua"), QStringLiteral("text/plain"),
                                           QStringLiteral("x.lua")};
    workbench::IResourceEditorInput txtRef{QStringLiteral("x.txt"), QStringLiteral("text/plain"),
                                           QStringLiteral("x.txt")};
    CHECK(provider.canOpen(luaRef));
    CHECK(provider.canOpen(txtRef));

    // 真实文件读写：建临时 .lua，写入内容，加载后 save 往返。
    // 保存语义下沉到 EditorInput（对位 VSCode）：验证 createInput → input.save() → 落盘 → 清脏。
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString path = dir.path() + QStringLiteral("/sample.lua");
    {
        QFile f(path);
        CHECK(f.open(QIODevice::WriteOnly));
        CHECK(f.write("local x = 1\n") > 0);
    }
    workbench::IResourceEditorInput ref{path, QStringLiteral("text/plain"), QStringLiteral("sample.lua")};
    auto input = provider.createInput(ref);
    CHECK(input != nullptr);
    CHECK(!input->isDirty());
    QWidget *widget = provider.createView(input, ref, nullptr);
    CHECK(widget != nullptr);
    CHECK(input->save());
    {
        QFile f(path);
        CHECK(f.open(QIODevice::ReadOnly));
        CHECK(f.readAll() == QByteArray("local x = 1\n"));
    }
    CHECK(!input->isDirty());
    //（对位 VSCode AbstractTextResourceEditorInput.doSave(saveAs=true)）：
    // saveAs 落盘到新资源并返回"新资源身份的输入"，旧输入保持身份不变。
    {
        const QString asPath = dir.path() + QStringLiteral("/as.lua");
        workbench::IResourceEditorInput asRef{asPath, QStringLiteral("text/plain"), QStringLiteral("as.lua")};
        auto savedAs = input->saveAs(asRef);
        CHECK(savedAs != nullptr);
        CHECK(savedAs->resource().resource == asPath);
        CHECK(input->resource().resource == path); // 旧输入身份不变（基准返回新 input）
        QFile f(asPath);
        CHECK(f.open(QIODevice::ReadOnly));
        CHECK(f.readAll() == QByteArray("local x = 1\n"));
        // 只读能力位（对位基准 EditorInput.isReadonly/capabilities）：正常文件无能力位。
        CHECK(!workbench::hasCapability(savedAs->capabilities(), workbench::EditorInputCapabilities::Readonly));
    }
    delete widget;
    // B1 回归：widget 已随页签销毁，但 input 仍被 provider 持有；save listener 必须以
    // QPointer 守卫使其自动失效，否则此处 save → notifySaved 回调悬垂 widget 会崩溃。
    CHECK(input->save());
    CHECK(!input->isDirty());

    // ---- 编辑区标准命令的契约面（对位 IEditor.trigger / ICodeEditor.getModel /
    // IViewModel.setCursorStates，调用路径照 clipboard.ts 与 coreCommands.ts）----
    {
        QTemporaryDir cmdDir;
        CHECK(cmdDir.isValid());
        const QString cmdPath = cmdDir.path() + QStringLiteral("/cmd.lua");
        {
            QFile f(cmdPath);
            CHECK(f.open(QIODevice::WriteOnly));
            CHECK(f.write("local a = 1\nlocal b = 2\n") > 0);
        }
        workbench::IResourceEditorInput cmdRef{cmdPath, QStringLiteral("text/plain"), QStringLiteral("cmd.lua")};
        scintillaeditor::ScintillaEditorWidget editor(nullptr, cmdRef, nullptr, scintillaLanguages());

        // getModel()：ITextModel 承载，行内容直接来自 Scintilla（一份文本一份真相）。
        editor::ITextModel *model = editor.getModel();
        CHECK(model != nullptr);
        CHECK(model->getLineCount() == 3); // 末尾换行带来第 3 行
        CHECK(model->getLineContent(1) == QStringLiteral("local a = 1"));
        CHECK(model->getLineMaxColumn(1) == 12); // "local a = 1" 11 字符 + 1

        // getSelection()/setSelection()：行列 ↔ 字节位置往返。
        editor.setSelection(editor::core::Selection(1, 1, 1, 8));
        const editor::core::Selection sel = editor.getSelection();
        CHECK(sel.selectionStartLineNumber() == 1);
        CHECK(sel.selectionStartColumn() == 1);
        CHECK(sel.positionLineNumber() == 1);
        CHECK(sel.positionColumn() == 8);
        CHECK(!sel.isEmpty());
        // getValueInRange：按 Range 取文（Copy 命令的数据来源）。
        CHECK(model->getValueInRange(sel) == QStringLiteral("local a"));

        // Copy 路径（clipboard.ts:206 workaround 分支）：选区文本 → IClipboardService.writeText。
        clipboard::BrowserClipboardService clipboardService;
        clipboardService.writeText(model->getValueInRange(sel));
        CHECK(clipboardService.readText() == QStringLiteral("local a"));

        // Cut（clipboard.ts:236）：trigger(undefined, Handler.Cut, undefined) 剪掉选区。
        editor.trigger(QString(), editor::Handler::Cut, QVariant());
        CHECK(!model->getValue().contains(QStringLiteral("local a")));

        // Paste（clipboard.ts:326）：readText → trigger('keyboard', Handler.Paste, {text})。
        QVariantMap pastePayload;
        pastePayload.insert(QStringLiteral("text"), clipboardService.readText());
        editor.setSelection(editor::core::Selection(1, 1, 1, 1));
        editor.trigger(QStringLiteral("keyboard"), editor::Handler::Paste, pastePayload);
        CHECK(model->getValue().contains(QStringLiteral("local a")));

        // 未识别的 handlerId 不改文本（基准 handler 注册表查不到即返回）。
        const QString beforeUnknown = model->getValue();
        editor.trigger(QStringLiteral("keyboard"), QStringLiteral("no.such.handler"), QVariant());
        CHECK(model->getValue() == beforeUnknown);

        // Undo / Redo（coreCommands.ts:2107/2122）：editor.getModel().undo()/redo()。
        editor.applyModelText(QByteArray("x\n"));
        editor.send(SCI_APPENDTEXT, 2, reinterpret_cast<sptr_t>("y\n"));
        CHECK(model->getValue().contains(QStringLiteral("y")));
        model->undo();
        CHECK(!model->getValue().contains(QStringLiteral("y")));
        model->redo();
        CHECK(model->getValue().contains(QStringLiteral("y")));

        // SelectAll（coreCommands.ts:1899）：pushStackElement → CursorMoveCommands.selectAll
        // → setCursorStates('keyboard', Explicit, [...]），结果覆盖整篇文档。
        editor::IViewModel *viewModel = editor._getViewModel();
        CHECK(viewModel != nullptr);
        CHECK(&viewModel->model() == model);
        model->pushStackElement();
        const editor::CursorState primary = viewModel->getPrimaryCursorState();
        const bool changed =
            viewModel->setCursorStates(QStringLiteral("keyboard"), editor::CursorChangeReason::Explicit,
                                       {editor::cursor::CursorMoveCommands::selectAll(*viewModel, primary)});
        CHECK(changed);
        CHECK(editor.send(SCI_GETSELECTIONSTART) == 0);
        CHECK(editor.send(SCI_GETSELECTIONEND) == editor.send(SCI_GETLENGTH));
    }

    // ---- 原手写文本编辑器的能力清单（随编辑器退役按同口径迁移到 Scintilla，覆盖不减）----
    {
        QTemporaryDir capDir;
        CHECK(capDir.isValid());
        const QString capPath = capDir.path() + QStringLiteral("/cap.lua");
        {
            QFile f(capPath);
            CHECK(f.open(QIODevice::WriteOnly));
            CHECK(f.write("local x = 1\n") > 0);
        }
        workbench::IResourceEditorInput capRef{capPath, QStringLiteral("text/plain"), QStringLiteral("cap.lua")};
        scintillaeditor::ScintillaEditorWidget editor(nullptr, capRef, nullptr, scintillaLanguages());
        editor.resize(640, 480);

        // 送真实按键：Scintilla 的键位映射与 SCN_CHARADDED 只在按键路径上走。
        const auto key = [](QWidget *target, int code, Qt::KeyboardModifiers modifiers, const QString &text) {
            QKeyEvent press(QEvent::KeyPress, code, modifiers, text);
            QApplication::sendEvent(target, &press);
        };

        // 行号栏宽度：margin 0 为行号且已开通（对位基准 glyph/line numbers margin）。
        CHECK(editor.send(SCI_GETMARGINTYPEN, 0) == SC_MARGIN_NUMBER);
        CHECK(editor.send(SCI_GETMARGINWIDTHN, 0) > 0);

        // revealLine 越界夹紧：超末行落末行、负数落首行（对位 cursorMove 的 clamp）。
        editor.revealLine(999);
        CHECK(editor.send(SCI_LINEFROMPOSITION, editor.send(SCI_GETCURRENTPOS)) == editor.send(SCI_GETLINECOUNT) - 1);
        editor.revealLine(-4);
        CHECK(editor.send(SCI_LINEFROMPOSITION, editor.send(SCI_GETCURRENTPOS)) == 0);

        // Tab 插 4 空格（USETABS=0 + TABWIDTH=4），Shift+Tab 退回一级。
        editor.applyModelText("x");
        editor.send(SCI_GOTOPOS, 0);
        key(&editor, Qt::Key_Tab, Qt::NoModifier, QStringLiteral("\t"));
        CHECK(QString::fromUtf8(editor.content()) == QStringLiteral("    x"));
        editor.send(SCI_GOTOPOS, 4);
        key(&editor, Qt::Key_Backtab, Qt::ShiftModifier, QString());
        CHECK(QString::fromUtf8(editor.content()) == QStringLiteral("x"));

        // 回车继承缩进；上一行开启块（Lua 的 then/do/function）时多一级。
        editor.applyModelText("    value");
        editor.send(SCI_GOTOPOS, static_cast<uptr_t>(editor.send(SCI_GETLENGTH)));
        key(&editor, Qt::Key_Return, Qt::NoModifier, QStringLiteral("\n"));
        CHECK(QString::fromUtf8(editor.content()) == QStringLiteral("    value\n    "));

        editor.applyModelText("if x then");
        editor.send(SCI_GOTOPOS, static_cast<uptr_t>(editor.send(SCI_GETLENGTH)));
        key(&editor, Qt::Key_Return, Qt::NoModifier, QStringLiteral("\n"));
        CHECK(editor.send(SCI_GETLEXER) == SCLEX_LUA);
        CHECK(QString::fromUtf8(editor.content()) == QStringLiteral("if x then\n    "));

        // 括号自动闭合（对位 autoClosingBrackets）：输入开括号补配对、光标留中间；
        // 输入已存在的闭括号只越过；选区非空时用括号包裹。
        editor.applyModelText(QByteArray());
        editor.send(SCI_GOTOPOS, 0);
        key(&editor, 0, Qt::NoModifier, QStringLiteral("("));
        CHECK(QString::fromUtf8(editor.content()) == QStringLiteral("()"));
        CHECK(editor.send(SCI_GETCURRENTPOS) == 1);
        key(&editor, 0, Qt::NoModifier, QStringLiteral("q"));
        key(&editor, 0, Qt::NoModifier, QStringLiteral(")"));
        CHECK(QString::fromUtf8(editor.content()) == QStringLiteral("(q)"));

        editor.applyModelText("abc");
        editor.setSelection(nextpilot::plotscope::editor::core::Selection(1, 1, 1, 4));
        key(&editor, 0, Qt::NoModifier, QStringLiteral("["));
        CHECK(QString::fromUtf8(editor.content()) == QStringLiteral("[abc]"));
    }

    // 编辑器选型（对位基准三档）：内置文本编辑器是 builtin 兜底，Scintilla 与 Lua 编辑器
    // 同为 default，先声明的 default 命中即用——所以 .py/.lua 都落到 Scintilla。
    workbench::EditorResolverService resolver;
    workbench::IExtensionContributions builtin;
    workbench::IWebviewEditor textEditor;
    textEditor.viewType = QStringLiteral("workbench.editor.text");
    workbench::ContributedEditorSelector textSel;
    textSel.mime = QStringLiteral("text/plain");
    textEditor.selector.append(textSel);
    textEditor.priority = QStringLiteral("builtin");
    builtin.customEditors.append(textEditor);
    resolver.declare(builtin, QStringLiteral("core.workbench.files"));

    workbench::IExtensionContributions doc;
    workbench::IWebviewEditor scintillaEditor;
    scintillaEditor.viewType = QStringLiteral("editor.scintilla");
    workbench::ContributedEditorSelector pySel;
    pySel.filenamePattern = QStringLiteral("*.py");
    scintillaEditor.selector.append(pySel);
    workbench::ContributedEditorSelector sciLuaSel;
    sciLuaSel.filenamePattern = QStringLiteral("*.lua");
    scintillaEditor.selector.append(sciLuaSel);
    scintillaEditor.priority = QStringLiteral("default");
    doc.customEditors.append(scintillaEditor);
    workbench::IWebviewEditor luaEditor;
    luaEditor.viewType = QStringLiteral("editor.lua");
    workbench::ContributedEditorSelector luaSel;
    luaSel.filenamePattern = QStringLiteral("*.lua");
    luaEditor.selector.append(luaSel);
    luaEditor.priority = QStringLiteral("default");
    doc.customEditors.append(luaEditor);
    CHECK(resolver.validate(doc, QStringLiteral("core.scintillaEditor")));
    resolver.declare(doc, QStringLiteral("core.scintillaEditor"));

    // 注册 provider（resolveEditor 只认已注册 provider 的声明，不看 canOpen）。
    workbench::files::TextFileEditor resolverProvider(nullptr, nullptr, nullptr, nullptr, scintillaLanguages());
    auto registration = resolver.registerEditor(QStringLiteral("editor.scintilla"), &resolverProvider,
                                                QStringLiteral("core.scintillaEditor"));
    CHECK(registration != nullptr);
    // Lua 编辑器只需占位 provider 让 resolveEditor 认它（canOpen 恒真）。
    struct AnyProvider : workbench::CustomTextEditorProvider
    {
        bool canOpen(const workbench::IResourceEditorInput &) const override { return true; }
        QWidget *createEditor(const workbench::IResourceEditorInput &, QWidget *) override { return nullptr; }
    } anyProvider;
    CHECK(resolver.registerEditor(QStringLiteral("editor.lua"), &anyProvider, QStringLiteral("core.scintillaEditor")) !=
          nullptr);

    workbench::IResourceEditorInput pyRef{QStringLiteral("x.py"), QStringLiteral("text/plain"), QStringLiteral("x.py")};
    CHECK(resolver.resolveEditor(pyRef) == QStringLiteral("editor.scintilla"));
    CHECK(resolver.resolveEditor(luaRef) == QStringLiteral("editor.scintilla"));

    // 多视图双向同步（同文档多视图写死 150ms 防抖）：同一资源两个视图，
    // 编辑其中一个，防抖到点后另一个须对齐到共享模型，且选区/undo 保留。
    {
        QTemporaryDir syncDir;
        CHECK(syncDir.isValid());
        const QString syncPath = syncDir.path() + QStringLiteral("/sync.lua");
        {
            QFile f(syncPath);
            CHECK(f.open(QIODevice::WriteOnly));
            CHECK(f.write("local a = 1\n") > 0);
        }
        workbench::IResourceEditorInput syncRef{syncPath, QStringLiteral("text/plain"), QStringLiteral("sync.lua")};
        workbench::files::TextFileEditor syncProvider(nullptr, nullptr, nullptr, nullptr, scintillaLanguages());
        auto shared = syncProvider.createInput(syncRef);
        auto *view1 =
            static_cast<scintillaeditor::ScintillaEditorWidget *>(syncProvider.createView(shared, syncRef, nullptr));
        auto *view2 =
            static_cast<scintillaeditor::ScintillaEditorWidget *>(syncProvider.createView(shared, syncRef, nullptr));
        CHECK(view1 != nullptr && view2 != nullptr);
        // view2 设一个选区，验证同步后保留。
        view2->send(SCI_SETSELECTIONSTART, 3);
        view2->send(SCI_SETSELECTIONEND, 7);
        // 编辑 view1：在末尾插入文本（真实编辑路径）触发 savePointChanged → dirty → syncViews。
        const QByteArray appended = "local b = 2\n";
        const sptr_t end = view1->send(SCI_GETLENGTH);
        view1->send(SCI_INSERTTEXT, static_cast<uptr_t>(end), reinterpret_cast<sptr_t>(appended.constData()));
        const QByteArray edited = view1->content();
        // 等 250ms 让防抖到点。
        QEventLoop loop;
        QTimer::singleShot(250, &loop, &QEventLoop::quit);
        loop.exec();
        // view2 内容须与模型一致（view1 的编辑内容）。
        CHECK(view2->content() == edited);
        // view2 选区须保留在 (3,7)。
        CHECK(view2->send(SCI_GETSELECTIONSTART) == 3);
        CHECK(view2->send(SCI_GETSELECTIONEND) == 7);
        delete view1;
        delete view2;
    }

    // 查找/替换（对位 VSCode FindController）：find 选中、matchesCount 计数、replaceAll 全量替换。
    {
        QTemporaryDir findDir;
        CHECK(findDir.isValid());
        const QString findPath = findDir.path() + QStringLiteral("/find.lua");
        {
            QFile f(findPath);
            CHECK(f.open(QIODevice::WriteOnly));
            CHECK(f.write("local a = 1\nlocal b = 2\n") > 0);
        }
        workbench::IResourceEditorInput findRef{findPath, QStringLiteral("text/plain"), QStringLiteral("find.lua")};
        scintillaeditor::ScintillaEditorWidget editor(nullptr, findRef, nullptr, scintillaLanguages());
        CHECK(editor.matchesCount(QStringLiteral("local"), 0) == 2);
        CHECK(editor.find(QStringLiteral("local"), false, 0));
        CHECK(editor.selectedText() == QStringLiteral("local"));
        // B3 回归：previous 必须真正向后搜索。光标置于文末，previous 应命中第二行(12)、
        // 再 previous 命中第一行(0)；先前版本只换起点仍向前，会错误地继续往后/回绕。
        editor.send(SCI_GOTOPOS, editor.send(SCI_GETLENGTH));
        CHECK(editor.find(QStringLiteral("local"), true, 0));
        CHECK(editor.send(SCI_GETANCHOR) == 12);
        CHECK(editor.find(QStringLiteral("local"), true, 0));
        CHECK(editor.send(SCI_GETANCHOR) == 0);
        CHECK(editor.replaceAll(QStringLiteral("local"), QStringLiteral("global"), 0) == 2);
        CHECK(editor.content() == QByteArray("global a = 1\nglobal b = 2\n"));
        CHECK(editor.matchesCount(QStringLiteral("local"), 0) == 0);
        // 大小写敏感：SCFIND_MATCHCASE 下 "GLOBAL" 不匹配 "global"。
        CHECK(editor.matchesCount(QStringLiteral("GLOBAL"), SCFIND_MATCHCASE) == 0);
        CHECK(editor.matchesCount(QStringLiteral("GLOBAL"), 0) == 2);
        // F6 正则开关（对位 VSCode findInput RegexToggle / isRegex）：此时文档已是
        // "global a = 1\nglobal b = 2\n"，SCFIND_REGEXP 下 "g.obal" 通配命中两个 "global"；
        // 非正则模式按字面量 "g.obal" 不命中。
        CHECK(editor.matchesCount(QStringLiteral("g.obal"), 0) == 0);
        CHECK(editor.matchesCount(QStringLiteral("g.obal"), SCFIND_REGEXP) == 2);
        CHECK(editor.find(QStringLiteral("g.obal"), false, SCFIND_REGEXP));
        CHECK(editor.selectedText() == QStringLiteral("global"));
    }

    // F6 "在选中内容中查找"（对位 VSCode FindState.searchScope）：find/matchesCount/
    // replaceAll 的 scope 参数把搜索限定在 [start,end) 字节区间，回绕不越界。
    {
        QTemporaryDir scopeDir;
        CHECK(scopeDir.isValid());
        const QString scopePath = scopeDir.path() + QStringLiteral("/scope.lua");
        {
            QFile f(scopePath);
            CHECK(f.open(QIODevice::WriteOnly));
            CHECK(f.write("local a = 1\nlocal b = 2\n") > 0);
        }
        workbench::IResourceEditorInput ref{scopePath, QStringLiteral("text/plain"), QStringLiteral("scope.lua")};
        scintillaeditor::ScintillaEditorWidget editor(nullptr, ref, nullptr, scintillaLanguages());
        const int firstLineEnd = 12; // "local a = 1\n" 长度
        CHECK(editor.matchesCount(QStringLiteral("local"), 0) == 2);
        // 仅第一行区间：1 处；仅第二行区间：1 处。
        CHECK(editor.matchesCount(QStringLiteral("local"), 0, 0, firstLineEnd) == 1);
        CHECK(editor.matchesCount(QStringLiteral("local"), 0, firstLineEnd, 24) == 1);
        // find 命中落在 scope 内；下一行同词在 scope 外时回绕仍回到 scope 内命中。
        CHECK(editor.find(QStringLiteral("local"), false, 0, firstLineEnd, 24));
        CHECK(editor.send(SCI_GETANCHOR) == 12);
        CHECK(editor.find(QStringLiteral("local"), false, 0, firstLineEnd, 24));
        CHECK(editor.send(SCI_GETANCHOR) == 12); // 回绕到 scope 内同一处
        // scope 模式 replaceAll 只替换区间内匹配，区间外保持原样。
        CHECK(editor.replaceAll(QStringLiteral("local"), QStringLiteral("XY"), 0, 0, firstLineEnd) == 1);
        CHECK(editor.content() == QByteArray("XY a = 1\nlocal b = 2\n"));
    }

    // Ctrl+F / Ctrl+H 对位 VSCode 两条独立命令（findModel.ts FIND_IDS）：
    // actions.find 与 editor.action.startFindReplaceAction 都须由 contribution 注册，dispose 对称撤销。
    // 键位是 workbench 默认表的数据声明，见 workbench.cpp kDefaults（Ctrl+H → 后者）。
    {
        auto collection = std::make_shared<instantiation::ServiceCollection>();
        workbench::EditorResolverService resolver;
        FakeThemeService theme;
        FakeStatusbarService statusbar;
        collection->set(workbench::Extensions::EditorResolverService, &resolver);
        collection->set(workbench::Extensions::ThemeService, static_cast<workbench::IThemeService *>(&theme));
        collection->set(workbench::Extensions::StatusbarService,
                        static_cast<workbench::IStatusbarService *>(&statusbar));
        instantiation::InstantiationService services(collection);

        const QString findId = QStringLiteral("actions.find");
        const QString replaceId = QStringLiteral("editor.action.startFindReplaceAction");
        const bool findBefore = commands::commandsRegistry().hasHandler(findId);
        const bool replaceBefore = commands::commandsRegistry().hasHandler(replaceId);
        {
            workbench::files::FilesContribution contribution(services.accessor());
            CHECK(commands::commandsRegistry().hasHandler(findId));
            CHECK(commands::commandsRegistry().hasHandler(replaceId));
            contribution.dispose();
            // IDisposable 必须显式 dispose() 才触发撤销 lambda；reset() 只 delete。
            CHECK(commands::commandsRegistry().hasHandler(findId) == findBefore);
            CHECK(commands::commandsRegistry().hasHandler(replaceId) == replaceBefore);
        }
    }

    // GUI 冒烟（铁律：改 UI 做冒烟）：Ctrl+H 全链路——命令执行 → handler 的 hasModel 判断
    // → revealFind(true) → 查找浮层可见且替换行展开。QAction→命令的键位映射属 workbench
    // 通用机制（Ctrl+F 既有使用已证明），此处验证业务链路与浮层呈现，不依赖 Xvfb 坐标。
    {
        QTemporaryDir guiDir;
        CHECK(guiDir.isValid());
        const QString guiPath = guiDir.path() + QStringLiteral("/gui.lua");
        {
            QFile f(guiPath);
            CHECK(f.open(QIODevice::WriteOnly));
            CHECK(f.write("local a = 1\n") > 0);
        }
        auto collection = std::make_shared<instantiation::ServiceCollection>();
        workbench::EditorResolverService resolver;
        FakeThemeService theme;
        FakeStatusbarService statusbar;
        collection->set(workbench::Extensions::EditorResolverService, &resolver);
        collection->set(workbench::Extensions::ThemeService, static_cast<workbench::IThemeService *>(&theme));
        collection->set(workbench::Extensions::StatusbarService,
                        static_cast<workbench::IStatusbarService *>(&statusbar));
        instantiation::InstantiationService services(collection);

        workbench::IResourceEditorInput guiRef{guiPath, QStringLiteral("text/plain"), QStringLiteral("gui.lua")};
        scintillaeditor::ScintillaEditorWidget editor(nullptr, guiRef, nullptr, scintillaLanguages());
        CHECK(editor.hasModel());
        editor.show();
        editor.setFocus();
        QApplication::processEvents();
        CHECK(QApplication::focusWidget() == &editor);

        workbench::files::FilesContribution contribution(services.accessor());
        QString cmdError;
        CHECK(commands::commandsRegistry().execute(QStringLiteral("editor.action.startFindReplaceAction"), &cmdError));
        QApplication::processEvents();

        QWidget *findWidget = editor.findChild<QWidget *>(QStringLiteral("editor.scintilla.findWidget"));
        CHECK(findWidget != nullptr);
        CHECK(findWidget->isVisible());
        QWidget *replaceLine = editor.findChild<QWidget *>(QStringLiteral("editor.scintilla.findWidget.replace"));
        CHECK(replaceLine != nullptr);
        CHECK(replaceLine->isVisible());
        contribution.dispose();
    }

    // 状态栏 Ln/Col（对位 VSCode 光标位置项）：widget 构造推初始位置，光标移动再推新位置。
    // 条目声明归 contribution；这里只验证 widget 走 IStatusbarService::updateEntry 推运行态文案。
    {
        QTemporaryDir sbDir;
        CHECK(sbDir.isValid());
        const QString sbPath = sbDir.path() + QStringLiteral("/status.lua");
        {
            QFile f(sbPath);
            CHECK(f.open(QIODevice::WriteOnly));
            CHECK(f.write("local x = 1\nlocal y = 2\n") > 0);
        }
        FakeStatusbarService sb;
        FakeThemeService sbTheme;
        workbench::IResourceEditorInput sbRef{sbPath, QStringLiteral("text/plain"), QStringLiteral("status.lua")};
        scintillaeditor::ScintillaEditorWidget editor(&sbTheme, sbRef, nullptr, scintillaLanguages());
        wireStatusbar(editor, &sb);
        // 构造时 updateCursorStatus：光标在 (0,0) → status.editor.selection 推 Ln 1, Col 1
        // （对位基准 editorStatus.ts 的同名项，不再有自创 editor.scintilla.cursor）。
        CHECK(sb.m_updateCount > 0);
        CHECK(sb.m_lastId == QStringLiteral("status.editor.selection"));
        CHECK(sb.m_lastText == QStringLiteral("Ln 1, Col 1"));
        // 移到第二行 "local y = 2" 的 'y'（绝对 offset = 12 + 6 = 18）→ Ln 2, Col 7。
        // SCI_GOTOPOS 触发 Scintilla 的 UpdateUi 通知 → updateUi 信号 → updateCursorStatus。
        editor.send(SCI_GOTOPOS, 18);
        QApplication::processEvents();
        CHECK(sb.m_lastText == QStringLiteral("Ln 2, Col 7"));

        // 回归：文件信息项 status.editor.info 必须随内容变化实时推送。
        CHECK(sb.m_entries.contains(QStringLiteral("status.editor.info")));
        // "local x = 1\nlocal y = 2\n" → 末尾换行后 Scintilla/VSCode 均计为 3 行。
        CHECK(sb.m_entries.value(QStringLiteral("status.editor.info")).contains(QStringLiteral("3 lines")));
        CHECK(sb.m_entries.value(QStringLiteral("status.editor.info")).contains(QStringLiteral("characters")));
    }

    // 文件外部变更提示（对位 VSCode TextFileEditor.onDidFilesChange）：
    // 外部改写磁盘 → flash 提示；自身 save 写盘 → 不误报。
    {
        QTemporaryDir watchDir;
        CHECK(watchDir.isValid());
        const QString watchPath = watchDir.path() + QStringLiteral("/watch.lua");
        {
            QFile f(watchPath);
            CHECK(f.open(QIODevice::WriteOnly));
            CHECK(f.write("local x = 1\n") > 0);
        }
        FakeStatusbarService sb;
        FakeThemeService watchTheme;
        workbench::IResourceEditorInput watchRef{watchPath, QStringLiteral("text/plain"), QStringLiteral("watch.lua")};
        scintillaeditor::ScintillaEditorWidget editor(&watchTheme, watchRef, nullptr, scintillaLanguages());
        wireStatusbar(editor, &sb);

        // 自身保存：不产生"外部变更"提示。
        CHECK(editor.save());
        QEventLoop loop;
        QTimer::singleShot(200, &loop, &QEventLoop::quit);
        loop.exec();
        CHECK(sb.m_flashCount == 0);

        // 外部改写磁盘：应触发 flash 提示。
        {
            QFile f(watchPath);
            CHECK(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
            CHECK(f.write("local x = 999\n") > 0);
        }
        // 外部写盘的 fileChanged 是异步的：QFileSystemWatcher 在 macOS 走 FSEvents，
        // 事件投递延迟不固定，固定 300ms 在慢 runner 上会漏报（flaky）。
        // 按 test_file_explorer 的宽限期写法轮询到条件成立；超时仍走下面的原断言。
        QElapsedTimer flashWait;
        flashWait.start();
        while (flashWait.elapsed() < 2000 && sb.m_flashCount < 1)
        {
            QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
            // 让出 CPU：队列空时 processEvents 立即返回，不加延时就是忙等空转。
            // 与 test_vscode_contracts.cpp 的 processEvents + msleep(10) 写法一致。
            QThread::msleep(10);
        }
        CHECK(sb.m_flashCount >= 1);
        CHECK(sb.m_flashText.contains(QStringLiteral("watch.lua")));
    }

    // 外部变更经 IFileService 契约消费（对位 VSCode TextFileEditor.onDidFilesChange）：
    // 注入 FileService 后，widget 走 watch/onDidFilesChange 而非自管 QFileSystemWatcher。
    {
        QTemporaryDir watchDir;
        CHECK(watchDir.isValid());
        const QString watchPath = watchDir.path() + QStringLiteral("/contract_watch.lua");
        {
            QFile f(watchPath);
            CHECK(f.open(QIODevice::WriteOnly));
            CHECK(f.write("local x = 1\n") > 0);
        }
        files::FileService fileService;
        int serviceChanges = 0;
        auto svcSub = fileService.onDidFilesChange()([&](const files::FileChangesEvent &) { ++serviceChanges; });

        FakeStatusbarService sb;
        FakeThemeService watchTheme;
        workbench::IResourceEditorInput watchRef{watchPath, QStringLiteral("text/plain"),
                                                 QStringLiteral("contract_watch.lua")};
        scintillaeditor::ScintillaEditorWidget editor(&watchTheme, watchRef, nullptr, scintillaLanguages());
        wireStatusbar(editor, &sb);
        editor.setFileService(&fileService);

        // 等待 watcher 句柄建立：setFileService→installFileWatch 里 QFileSystemWatcher.addPath
        // 需要事件循环跑一圈才真正挂上。Windows CI 上若紧接着写盘，fileChanged 会丢失，
        // 导致 serviceChanges/flashCount 恒为 0（历史 Windows job 间歇红灯的根因）。
        // 与上方自管 watcher 用例一致，先给一次事件循环预热。
        QEventLoop warmup;
        QTimer::singleShot(200, &warmup, &QEventLoop::quit);
        warmup.exec();

        // 外部改写：IFileService.watch 感知 → onDidFilesChange → widget flash。
        {
            QFile f(watchPath);
            CHECK(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
            CHECK(f.write("local x = 777\n") > 0);
        }
        QElapsedTimer flashWait;
        flashWait.start();
        bool retried = false;
        while (flashWait.elapsed() < 2000 && (sb.m_flashCount < 1 || serviceChanges < 1))
        {
            // 慢 runner / Windows 上首次 fileChanged 偶发丢失：等待过半仍无事件时再写一次，
            // 触发第二次 fileChanged，消除 flaky（不改生产逻辑，只提高测试鲁棒性）。
            if (!retried && flashWait.elapsed() >= 1000)
            {
                retried = true;
                QFile retry(watchPath);
                if (retry.open(QIODevice::WriteOnly | QIODevice::Append))
                    retry.write("local x = 888\n");
            }
            QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
            // 让出 CPU：队列空时 processEvents 立即返回，不加延时就是忙等空转。
            // 与 test_vscode_contracts.cpp 的 processEvents + msleep(10) 写法一致。
            QThread::msleep(10);
        }
        CHECK(serviceChanges >= 1);  // 契约事件面真实发出
        CHECK(sb.m_flashCount >= 1); // widget 经契约消费并提示
        CHECK(sb.m_flashText.contains(QStringLiteral("contract_watch.lua")));
        svcSub->dispose();
    }

    // 编辑区正文右键（对位 VSCode editor.onContextMenu → MenuId.EditorContext）：
    // 这是迁移回归守卫——旧 TextEditor 由 textFileEditorFallbackContribution 注入 handler，
    // 新 Scintilla 必须重建同一条链。端到端验证：contribution 注入 fake ContextMenuService →
    // provider 下发 widget → 正文 QContextMenuEvent → service 收到 EditorContext delegate。
    {
        // 捕获菜单调用的 fake service（对位 IContextMenuService 两个 delegate 重载）。
        struct FakeContextMenuService final : workbench::IContextMenuService
        {
            int menuCalls = 0;
            int directCalls = 0;
            QString lastMenuId;
            QRect lastAnchor;
            void showContextMenu(const workbench::IContextMenuDelegate &) override { ++directCalls; }
            void showContextMenu(const workbench::IContextMenuMenuDelegate &d) override
            {
                ++menuCalls;
                lastMenuId = d.menuId();
                lastAnchor = d.getAnchor();
            }
            foundation::Event<void> onDidShowContextMenu() override { return foundation::eventNoneVoid(); }
            foundation::Event<void> onDidHideContextMenu() override { return foundation::eventNoneVoid(); }
        } fakeMenu;

        QTemporaryDir ctxDir;
        CHECK(ctxDir.isValid());
        const QString ctxPath = ctxDir.path() + QStringLiteral("/ctx.lua");
        {
            QFile f(ctxPath);
            CHECK(f.open(QIODevice::WriteOnly));
            CHECK(f.write("local a = 1\n") > 0);
        }

        auto collection = std::make_shared<instantiation::ServiceCollection>();
        workbench::EditorResolverService resolver;
        FakeThemeService ctxTheme;
        FakeStatusbarService ctxStatusbar;
        collection->set(workbench::Extensions::EditorResolverService, &resolver);
        collection->set(workbench::Extensions::ThemeService, static_cast<workbench::IThemeService *>(&ctxTheme));
        collection->set(workbench::Extensions::StatusbarService,
                        static_cast<workbench::IStatusbarService *>(&ctxStatusbar));
        collection->set(workbench::Extensions::ContextMenuService,
                        static_cast<workbench::IContextMenuService *>(&fakeMenu));
        instantiation::InstantiationService services(collection);

        {
            workbench::files::FilesContribution contribution(services.accessor());
            auto *provider =
                dynamic_cast<workbench::files::TextFileEditor *>(resolver.providerFor(QStringLiteral("default")));
            REQUIRE(provider != nullptr);

            workbench::IResourceEditorInput ctxRef{ctxPath, QStringLiteral("text/plain"), QStringLiteral("ctx.lua")};
            QWidget host;
            auto *editor = static_cast<scintillaeditor::ScintillaEditorWidget *>(provider->createEditor(ctxRef, &host));
            REQUIRE(editor != nullptr);
            editor->show();

            const QPoint global(120, 90);
            // 正文右键入口（对位 VSCode contextmenu.ts:145 public showContextMenu）：
            // widget.showEditorContextMenu → handler → service.showContextMenu(EditorContext)。
            // contextMenuEvent 也走同一入口（真实鼠标右键由 Qt 投递到 viewport，故测试直接调 public 入口）。
            editor->showEditorContextMenu(global);
            CHECK(fakeMenu.menuCalls == 1);
            CHECK(fakeMenu.directCalls == 0);
            CHECK(fakeMenu.lastMenuId == workbench::MenuId::editorContext());
            CHECK(fakeMenu.lastAnchor == QRect(global, QSize(1, 1)));
            // editorWritable 键（剪贴命令 when 前置）已在右键时置位。
            CHECK(commands::contextKeyService().getValue(QStringLiteral("editorWritable")).toBool());

            // dispose 后 provider 撤销：无悬挂 handler（IDisposable 需显式 dispose）。
            contribution.dispose();
            CHECK(resolver.providerFor(QStringLiteral("default")) == nullptr);
        }
    }

    std::printf("[scintilla-editor] all checks passed\n");
}

// 生产工作副本链路：真实 provider 的 ScintillaEditorInput 实现 IWorkingCopy，
// createInput 时登记到 WorkingCopyService，workingCopyFor 按资源读回；不再只有 FakeWorkingCopy。
// 对位基准 TextFileWorkingCopy + IWorkingCopyService.registerWorkingCopy。
TEST_CASE("scintilla working copy: 生产链路登记/读回/回填/撤销")
{
    using namespace nextpilot::plotscope;
    auto &wcService = workbench::WorkingCopyService::instance();

    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString path = dir.path() + QStringLiteral("/wc.lua");
    {
        QFile f(path);
        REQUIRE(f.open(QIODevice::WriteOnly));
        REQUIRE(f.write("local x = 1\n") > 0);
    }
    const workbench::IResourceEditorInput ref{path, QStringLiteral("text/plain"), QStringLiteral("wc.lua")};

    const workbench::IWorkingCopyIdentifier id{QStringLiteral("default"), path};
    CHECK(!wcService.has(id)); // 唯一路径，避免与单例里其它测试的登记冲突

    workbench::IWorkingCopy *wc = nullptr;
    {
        workbench::files::TextFileEditor provider(nullptr, nullptr, nullptr, nullptr, scintillaLanguages());
        auto input = provider.createInput(ref);
        REQUIRE(input != nullptr);

        // 真实工作副本读回（workingCopyFor → inputFor），不再是 nullptr 死链。
        wc = provider.workingCopyFor(ref);
        REQUIRE(wc != nullptr);
        CHECK(wc == dynamic_cast<workbench::IWorkingCopy *>(input.get()));
        CHECK(wc->identifier() == id);
        CHECK(wc->name() == QStringLiteral("wc.lua"));
        CHECK(!wc->isDirty());
        CHECK(wc->backupContent() == QByteArray("local x = 1\n"));
        // 生产登记已生效：服务能按 identifier 命中真实工作副本。
        CHECK(wcService.has(id));
        CHECK(wcService.get(id) == wc);

        // 崩溃恢复回填：applyBackupContent 写回模型并标脏，backupContent 读到恢复内容。
        const QByteArray recovered = "local x = 2\nrecovered\n";
        CHECK(wc->applyBackupContent(recovered));
        CHECK(wc->isDirty());
        CHECK(wc->backupContent() == recovered);

        // 保存后 service 收到 didSave（这里只核标记与内容，didSave 由 save 链路驱动）。
        CHECK(input->save());
        CHECK(!wc->isDirty());
    }
    // provider 析构 → input 析构 → IDisposable.dispose() → 登记撤销，服务不持有悬垂指针。
    CHECK(!wcService.has(id));
}

// editor.lineNumbers 四模式（对位 VSCode lineNumbers.ts:111-142）。
TEST_CASE("scintilla editor: line numbers off/on/relative/interval")
{
    using namespace nextpilot::plotscope::scintillaeditor;
    // 纯逻辑层：四档行号文本（对位 lineNumbers.ts:111 _getLineRenderLineNumber）。
    using nextpilot::plotscope::editor::getLineRenderLineNumber;
    using nextpilot::plotscope::editor::config::EditorRenderLineNumbersOption;
    using nextpilot::plotscope::editor::config::RenderLineNumbersType;
    const auto options = [](RenderLineNumbersType type) {
        auto value = std::any_cast<editor::config::InternalEditorRenderLineNumbersOptions>(
            EditorRenderLineNumbersOption{}.defaultValue());
        value.renderType = type;
        return value;
    };
    const auto validated = [](const QString &text) {
        return EditorRenderLineNumbersOption::validate(editor::config::LineNumbersType(text));
    };
    // Off 档不进 _getLineRenderLineNumber（基准 prepareRender 直接 _renderResult = null，
    // lineNumbers.ts:144-148），该函数无 Off 分支；Off 的承载效果由下方 margin 宽度用例覆盖。
    CHECK(getLineRenderLineNumber(options(RenderLineNumbersType::On), 3, 1, 5) == QStringLiteral("3"));
    // relative：当前行显示绝对行号，其余显示与光标的距离。
    CHECK(getLineRenderLineNumber(options(RenderLineNumbersType::Relative), 3, 3, 5) == QStringLiteral("3"));
    CHECK(getLineRenderLineNumber(options(RenderLineNumbersType::Relative), 1, 3, 5) == QStringLiteral("2"));
    CHECK(getLineRenderLineNumber(options(RenderLineNumbersType::Relative), 5, 3, 5) == QStringLiteral("2"));
    // interval：当前行、10 倍数行、末行显示；其余空。
    CHECK(getLineRenderLineNumber(options(RenderLineNumbersType::Interval), 10, 3, 12) == QStringLiteral("10"));
    CHECK(getLineRenderLineNumber(options(RenderLineNumbersType::Interval), 12, 3, 12) == QStringLiteral("12"));
    CHECK(getLineRenderLineNumber(options(RenderLineNumbersType::Interval), 3, 3, 12) == QStringLiteral("3"));
    CHECK(getLineRenderLineNumber(options(RenderLineNumbersType::Interval), 4, 3, 12) == QString());
    // 取值解析（对位 editorOptions.ts:4046 validate + :4034 enum 白名单）：
    // 四档字符串各归其档；白名单外按未设置处理 → 默认 On（基准 options schema 丢弃该值）。
    CHECK(validated(QStringLiteral("off")).renderType == RenderLineNumbersType::Off);
    CHECK(validated(QStringLiteral("relative")).renderType == RenderLineNumbersType::Relative);
    CHECK(validated(QStringLiteral("interval")).renderType == RenderLineNumbersType::Interval);
    CHECK(validated(QStringLiteral("on")).renderType == RenderLineNumbersType::On);
    CHECK(!EditorRenderLineNumbersOption::enumValues().contains(QStringLiteral("bogus")));
    CHECK(std::any_cast<editor::config::InternalEditorRenderLineNumbersOptions>(
              EditorRenderLineNumbersOption{}.defaultValue())
              .renderType == RenderLineNumbersType::On);

    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication app(_argc, _argv);

    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString path = dir.path() + QStringLiteral("/lines.lua");
    {
        QFile f(path);
        REQUIRE(f.open(QIODevice::WriteOnly));
        f.write("a\nb\nc\nd\ne\n");
    }
    workbench::IResourceEditorInput ref{path, QStringLiteral("text/plain"), QStringLiteral("lines.lua")};
    scintillaeditor::ScintillaEditorWidget editor(nullptr, ref, nullptr, scintillaLanguages());
    // 承载层内部接口入参：对位 LineNumbersOverlay 持有的 InternalEditorRenderLineNumbersOptions。
    const auto renderOptions = [](editor::config::RenderLineNumbersType type) {
        editor::config::InternalEditorRenderLineNumbersOptions value;
        value.renderType = type;
        return value;
    };
    CHECK(editor.send(SCI_GETLINECOUNT) == 6);
    // 默认 on：原生绝对行号 margin。
    CHECK(editor.send(SCI_GETMARGINTYPEN, 0) == SC_MARGIN_NUMBER);
    CHECK(editor.renderLineNumbers().renderType == RenderLineNumbersType::On);
    // off：margin 宽度归零。
    editor.setRenderLineNumbers(renderOptions(RenderLineNumbersType::Off));
    CHECK(editor.send(SCI_GETMARGINWIDTHN, 0) == 0);
    CHECK(editor.renderLineNumbers().renderType == RenderLineNumbersType::Off);
    // relative：切 SC_MARGIN_TEXT 并写入逐行文本（当前行 1 → 绝对号 "1"，第 2 行 → "1"）。
    editor.setRenderLineNumbers(renderOptions(RenderLineNumbersType::Relative));
    CHECK(editor.send(SCI_GETMARGINTYPEN, 0) == SC_MARGIN_TEXT);
    CHECK(editor.send(SCI_GETMARGINWIDTHN, 0) == 42);
    char buf[32] = {0};
    editor.send(SCI_MARGINGETTEXT, 0, reinterpret_cast<sptr_t>(buf));
    CHECK(QString::fromUtf8(buf) == QStringLiteral("1"));
    editor.send(SCI_MARGINGETTEXT, 1, reinterpret_cast<sptr_t>(buf));
    CHECK(QString::fromUtf8(buf) == QStringLiteral("1"));
    // interval：切回文本 margin，10 倍数与末行显示。
    editor.setRenderLineNumbers(renderOptions(RenderLineNumbersType::Interval));
    CHECK(editor.send(SCI_GETMARGINTYPEN, 0) == SC_MARGIN_TEXT);
    // on：恢复原生绝对行号。
    editor.setRenderLineNumbers(renderOptions(RenderLineNumbersType::On));
    CHECK(editor.send(SCI_GETMARGINTYPEN, 0) == SC_MARGIN_NUMBER);
    CHECK(editor.send(SCI_GETMARGINWIDTHN, 0) == 42);
}

// editorReadonly 上下文键（对位 codeEditorWidget.ts:2237/2266 写、editorContextKeys.ts:27 定义、
// insertFinalNewLine.ts:21 以 EditorContextKeys.writable 读）。
TEST_CASE("scintilla editor: editorReadonly context key follows readOnly option")
{
    using namespace nextpilot::plotscope::scintillaeditor;
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication app(_argc, _argv);

    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("readonly.txt"));
    {
        QFile f(path);
        REQUIRE(f.open(QIODevice::WriteOnly));
        f.write("a\nb\n");
    }
    workbench::IResourceEditorInput ref{path, QStringLiteral("text/plain"), QStringLiteral("readonly.txt")};
    ScintillaEditorWidget editor(nullptr, ref, nullptr, scintillaLanguages());
    // 默认非只读：键值 false，writable 谓词为真。
    CHECK(!editor::editorReadonlyKey().getValue(nextpilot::plotscope::commands::contextKeyService()));
    // updateOptions(readOnly=true) → 键值随 computed options 置 true（对位 :2266）。
    editor::config::IEditorOptions opts;
    opts.readOnly = true;
    editor.updateOptions(opts);
    CHECK(editor::editorReadonlyKey().getValue(nextpilot::plotscope::commands::contextKeyService()));
    // 回退 false 后键值复位。
    opts.readOnly = false;
    editor.updateOptions(opts);
    CHECK(!editor::editorReadonlyKey().getValue(nextpilot::plotscope::commands::contextKeyService()));
}

// 括号对彩色化（对位 VSCode colorizedBracketPairsDecorationProvider）。
TEST_CASE("scintilla editor: bracket pair colorization")
{
    using namespace nextpilot::plotscope::editor;
    using namespace nextpilot::plotscope::scintillaeditor;
    // 逻辑层：共享色池按嵌套栈深度计 level。
    {
        const QByteArray text("([{}])");
        const QVector<BracketSpan> spans = computeBracketSpans(text, false);
        REQUIRE(spans.size() == 6);
        CHECK(spans[0].level == 0); // (
        CHECK(spans[1].level == 1); // [
        CHECK(spans[2].level == 2); // {
        CHECK(spans[3].level == 2); // }
        CHECK(spans[4].level == 1); // ]
        CHECK(spans[5].level == 0); // )
        for (const BracketSpan &s : spans)
            CHECK(!s.unmatched);
    }
    // 独立池：每类括号单独计层级 → ([{}]) 四类各首次出现，level 全 0。
    {
        const QByteArray text("([{}])");
        const QVector<BracketSpan> spans = computeBracketSpans(text, true);
        REQUIRE(spans.size() == 6);
        for (const BracketSpan &s : spans)
            CHECK(s.level == 0);
    }
    // 独立池：同类嵌套仍递增 → (()) 的两层 () 分别 0/1。
    {
        const QByteArray text("(())");
        const QVector<BracketSpan> spans = computeBracketSpans(text, true);
        REQUIRE(spans.size() == 4);
        CHECK(spans[0].level == 0);
        CHECK(spans[1].level == 1);
        CHECK(spans[2].level == 1);
        CHECK(spans[3].level == 0);
    }
    // 失配闭括号标 unmatched。
    {
        const QVector<BracketSpan> spans = computeBracketSpans(QByteArray("a)b"), false);
        REQUIRE(spans.size() == 1);
        CHECK(spans[0].unmatched);
        CHECK(spans[0].position == 1);
    }
    // 非括号字符不产跨度。
    CHECK(computeBracketSpans(QByteArray("abc < > 123"), false).isEmpty());

    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication app(_argc, _argv);

    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString path = dir.path() + QStringLiteral("/brackets.lua");
    {
        QFile f(path);
        REQUIRE(f.open(QIODevice::WriteOnly));
        f.write("((x))\n");
    }
    workbench::IResourceEditorInput ref{path, QStringLiteral("text/plain"), QStringLiteral("brackets.lua")};
    scintillaeditor::ScintillaEditorWidget editor(nullptr, ref, nullptr, scintillaLanguages());
    // 默认开启、共享池。
    CHECK(editor.isBracketColorizationEnabled());
    CHECK(!editor.isBracketIndependentPool());
    // ((x))：pos0/1 左括号(level0/1)、pos3/4 右括号(level1/0)，pos2=x，pos5=换行。
    // INDIC_TEXTFORE 下 indicator value = 前景色（>0），清除态为 0。
    CHECK(editor.send(SCI_INDICATORVALUEAT, 0, 0) > 0);  // 外层左括号 level0
    CHECK(editor.send(SCI_INDICATORVALUEAT, 1, 1) > 0);  // 内层左括号 level1
    CHECK(editor.send(SCI_INDICATORVALUEAT, 1, 3) > 0);  // 内层右括号 level1
    CHECK(editor.send(SCI_INDICATORVALUEAT, 0, 4) > 0);  // 外层右括号 level0
    CHECK(editor.send(SCI_INDICATORVALUEAT, 0, 2) == 0); // x 不着色
    // 关闭着色：清掉所有 indicator（value 归 0）。
    editor.setBracketColorization(false, false);
    CHECK(!editor.isBracketColorizationEnabled());
    for (int i = 0; i <= kBracketColorPoolSize; ++i)
        CHECK(editor.send(SCI_INDICATORVALUEAT, i, 0) == 0);
    // 重开 + 独立池。
    editor.setBracketColorization(true, true);
    CHECK(editor.isBracketColorizationEnabled());
    CHECK(editor.isBracketIndependentPool());

    // 偏差补正：色池取基准色值（无主题服务时回退 dark 默认不透明三色），
    // foreground4/5/6 透明被过滤 → 有效池 3 色（对位 colorizedBracketPairsDecorationProvider.ts）。
    editor.setBracketColorization(true, false); // 共享池
    CHECK(editor.send(SCI_INDICGETFORE, 0) == 0xFFD700);
    CHECK(editor.send(SCI_INDICGETFORE, 1) == 0xDA70D6);
    CHECK(editor.send(SCI_INDICGETFORE, 2) == 0x179FFF);
    // 错误色走独立 token（回退 #CCF21212，Qt #AARRGGBB → RGB 部分 0xF21212）。
    CHECK(editor.send(SCI_INDICGETFORE, kBracketColorPoolSize) == 0xF21212);

    // 4 层嵌套：第 4 层 level=3 → 3 % 3 = 0，循环回用 indicator 0 的第 1 色（对位基准动态色池）。
    const QString deepPath = dir.path() + QStringLiteral("/deep.lua");
    {
        QFile f(deepPath);
        REQUIRE(f.open(QIODevice::WriteOnly));
        f.write("((((x))))\n");
    }
    workbench::IResourceEditorInput deepRef{deepPath, QStringLiteral("text/plain"), QStringLiteral("deep.lua")};
    scintillaeditor::ScintillaEditorWidget deep(nullptr, deepRef, nullptr, scintillaLanguages());
    // pos0..3 为四层左括号（level 0/1/2/3），pos3 应落在 indicator 0（3%3）。
    CHECK(deep.send(SCI_INDICATORVALUEAT, 0, 0) > 0);  // level0 → 0
    CHECK(deep.send(SCI_INDICATORVALUEAT, 1, 1) > 0);  // level1 → 1
    CHECK(deep.send(SCI_INDICATORVALUEAT, 2, 2) > 0);  // level2 → 2
    CHECK(deep.send(SCI_INDICATORVALUEAT, 0, 3) > 0);  // level3 → 3%3=0（循环回用）
    CHECK(deep.send(SCI_INDICATORVALUEAT, 3, 3) == 0); // 不存在第 4 个有效色 indicator
}

// sticky scroll（对位 VSCode stickyScrollProvider.ts foldingProviderModel）。
TEST_CASE("scintilla editor: sticky scroll fold chain")
{
    using namespace nextpilot::plotscope::editor;
    using namespace nextpilot::plotscope::scintillaeditor;
    constexpr int HDR = 0x2000; // SC_FOLDLEVELHEADERFLAG
    const int L1 = 0x401 << 16; // 层级 1（base=0x400）
    const int L2 = 0x402 << 16;
    const int L3 = 0x403 << 16;
    // 行0=header L1, 行1=内容 L2, 行2=header L2, 行3/4=内容 L3。
    const QVector<int> levels = {L1 | HDR, L2, L2 | HDR, L3, L3};
    CHECK(foldLevelOf(L2 | HDR) == 0x402);
    CHECK(isFoldHeader(L2 | HDR));
    CHECK(!isFoldHeader(L2));
    // 首行=3（最内层内容）→ 链为 [行0, 行2]（从外到内）。
    const QVector<int> chain = computeStickyFoldLines(levels, 3, 5);
    REQUIRE(chain.size() == 2);
    CHECK(chain[0] == 0);
    CHECK(chain[1] == 2);
    // maxCount=1 → 只留最内层作用域（从当前向外计数，对位基准 maxLineCount 截断）。
    const QVector<int> one = computeStickyFoldLines(levels, 3, 1);
    REQUIRE(one.size() == 1);
    CHECK(one[0] == 2);
    // 首行不在折叠块内（行0自身是 header，向上无更低层）→ 空。
    CHECK(computeStickyFoldLines(levels, 0, 5).isEmpty());
    // 无折叠结构 → 空。
    CHECK(computeStickyFoldLines({L1, L1, L1}, 1, 5).isEmpty());

    // 偏差补正：outlineModel 分支（基准默认），复用符号树取覆盖首可见行的作用域链。
    {
        using ::nextpilot::plotscope::editor::DocumentSymbol;
        using ::nextpilot::plotscope::editor::SymbolKind;
        using ::nextpilot::plotscope::editor::core::IRange;
        DocumentSymbol inner;
        inner.name = QStringLiteral("inner");
        inner.kind = SymbolKind::Function;
        inner.range = IRange{5, 1, 9, 1};
        inner.selectionRange = IRange{5, 1, 5, 6};
        DocumentSymbol outer;
        outer.name = QStringLiteral("outer");
        outer.kind = SymbolKind::Function;
        outer.range = IRange{1, 1, 12, 1};
        outer.selectionRange = IRange{1, 1, 1, 6};
        outer.children.append(inner);
        const QList<DocumentSymbol> roots{outer};
        // 首可见行 6（1基）→ 覆盖链 outer(行1) › inner(行5)，从外到内，1 基。
        const QVector<int> outline = computeStickyOutlineLines(roots, 6, 5);
        REQUIRE(outline.size() == 2);
        CHECK(outline[0] == 1);
        CHECK(outline[1] == 5);
        // maxCount=1 → 只留最外层。
        const QVector<int> oneOutline = computeStickyOutlineLines(roots, 6, 1);
        REQUIRE(oneOutline.size() == 1);
        CHECK(oneOutline[0] == 1);
        // 无覆盖 → 空。
        CHECK(computeStickyOutlineLines(roots, 20, 5).isEmpty());
    }

    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication app(_argc, _argv);
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString path = dir.path() + QStringLiteral("/sticky.lua");
    {
        QFile f(path);
        REQUIRE(f.open(QIODevice::WriteOnly));
        f.write("function f()\n  if x then\n    y = 1\n  end\nend\n");
    }
    workbench::IResourceEditorInput ref{path, QStringLiteral("text/plain"), QStringLiteral("sticky.lua")};
    scintillaeditor::ScintillaEditorWidget editor(nullptr, ref, nullptr, scintillaLanguages());
    CHECK(editor.isStickyScrollEnabled());
    CHECK(editor.stickyScrollMaxLineCount() == 5);
    // 偏差补正：默认模型为 outlineModel（对位基准），可切到 foldingProviderModel。
    CHECK(editor.stickyModel() == QStringLiteral("outlineModel"));
    editor.setStickyModel(QStringLiteral("foldingProviderModel"));
    CHECK(editor.stickyModel() == QStringLiteral("foldingProviderModel"));
    editor.setStickyModel(QStringLiteral("outlineModel"));
    CHECK(editor.stickyModel() == QStringLiteral("outlineModel"));
    editor.setStickyModel(QStringLiteral("bogus")); // 非法值忽略
    CHECK(editor.stickyModel() == QStringLiteral("outlineModel"));
    // Lexilla 折叠计算后强制着色；sticky 逻辑层由 refresh 驱动，关闭不应崩溃。
    editor.send(SCI_COLOURISE, 0, static_cast<sptr_t>(-1));
    editor.setStickyScroll(false, 5);
    CHECK(!editor.isStickyScrollEnabled());
    editor.setStickyScroll(true, 3);
    CHECK(editor.isStickyScrollEnabled());
    CHECK(editor.stickyScrollMaxLineCount() == 3);
    editor.refreshStickyScroll();
}

// 面包屑 breadcrumbs（对位 VSCode breadcrumbsModel.ts 符号路径）。
TEST_CASE("scintilla editor: breadcrumb symbol path")
{
    using namespace nextpilot::plotscope::scintillaeditor;
    using ::nextpilot::plotscope::editor::DocumentSymbol;
    using ::nextpilot::plotscope::editor::SymbolKind;
    using ::nextpilot::plotscope::editor::core::IRange;
    // 构造符号树：function foo (range 1-10) 内含 if (range 3-8) 内含 local x (range 4-6)。
    DocumentSymbol x;
    x.name = QStringLiteral("x");
    x.kind = SymbolKind::Variable;
    x.range = IRange{4, 1, 6, 1};
    x.selectionRange = IRange{4, 1, 4, 2};
    DocumentSymbol ifs;
    ifs.name = QStringLiteral("if");
    ifs.kind = SymbolKind::Class;
    ifs.range = IRange{3, 1, 8, 1};
    ifs.selectionRange = IRange{3, 1, 3, 3};
    ifs.children.append(x);
    DocumentSymbol foo;
    foo.name = QStringLiteral("foo");
    foo.kind = SymbolKind::Function;
    foo.range = IRange{1, 1, 10, 1};
    foo.selectionRange = IRange{1, 1, 1, 4};
    foo.children.append(ifs);
    const QList<DocumentSymbol> roots{foo};

    // 光标在行 5 → 路径 foo › if › x（从外到内）。
    const QList<BreadcrumbSymbol> path = findBreadcrumbPath(roots, 5);
    REQUIRE(path.size() == 3);
    CHECK(path[0].name == QStringLiteral("foo"));
    CHECK(path[1].name == QStringLiteral("if"));
    CHECK(path[2].name == QStringLiteral("x"));
    CHECK(path[2].line == 4);
    // 符号段携带子树，供 picker 弹层列候选。
    REQUIRE(path[0].children.size() == 1);
    CHECK(path[0].children[0].name == QStringLiteral("if"));
    // SymbolKind → codicon 图标 id（对位 SymbolKinds.toIcon）。
    CHECK(breadcrumbSymbolIconId(SymbolKind::Class) == QStringLiteral("symbolClass"));
    CHECK(breadcrumbSymbolIconId(SymbolKind::Function) == QStringLiteral("symbolMethod"));
    CHECK(breadcrumbSymbolIconId(SymbolKind::Number) == QStringLiteral("symbolNumeric"));
    // 基准 symbolModule/Package/Namespace/Object 共用 0xea8b 字形（非 symbolMisc 0xeb63）。
    CHECK(breadcrumbSymbolIconId(SymbolKind::Module) == QStringLiteral("symbolModule"));
    CHECK(breadcrumbSymbolIconId(SymbolKind::Package) == QStringLiteral("symbolModule"));
    CHECK(breadcrumbSymbolIconId(SymbolKind::Namespace) == QStringLiteral("symbolModule"));
    CHECK(breadcrumbSymbolIconId(SymbolKind::Object) == QStringLiteral("symbolModule"));
    CHECK(breadcrumbSymbolIconId(SymbolKind::Module) != QStringLiteral("symbolMisc"));
    // 26 项配置名一一对应。
    CHECK(breadcrumbKindConfigName(SymbolKind::File) == QStringLiteral("showFiles"));
    CHECK(breadcrumbKindConfigName(SymbolKind::TypeParameter) == QStringLiteral("showTypeParameters"));
    // show<Kind>=false 截断内层链：隐藏 Variable（x）后只剩 foo › if。
    QHash<QString, bool> hidden;
    hidden.insert(QStringLiteral("showVariables"), false);
    const QList<BreadcrumbSymbol> filtered = findBreadcrumbPath(roots, 5, hidden);
    REQUIRE(filtered.size() == 2);
    CHECK(filtered[1].name == QStringLiteral("if"));
    // 隐藏外层 Class（if）后只到 foo。
    QHash<QString, bool> hiddenClass;
    hiddenClass.insert(QStringLiteral("showClasses"), false);
    const QList<BreadcrumbSymbol> filteredClass = findBreadcrumbPath(roots, 5, hiddenClass);
    REQUIRE(filteredClass.size() == 1);
    CHECK(filteredClass[0].name == QStringLiteral("foo"));
    // 光标在行 9 → 只在 foo 内（if 到行 8 结束）。
    const QList<BreadcrumbSymbol> outer = findBreadcrumbPath(roots, 9);
    REQUIRE(outer.size() == 1);
    CHECK(outer[0].name == QStringLiteral("foo"));
    // 光标在行 20 → 无覆盖。
    CHECK(findBreadcrumbPath(roots, 20).isEmpty());
}

// F3 外观一比一：面包屑段走 QLabel（无 QPushButton 边框），高度 22，段/分隔符样式对位
// VSCode breadcrumbsWidget.css / breadcrumbscontrol.css（无 border/background、色取 breadcrumb.* token）。
TEST_CASE("scintilla editor: breadcrumb appearance matches VSCode")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication app(_argc, _argv);
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString pathFile = dir.path() + QStringLiteral("/crumb.cpp");
    {
        QFile f(pathFile);
        REQUIRE(f.open(QIODevice::WriteOnly));
        f.write("namespace nextpilot {\nclass Widget {\nvoid render() {\n}\n};\n}\n");
    }
    FakeThemeService theme;
    // 直接构造裸 widget 推入路径，隔离验证外观（不依赖 editor 的 model/配置装配）。
    scintillaeditor::BreadcrumbsWidget crumbs(nullptr, [&theme](const QString &token) { return theme.color(token); });
    QList<scintillaeditor::BreadcrumbsItem> path;
    scintillaeditor::BreadcrumbsItem fn;
    fn.name = QStringLiteral("render");
    fn.kindRank = static_cast<int>(::nextpilot::plotscope::editor::SymbolKind::Function);
    fn.iconId = scintillaeditor::breadcrumbSymbolIconId(::nextpilot::plotscope::editor::SymbolKind::Function);
    path.append(fn);
    crumbs.setPath(QStringLiteral("crumb.cpp"), path, true, QStringLiteral("position"), {});

    CHECK(crumbs.segmentCount() == 3); // 文件段 + 分隔符 + 符号段。
    CHECK(crumbs.height() == scintillaeditor::kBreadcrumbsHeight);
    CHECK(scintillaeditor::kBreadcrumbsHeight == 22); // VSCode BreadcrumbsControl.HEIGHT = 22。

    // 段是 QWidget（不是 QPushButton）：无按钮边框/立体感；内部图标 + 文字共存。
    const QList<QWidget *> items =
        crumbs.findChildren<QWidget *>(QStringLiteral("editor.scintilla.breadcrumb.item"), Qt::FindDirectChildrenOnly);
    CHECK(items.size() >= 2); // 文件段 + 至少一个符号段。
    for (QWidget *item : items)
    {
        CHECK(qobject_cast<QPushButton *>(item) == nullptr);
        // 图标与文字两个子标签都在（QLabel 同时 setPixmap+setText 会吞文字，故拆分）。
        CHECK(item->findChild<QLabel *>(QStringLiteral("editor.scintilla.breadcrumb.icon")) != nullptr);
        QLabel *text = item->findChild<QLabel *>(QStringLiteral("editor.scintilla.breadcrumb.text"));
        REQUIRE(text != nullptr);
        CHECK(!text->text().isEmpty());
        // 文字色取 breadcrumb.* token（FakeThemeService dark=#cccccccc），无边框/背景。
        const QString ss = text->styleSheet();
        CHECK(ss.contains(QStringLiteral("color: #cccccc")));
        CHECK(!ss.contains(QStringLiteral("border")));
        CHECK(!ss.contains(QStringLiteral("background")));
    }
    // 分隔符 chevronRight 段存在且独立着色。
    const QList<QLabel *> seps = crumbs.findChildren<QLabel *>(QStringLiteral("editor.scintilla.breadcrumb.separator"),
                                                               Qt::FindDirectChildrenOnly);
    CHECK(seps.size() >= 1);
}

// Code Lens 纯逻辑层（对位 VSCode codelens.ts getCodeLensModel 排序 + registry ordered）。
TEST_CASE("scintilla editor: code lens model ordering/registry")
{
    using ::nextpilot::plotscope::editor::CodeLens;
    using ::nextpilot::plotscope::editor::CodeLensList;
    using ::nextpilot::plotscope::editor::CodeLensModel;
    using ::nextpilot::plotscope::editor::CodeLensProvider;
    using ::nextpilot::plotscope::editor::CodeLensProviderRegistry;
    using ::nextpilot::plotscope::editor::getCodeLensModel;
    using ::nextpilot::plotscope::editor::OutlineTarget;
    using ::nextpilot::plotscope::editor::core::IRange;

    // 默认值对位 editorOptions.ts:6319。
    CHECK(::nextpilot::plotscope::editor::defaultCodeLensEnabled());

    // 两个 fake provider：同语言命中，产不同行/列的 lens，验证三级排序。
    // provider A（行 5 列1、行 1 列5），provider B（行 1 列1、行 5 列1）。
    struct P final : CodeLensProvider
    {
        QStringList languageIds() const override { return {QStringLiteral("lua")}; }
        CodeLensList provideCodeLenses(const OutlineTarget &) override
        {
            CodeLensList out;
            auto add = [&](int line, int col, const QString &title) {
                CodeLens lens;
                lens.range = IRange{line, col, line, col};
                lens.command.title = title;
                lens.hasCommand = true;
                out.lenses.append(lens);
            };
            add(5, 1, QStringLiteral("A5"));
            add(1, 5, QStringLiteral("A1c5"));
            return out;
        }
    };
    struct Q final : CodeLensProvider
    {
        QStringList languageIds() const override { return {QStringLiteral("lua")}; }
        CodeLensList provideCodeLenses(const OutlineTarget &) override
        {
            CodeLensList out;
            auto add = [&](int line, int col, const QString &title) {
                CodeLens lens;
                lens.range = IRange{line, col, line, col};
                lens.command.title = title;
                lens.hasCommand = true;
                out.lenses.append(lens);
            };
            add(1, 1, QStringLiteral("B1c1"));
            add(5, 1, QStringLiteral("B5"));
            return out;
        }
    };
    // 非命中语言 provider（不应进入 ordered）。
    struct OtherLang final : CodeLensProvider
    {
        QStringList languageIds() const override { return {QStringLiteral("python")}; }
        CodeLensList provideCodeLenses(const OutlineTarget &) override { return {}; }
    };

    P p;
    Q q;
    OtherLang other;
    CodeLensProviderRegistry &reg = CodeLensProviderRegistry::instance();
    const int before = reg.all().size();
    reg.registerProvider(&p);
    reg.registerProvider(&q);
    reg.registerProvider(&other);
    CHECK(reg.all().size() == before + 3);
    // 重复注册幂等（对位 DocumentSymbolProviderRegistry 的 contains 守卫）。
    reg.registerProvider(&p);
    CHECK(reg.all().size() == before + 3);
    const auto ordered = reg.ordered(QStringLiteral("lua"));
    // python provider 不命中；p/q 命中。内置 provider（空 selector，若别的测试已注册）也会命中，
    // 故不断言精确 size，只断言命中/不命中关系（测试间全局单例注册表共享）。
    CHECK(ordered.size() >= 2);
    CHECK(ordered.contains(&p));
    CHECK(ordered.contains(&q));
    CHECK(!ordered.contains(&other));

    OutlineTarget target;
    target.languageId = QStringLiteral("lua");
    target.source = "";
    const CodeLensModel model = getCodeLensModel(reg, target);
    REQUIRE(model.lenses.size() == 4);
    // 排序：line ↑ → providerRank ↑ → column ↑。
    // 行1：B1c1(rank1 col1) < A1c5(rank0 col5)？按基准先比 providerRank：A(rank0) < B(rank1)。
    // 故行1 顺序：A1c5(rank0) 然后 B1c1(rank1)。行5：A5(rank0 col1) 然后 B5(rank1 col1)。
    CHECK(model.lenses[0].symbol.command.title == QStringLiteral("A1c5"));
    CHECK(model.lenses[1].symbol.command.title == QStringLiteral("B1c1"));
    CHECK(model.lenses[2].symbol.command.title == QStringLiteral("A5"));
    CHECK(model.lenses[3].symbol.command.title == QStringLiteral("B5"));

    reg.unregisterProvider(&p);
    reg.unregisterProvider(&q);
    reg.unregisterProvider(&other);
    CHECK(reg.all().size() == before);
}

// 真实 cpp 符号扫描 → 面包屑路径（回归：range 必须覆盖函数体、函数签名可跨行、
// 顶层 namespace/function 建立父子层级）。
TEST_CASE("scintilla editor: real cpp scan feeds breadcrumb path")
{
    using namespace nextpilot::plotscope::scintillaeditor;
    using ::nextpilot::plotscope::editor::DocumentSymbol;
    using ::nextpilot::plotscope::editor::DocumentSymbolProviderRegistry;
    using ::nextpilot::plotscope::editor::OutlineTarget;
    using ::nextpilot::plotscope::editor::registerBuiltinDocumentSymbolProviders;
    using ::nextpilot::plotscope::editor::SymbolKind;

    registerBuiltinDocumentSymbolProviders();
    const auto providers = DocumentSymbolProviderRegistry::instance().ordered(QStringLiteral("cpp"));
    REQUIRE(!providers.isEmpty());

    // C++ 风格：签名行 + 下一行 '{'；namespace 内嵌函数。
    const QByteArray src = "namespace nextpilot {\n"             // 1
                           "\n"                                  // 2
                           "void appendFlat(int n)\n"            // 3 签名行无 '{'
                           "{\n"                                 // 4 函数体左括号单独一行
                           "    for (int i = 0; i < n; ++i) {\n" // 5
                           "        sink(i);\n"                  // 6
                           "    }\n"                             // 7
                           "}\n"                                 // 8 函数体右括号
                           "\n"                                  // 9
                           "int top()\n"                         // 10 第二个函数，签名 + 下一行 '{'
                           "{\n"                                 // 11
                           "    return 1;\n"                     // 12
                           "}\n"                                 // 13
                           "} // namespace\n";                   // 14 namespace 闭合
    OutlineTarget target;
    target.uri = QStringLiteral("file:///app.sample.cpp");
    target.languageId = QStringLiteral("cpp");
    target.source = src;
    QList<DocumentSymbol> roots;
    for (auto *provider : providers)
        for (const auto &s : provider->provideDocumentSymbols(target))
            roots.append(s);
    REQUIRE(roots.size() == 1);
    const DocumentSymbol &ns = roots.first();
    CHECK(ns.name == QStringLiteral("nextpilot"));
    CHECK(ns.kind == SymbolKind::Namespace);
    CHECK(ns.range.startLineNumber == 1);
    CHECK(ns.range.endLineNumber == 14); // range 覆盖整个 namespace 作用域
    // 两个函数成为 namespace 的 children（层级建立），且控制流 if/for 未被误收。
    REQUIRE(ns.children.size() == 2);
    CHECK(ns.children[0].name == QStringLiteral("appendFlat"));
    CHECK(ns.children[0].range.startLineNumber == 3);
    CHECK(ns.children[0].range.endLineNumber == 8); // 签名行跨行的函数体闭合
    CHECK(ns.children[1].name == QStringLiteral("top"));

    // 光标在函数体第6行 → nextpilot › appendFlat（getBreadcrumbPath 自定义配置缺省全开）。
    const QList<BreadcrumbSymbol> path = findBreadcrumbPath(roots, 6);
    REQUIRE(path.size() == 2);
    CHECK(path[0].name == QStringLiteral("nextpilot"));
    CHECK(path[1].name == QStringLiteral("appendFlat"));
    CHECK(path[1].line == 3);
    // picker 子树：appendFlat 段携带其 children（供弹层列候选）。
    CHECK(path[0].children.size() == 2);
}

// Code Lens widget 反假 UI —— 用真实文档符号 provider 产 lens，annotation 文本非空，开关生效。
TEST_CASE("scintilla editor: code lens annotation real data")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication app(_argc, _argv);
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString path = dir.path() + QStringLiteral("/lens.py");
    {
        QFile f(path);
        REQUIRE(f.open(QIODevice::WriteOnly));
        // 真实符号：两个顶层函数，documentSymbols 的内置扫描器会扫出 Function 符号。
        f.write("def alpha():\n    return 1\ndef beta():\n    return 2\n");
    }
    workbench::IResourceEditorInput ref{path, QStringLiteral("text/x-python"), QStringLiteral("lens.py")};
    scintillaeditor::ScintillaEditorWidget editor(nullptr, ref, nullptr, scintillaLanguages());
    CHECK(editor.isCodeLensEnabled()); // editor.codeLens 默认 true

    editor.refreshCodeLens();
    CHECK(editor.send(SCI_ANNOTATIONGETVISIBLE) == ANNOTATION_STANDARD);
    // 行 0（function alpha）应有一条真实 lens annotation，含符号名 "alpha"。
    QByteArray buf(512, '\0');
    const auto len = editor.send(SCI_ANNOTATIONGETTEXT, 0, reinterpret_cast<sptr_t>(buf.data()));
    buf.resize(static_cast<int>(len));
    CHECK(buf.contains("alpha"));
    // 行 2（def beta）同理。
    QByteArray buf2(512, '\0');
    const auto len2 = editor.send(SCI_ANNOTATIONGETTEXT, 2, reinterpret_cast<sptr_t>(buf2.data()));
    buf2.resize(static_cast<int>(len2));
    CHECK(buf2.contains("beta"));

    // 关闭：annotation 清空、隐藏。
    editor.setCodeLens(false);
    CHECK(!editor.isCodeLensEnabled());
    CHECK(editor.send(SCI_ANNOTATIONGETVISIBLE) == ANNOTATION_HIDDEN);
    QByteArray cleared(512, '\0');
    const auto clen = editor.send(SCI_ANNOTATIONGETTEXT, 0, reinterpret_cast<sptr_t>(cleared.data()));
    CHECK(clen == 0);

    // 重开恢复真实 lens。
    editor.setCodeLens(true);
    CHECK(editor.isCodeLensEnabled());
    QByteArray buf3(512, '\0');
    const auto len3 = editor.send(SCI_ANNOTATIONGETTEXT, 0, reinterpret_cast<sptr_t>(buf3.data()));
    CHECK(len3 > 0);
}

TEST_CASE("scintilla editor: breadcrumb picker 排序与点击 reveal")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication app(_argc, _argv);

    using namespace nextpilot::plotscope::scintillaeditor;

    // 根 Outer 带两个子符号：zeta(行9, Function) 与 alpha(行3, Class)。
    BreadcrumbsItem root;
    root.name = QStringLiteral("Outer");
    root.kindRank = static_cast<int>(::nextpilot::plotscope::editor::SymbolKind::Class);
    root.iconId = breadcrumbSymbolIconId(::nextpilot::plotscope::editor::SymbolKind::Class);
    root.line = 1;
    BreadcrumbsItem zeta;
    zeta.name = QStringLiteral("zeta");
    zeta.kindRank = static_cast<int>(::nextpilot::plotscope::editor::SymbolKind::Function);
    zeta.iconId = breadcrumbSymbolIconId(::nextpilot::plotscope::editor::SymbolKind::Function);
    zeta.line = 9;
    BreadcrumbsItem alpha;
    alpha.name = QStringLiteral("alpha");
    alpha.kindRank = static_cast<int>(::nextpilot::plotscope::editor::SymbolKind::Class);
    alpha.iconId = breadcrumbSymbolIconId(::nextpilot::plotscope::editor::SymbolKind::Class);
    alpha.line = 3;
    root.children = {zeta, alpha};

    // position：按行序 alpha(3) → zeta(9)。
    {
        BreadcrumbsPickerWidget picker;
        picker.setInput(root, QStringLiteral("position"));
        REQUIRE(picker.topLevelItemCount() == 2);
        CHECK(picker.topLevelItem(0)->text(0) == QStringLiteral("alpha"));
        CHECK(picker.topLevelItem(1)->text(0) == QStringLiteral("zeta"));
    }
    // name：按名称序 alpha → zeta。
    {
        BreadcrumbsPickerWidget picker;
        picker.setInput(root, QStringLiteral("name"));
        REQUIRE(picker.topLevelItemCount() == 2);
        CHECK(picker.topLevelItem(0)->text(0) == QStringLiteral("alpha"));
        CHECK(picker.topLevelItem(1)->text(0) == QStringLiteral("zeta"));
    }
    // type：按 kind 序 Class(alpha) → Function(zeta)，与 position 一致（本样例）。
    {
        BreadcrumbsPickerWidget picker;
        picker.setInput(root, QStringLiteral("type"));
        REQUIRE(picker.topLevelItemCount() == 2);
        CHECK(picker.topLevelItem(0)->text(0) == QStringLiteral("alpha"));
    }
    // 点击候选项 → picked(line) 信号（对位 VSCode tree.onDidOpen）：审计要求补的鼠标点击接线。
    // 用堆对象（产品实际分配方式）：WA_DeleteOnClose 与 closeSafely 的延迟 delete 在堆对象上安全。
    {
        auto *picker = new BreadcrumbsPickerWidget();
        picker->setInput(root, QStringLiteral("position"));
        REQUIRE(picker->topLevelItemCount() == 2);
        int pickedLine = -1;
        QObject::connect(picker, &BreadcrumbsPickerWidget::picked, picker, [&](int line) { pickedLine = line; });
        // 直接发 itemClicked（等价于用户单击），验证接线与携带行号。
        Q_EMIT picker->itemClicked(picker->topLevelItem(0), 0);
        CHECK(pickedLine == 3); // alpha 在行 3
    }
    // 叶子符号（无 children）：setInput 后 topLevelItemCount==0，不弹（上层对位直接 reveal）。
    {
        BreadcrumbsItem leaf;
        leaf.name = QStringLiteral("solo");
        leaf.line = 5;
        BreadcrumbsPickerWidget picker;
        picker.setInput(leaf, QStringLiteral("position"));
        CHECK(picker.topLevelItemCount() == 0);
    }
}
