// PeekViewWidget：头部 title/meta/ActionBar/body 契约、IPeekViewService 互斥语义、
// peekView.* 色表，逐条对位基准 peekView.ts（1.148.0
// src/vs/editor/contrib/peekView/browser/peekView.ts）。载体差异见 peekView.h 头注；
// 断言按基准逻辑 + QWidget 承载手推。

#include "editor/contrib/peekView/browser/peekView.h"
#include "editor/contrib/zoneWidget/browser/zoneWidget.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "Scintilla.h" // tests 豁免域：白盒断言直接用 SCI_*/sptr_t（承载头 pimpl 后不再传递）

#include "editor/common/services/languageService.h"
#include "platform/instantiation/common/extensions.h"
#include "platform/instantiation/common/instantiationService.h"
#include "platform/theme/common/colorUtils.h"

#include <QApplication>
#include <QFile>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QTemporaryDir>
#include <QToolButton>
#include <cmath>
#include <memory>

#include "doctest_compat.h"

using namespace nextpilot::plotscope;

namespace {
workbench::LanguageService *peekLanguages()
{
    static workbench::LanguageService *languages = [] {
        auto *service = new workbench::LanguageService();
        workbench::ILanguageContribution lua;
        lua.id = QStringLiteral("lua");
        lua.extensions = {QStringLiteral(".lua")};
        service->registerLanguage(lua);
        return service;
    }();
    return languages;
}

// 对位基准派生 PeekViewWidget 的用法（references/gotoError 均派生 _fillBody）。
class TestPeekView final : public editor::PeekViewWidget
{
public:
    using editor::PeekViewWidget::PeekViewWidget;

    int fillBodyCalls = 0;
    int fillTitleIconCalls = 0;
    int titleClicks = 0;

    // 基准 protected 成员——测试经派生类公开转发读取。
    QWidget *headPublic() const { return headElement; }
    QFrame *bodyPublic() const { return bodyElement; }
    QWidget *titlePublic() const { return titleElement; }
    QLabel *primaryPublic() const { return primaryHeading; }
    QLabel *secondaryPublic() const { return secondaryHeading; }
    QLabel *metaPublic() const { return metaHeading; }
    QWidget *actionbarPublic() const { return actionbarWidget; }
    editor::IPeekViewOptions optionsPublic() const { return m_peekOptions; }

protected:
    void fillBody(QFrame *container) override
    {
        Q_UNUSED(container);
        ++fillBodyCalls;
    }
    void fillTitleIcon(QWidget *container) override
    {
        Q_UNUSED(container);
        ++fillTitleIconCalls;
    }
    void onTitleClick() override { ++titleClicks; }
};

workbench::IResourceEditorInput makeRef(const QTemporaryDir &dir, const char *name, const QByteArray &content)
{
    const QString path = dir.filePath(QLatin1String(name));
    QFile f(path);
    f.open(QIODevice::WriteOnly | QIODevice::Truncate);
    f.write(content);
    f.close();
    return workbench::IResourceEditorInput{path, QStringLiteral("text/plain"), QStringLiteral("peek.lua")};
}

QApplication *peekTestApp()
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    static int _argc = 1;
    static QApplication app(_argc, _argv);
    return &app;
}
} // namespace

TEST_CASE("editor peekView: 头部结构与 title/meta 契约（对位 _fillContainer/_fillHead/setTitle/setMetaTitle）")
{
    (void)peekTestApp();
    QTemporaryDir dir;
    const auto ref = makeRef(dir, "head.lua", "local a = 1\nlocal b = 2\nlocal c = 3\n");
    scintillaeditor::ScintillaEditorWidget editor(nullptr, ref, nullptr, peekLanguages());
    editor.resize(600, 400);
    editor.show();
    QApplication::processEvents();

    TestPeekView w(&editor);
    w.create();
    QApplication::processEvents();

    // create → _fillContainer/_fillHead/_fillBody 各恰一次（对位 :169/:182/:248）。
    CHECK(w.fillBodyCalls == 1);
    CHECK(w.fillTitleIconCalls == 1);
    REQUIRE(w.headPublic() != nullptr);
    REQUIRE(w.bodyPublic() != nullptr);
    CHECK(w.headPublic()->objectName() == QStringLiteral("head"));
    CHECK(w.bodyPublic()->objectName() == QStringLiteral("body"));
    REQUIRE(w.titlePublic() != nullptr);
    CHECK(w.titlePublic()->objectName() == QStringLiteral("peekview-title"));
    REQUIRE(w.primaryPublic() != nullptr);
    CHECK(w.primaryPublic()->objectName() == QStringLiteral("filename"));
    REQUIRE(w.secondaryPublic() != nullptr);
    CHECK(w.secondaryPublic()->objectName() == QStringLiteral("dirname"));
    REQUIRE(w.metaPublic() != nullptr);
    CHECK(w.metaPublic()->objectName() == QStringLiteral("meta"));
    REQUIRE(w.actionbarPublic() != nullptr);
    CHECK(w.actionbarPublic()->objectName() == QStringLiteral("peekview-actions"));

    // close 动作（对位 :203-208 Action('peekview.close', "Close")）。
    auto *closeBtn = w.headPublic()->findChild<QToolButton *>(QStringLiteral("peekview.close"));
    REQUIRE(closeBtn != nullptr);
    CHECK(closeBtn->toolTip() == QStringLiteral("Close"));

    // setTitle（对位 :225-235）：primary 文本 + tooltip；secondary 非空填、空清。
    w.setTitle(QStringLiteral("main.lua"), QStringLiteral("src"));
    CHECK(w.primaryPublic()->text() == QStringLiteral("main.lua"));
    CHECK(w.primaryPublic()->toolTip() == QStringLiteral("main.lua")); // setAttribute('title')
    CHECK(w.secondaryPublic()->text() == QStringLiteral("src"));
    w.setTitle(QStringLiteral("other.lua"));
    CHECK(w.primaryPublic()->text() == QStringLiteral("other.lua"));
    CHECK(w.secondaryPublic()->text().isEmpty()); // dom.clearNode

    // setMetaTitle（对位 :237-246）：非空显示、空隐藏（dom.show/hide → 控件级 show/hide，
    // 用 isHidden 判——isVisible 受父级显示状态影响）。
    w.setMetaTitle(QStringLiteral("3 results"));
    CHECK_FALSE(w.metaPublic()->isHidden());
    CHECK(w.metaPublic()->text() == QStringLiteral("3 results"));
    w.setMetaTitle(QString());
    CHECK(w.metaPublic()->isHidden());

    // 默认 supportOnTitleClick=false：title 无 clickable 属性、不装点击过滤器（对位 :184）。
    CHECK(w.titlePublic()->property("clickable").isValid() == false);
    CHECK(w.titlePublic()->cursor().shape() != Qt::PointingHandCursor);
}

TEST_CASE("editor peekView: 默认样式 mixin 与 style 向下转型回读（对位 defaultOptions/style/_applyStyles）")
{
    (void)peekTestApp();
    QTemporaryDir dir;
    const auto ref = makeRef(dir, "style.lua", "local a = 1\nlocal b = 2\n");
    scintillaeditor::ScintillaEditorWidget editor(nullptr, ref, nullptr, peekLanguages());
    editor.resize(400, 300);
    editor.show();
    QApplication::processEvents();

    // 默认 options（对位 :92-96）：构造后 mixin 补缺省（mixin overwrite=false）。
    TestPeekView w(&editor);
    w.create();
    QApplication::processEvents();
    const auto opts = w.optionsPublic();
    if (opts.headerBackgroundColor.has_value())
    {
        CHECK(opts.headerBackgroundColor->name() == QStringLiteral("#ffffff")); // Color.white
    }
    else
    {
        CHECK_MESSAGE(false, "默认 headerBackgroundColor 应有值");
    }
    if (opts.primaryHeadingColor.has_value())
    {
        CHECK(opts.primaryHeadingColor->name() == QStringLiteral("#333333"));
    }
    else
    {
        CHECK_MESSAGE(false, "默认 primaryHeadingColor 应有值");
    }
    if (opts.secondaryHeadingColor.has_value())
    {
        CHECK(opts.secondaryHeadingColor->name() == QStringLiteral("#6c6c6c"));
        CHECK(static_cast<int>(std::lround(opts.secondaryHeadingColor->alphaF() * 255)) == 0xb3); // '#6c6c6cb3'
    }
    else
    {
        CHECK_MESSAGE(false, "默认 secondaryHeadingColor 应有值");
    }

    // _applyStyles：head 背景 / primary / secondary 色落 styleSheet（HexArgb = #AARRGGBB，Qt 语义）。
    CHECK(w.headPublic()->styleSheet().contains(QStringLiteral("#ffffffff")));
    CHECK(w.primaryPublic()->styleSheet().contains(QStringLiteral("#ff333333")));

    // style(IPeekViewStyles)（对位 :138-150）：派生字段经 dynamic_cast 回读（载体差异 5）。
    editor::IPeekViewStyles styles;
    styles.headerBackgroundColor = QColor(0x11, 0x22, 0x33);
    styles.primaryHeadingColor = QColor(0x44, 0x55, 0x66);
    styles.secondaryHeadingColor = QColor(0x77, 0x88, 0x99);
    styles.frameColor = QColor(0xaa, 0xbb, 0xcc);
    w.style(styles);
    QApplication::processEvents();
    CHECK(w.headPublic()->styleSheet().contains(QStringLiteral("#ff112233")));
    CHECK(w.primaryPublic()->styleSheet().contains(QStringLiteral("#ff445566")));
    CHECK(w.secondaryPublic()->styleSheet().contains(QStringLiteral("#ff778899")));
    // body 边框取 frameColor（对位 :164-166 bodyElement.style.borderColor）。
    CHECK(w.bodyPublic()->styleSheet().contains(QStringLiteral("#aabbcc")));

    // 纯基座样式（不携带派生字段）不破坏已设置的 peek 色（对位 :149 super.style(styles)）。
    editor::IStyles baseStyles;
    baseStyles.frameColor = QColor(0x12, 0x34, 0x56);
    w.style(baseStyles);
    CHECK(w.headPublic()->styleSheet().contains(QStringLiteral("#ff112233")));
    CHECK(w.bodyPublic()->styleSheet().contains(QStringLiteral("#123456")));
}

TEST_CASE("editor peekView: doLayout 头/体几何（对位 _doLayout/_doLayoutHead/_doLayoutBody）")
{
    (void)peekTestApp();
    QTemporaryDir dir;
    const auto ref = makeRef(dir, "layout.lua", QByteArray("local x = 1\n").repeated(30));
    scintillaeditor::ScintillaEditorWidget editor(nullptr, ref, nullptr, peekLanguages());
    editor.resize(500, 600);
    editor.show();
    QApplication::processEvents();

    TestPeekView w(&editor);
    w.create();
    const int lh = static_cast<int>(editor.send(SCI_TEXTHEIGHT, 0));
    CHECK(lh > 0);

    // show(Range(2,1,2,1), 8)：容器高 = 8*lh - decorating（arrow 2*(lh/3) + frame 2*(lh/9)）。
    w.show(editor::core::Range(2, 1, 2, 1), 8);
    QApplication::processEvents();

    const int decorate = 2 * static_cast<int>(std::lround(lh / 3.0)) + 2 * static_cast<int>(std::lround(lh / 9.0));
    const int containerHeight = 8 * lh - decorate;
    // 对位 :258 headHeight = Math.ceil(lineHeight * 1.2)。
    const int headHeight = static_cast<int>(std::ceil(lh * 1.2));
    // 对位 :259 bodyHeight = Math.round(height - (headHeight + 1))（+1 border-top 宽）。
    const int bodyHeight = static_cast<int>(std::lround(containerHeight - (headHeight + 1)));
    CHECK(w.headPublic()->height() == headHeight);
    CHECK(w.bodyPublic()->height() == bodyHeight);
    // head 在上、body 在下（对位 :178-179 appendChild 顺序）。
    CHECK(w.headPublic()->y() < w.bodyPublic()->y());
}

TEST_CASE("editor peekView: dispose 一次性与 openedPeekWidgets 计数（对位 dispose :126-136）")
{
    (void)peekTestApp();
    QTemporaryDir dir;
    const auto ref = makeRef(dir, "dispose.lua", QByteArray("local x = 1\n").repeated(10));
    scintillaeditor::ScintillaEditorWidget editor(nullptr, ref, nullptr, peekLanguages());
    editor.resize(400, 300);
    editor.show();
    QApplication::processEvents();

    int closeCount = 0;
    {
        TestPeekView w(&editor);
        w.create();
        // 对位 :122-124 构造 ++。
        CHECK(editor::peekOpenedPeekWidgets(&editor) == 1);
        QObject::connect(&w, &editor::PeekViewWidget::onDidClose,
                         [&closeCount](editor::PeekViewWidget *) { ++closeCount; });
        w.show(editor::core::Range(1, 1, 1, 1), 4);
        QApplication::processEvents();
        CHECK(w.isVisible());

        w.dispose();
        CHECK(closeCount == 1); // 对位 :130 fire(this)
        CHECK_FALSE(w.isVisible());
        CHECK(editor::peekOpenedPeekWidgets(&editor) == 0); // 对位 :133-134 --

        // 对位 :127-128 disposed 守卫：二次 dispose 不再触发（防消费者回环）。
        w.dispose();
        CHECK(closeCount == 1);
    }
}

TEST_CASE("editor peekView: IPeekViewService 互斥语义（对位 :37-57 registerSingleton/addExclusiveWidget）")
{
    (void)peekTestApp();
    // registerSingleton 副作用对位：先注册，再经容器取（Delayed → 首次 get 实例化）。
    editor::registerPeekViewService();
    auto collection = std::make_shared<instantiation::ServiceCollection>();
    for (const auto &descriptor : instantiation::getSingletonServiceDescriptors())
    {
        descriptor.insert(*collection);
    }
    instantiation::InstantiationService service(collection);
    auto *svc = service.accessor().get(editor::IPeekViewServiceId);
    REQUIRE(svc != nullptr);

    QTemporaryDir dir;
    const auto ref = makeRef(dir, "mutex.lua", QByteArray("local x = 1\n").repeated(10));
    scintillaeditor::ScintillaEditorWidget editor(nullptr, ref, nullptr, peekLanguages());
    editor.resize(400, 300);
    editor.show();
    QApplication::processEvents();

    TestPeekView w1(&editor);
    w1.create();
    TestPeekView w2(&editor);
    w2.create();

    int w1Close = 0;
    int w2Close = 0;
    int w3Close = 0;
    QObject::connect(&w1, &editor::PeekViewWidget::onDidClose, [&w1Close](editor::PeekViewWidget *) { ++w1Close; });
    QObject::connect(&w2, &editor::PeekViewWidget::onDidClose, [&w2Close](editor::PeekViewWidget *) { ++w2Close; });

    svc->addExclusiveWidget(&editor, &w1);
    QApplication::processEvents();
    CHECK(w1Close == 0);

    // 同一 editor 注册第二个 widget：第一个被 dispose（对位 :43-47）。
    svc->addExclusiveWidget(&editor, &w2);
    QApplication::processEvents();
    CHECK(w1Close == 1);
    CHECK(w2Close == 0);
    CHECK(editor::peekOpenedPeekWidgets(&editor) == 1); // w1 已 dispose、w2 存活

    // w2 自行关闭：服务表移除（对位 :48-55 remove），不再对他人产生副作用。
    w2.dispose();
    QApplication::processEvents();
    CHECK(w2Close == 1);
    CHECK(w1Close == 1);

    // 再次注册 w1（已 disposed 的 widget 不应被服务复用语义破坏——直接重新进入表）。
    svc->addExclusiveWidget(&editor, &w1);
    QApplication::processEvents();
    CHECK(w1Close == 1); // 进入表本身不触发关闭
    // 后续注册会 dispose 表内旧 widget（w1 已 disposed → 守卫防回环，计数不变）。
    TestPeekView w3(&editor);
    w3.create();
    QObject::connect(&w3, &editor::PeekViewWidget::onDidClose, [&w3Close](editor::PeekViewWidget *) { ++w3Close; });
    svc->addExclusiveWidget(&editor, &w3);
    QApplication::processEvents();
    CHECK(w1Close == 1);
    CHECK(w3Close == 0);
}

TEST_CASE("editor peekView: peekView.* 色表（对位 :280-297 registerColor × 16）")
{
    (void)peekTestApp();
    // 幂等（对位 ColorRegistry::registerColor 重复 id insert 覆盖，editorColorRegistry 先例）。
    editor::registerPeekViewColors();
    editor::registerPeekViewColors();

    using theme::ColorScheme;
    using theme::resolveDefaultColorForScheme;

    // peekViewTitle.background (:280) { dark:'#252526', light:'#F3F3F3' }。
    const auto titleBgDark =
        resolveDefaultColorForScheme(ColorScheme::DARK, QStringLiteral("peekViewTitle.background"));
    if (titleBgDark.has_value())
    {
        CHECK(titleBgDark->name(QColor::HexRgb).toUpper() == QStringLiteral("#252526"));
    }
    else
    {
        CHECK_MESSAGE(false, "peekViewTitle.background dark 默认色应可解析");
    }
    const auto titleBgLight =
        resolveDefaultColorForScheme(ColorScheme::LIGHT, QStringLiteral("peekViewTitle.background"));
    if (titleBgLight.has_value())
    {
        CHECK(titleBgLight->name(QColor::HexRgb).toUpper() == QStringLiteral("#F3F3F3"));
    }
    else
    {
        CHECK_MESSAGE(false, "peekViewTitle.background light 默认色应可解析");
    }

    // peekViewTitleLabel.foreground (:281) { dark: white, light: black }。
    const auto titleFg =
        resolveDefaultColorForScheme(ColorScheme::DARK, QStringLiteral("peekViewTitleLabel.foreground"));
    if (titleFg.has_value())
    {
        CHECK(titleFg->name(QColor::HexRgb).toUpper() == QStringLiteral("#FFFFFF"));
    }
    else
    {
        CHECK_MESSAGE(false, "peekViewTitleLabel.foreground dark 默认色应可解析");
    }

    // peekViewTitleDescription.foreground (:282) { dark:'#ccccccb3' }（#RRGGBBAA 基准语义）。
    const auto titleInfo =
        resolveDefaultColorForScheme(ColorScheme::DARK, QStringLiteral("peekViewTitleDescription.foreground"));
    if (titleInfo.has_value())
    {
        CHECK(titleInfo->red() == 0xcc);
        CHECK(titleInfo->green() == 0xcc);
        CHECK(titleInfo->blue() == 0xcc);
        CHECK(static_cast<int>(std::lround(titleInfo->alphaF() * 255)) == 0xb3);
    }
    else
    {
        CHECK_MESSAGE(false, "peekViewTitleDescription.foreground dark 默认色应可解析");
    }

    // peekViewEditor.background (:290) { dark:'#001F33', light:'#F2F8FC' }。
    const auto editorBg = resolveDefaultColorForScheme(ColorScheme::DARK, QStringLiteral("peekViewEditor.background"));
    if (editorBg.has_value())
    {
        CHECK(editorBg->name(QColor::HexRgb).toUpper() == QStringLiteral("#001F33"));
    }
    else
    {
        CHECK_MESSAGE(false, "peekViewEditor.background dark 默认色应可解析");
    }

    // peekViewEditorGutter.background (:291) 引用 peekViewEditorBackground（引用语义）。
    const auto gutterBg =
        resolveDefaultColorForScheme(ColorScheme::DARK, QStringLiteral("peekViewEditorGutter.background"));
    if (gutterBg.has_value())
    {
        CHECK(gutterBg->name(QColor::HexRgb).toUpper() == QStringLiteral("#001F33"));
    }
    else
    {
        CHECK_MESSAGE(false, "peekViewEditorGutter.background dark 默认色应可解析");
    }

    // peekViewResult.selectionBackground (:288) { dark:'#3399ff33', hc: null }（alpha 0x33）。
    const auto selBg =
        resolveDefaultColorForScheme(ColorScheme::DARK, QStringLiteral("peekViewResult.selectionBackground"));
    if (selBg.has_value())
    {
        CHECK(static_cast<int>(std::lround(selBg->alphaF() * 255)) == 0x33);
    }
    else
    {
        CHECK_MESSAGE(false, "peekViewResult.selectionBackground dark 默认色应可解析");
    }

    // peekViewEditor.matchHighlightBackground (:296) { dark:'#ff8f0099' }。
    const auto matchBg =
        resolveDefaultColorForScheme(ColorScheme::DARK, QStringLiteral("peekViewEditor.matchHighlightBackground"));
    if (matchBg.has_value())
    {
        CHECK(static_cast<int>(std::lround(matchBg->alphaF() * 255)) == 0x99);
    }
    else
    {
        CHECK_MESSAGE(false, "peekViewEditor.matchHighlightBackground dark 默认色应可解析");
    }
}
