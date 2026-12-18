// test_editor_contract.cpp —— ICodeEditor 契约面回归（对位 VSCode 1.148.0
// editor/browser/editorBrowser.ts 的 ICodeEditor 成员）：
// 本轮覆盖五组——模型与内容（getValue/setValue/onDidChangeModelContent）、
// 位置与选区（getPosition/setPosition/getSelections/setSelections/onDidChangeCursorSelection）、
// 可见区与滚动（getScrollTop/getVisibleRanges/onDidScrollChange）、
// 编辑与撤销（executeEdits/pushUndoStop/popUndoStop）。
// 断言都经 editor::ICodeEditor 基类指针调用，确保成员落在契约面而非实现类私有面。
// 模式沿用 test_editor_word_highlighter（QApplication 静态实例 + offscreen + 直接构造 widget）。

#include <QApplication>
#include <QEventLoop>
#include <QFile>
#include <QTemporaryDir>

#include "Scintilla.h"
#include "doctest_compat.h"
#include "editor/browser/editorBrowser.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/browser/widget/scintilla/ScintillaTextModel.h"
#include "editor/common/core/editOperation.h"

namespace {

namespace scintillaeditor = nextpilot::plotscope::scintillaeditor;
namespace editor = nextpilot::plotscope::editor;
namespace workbench = nextpilot::plotscope::workbench;

QApplication *app()
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    static int _argc = 1;
    static QApplication application(_argc, _argv);
    return &application;
}

workbench::IResourceEditorInput makeRef(const QTemporaryDir &dir, const char *name, const QByteArray &content)
{
    const QString path = dir.filePath(QLatin1String(name));
    QFile f(path);
    f.open(QIODevice::WriteOnly | QIODevice::Truncate);
    f.write(content);
    f.close();
    return workbench::IResourceEditorInput{path, QStringLiteral("text/plain"), QStringLiteral("contract.cpp")};
}

// Scintilla 的通知走 idle：编程改可视区/选区后要让事件循环转几圈才拿得到。
void pump()
{
    for (int i = 0; i < 20; ++i)
        QApplication::processEvents(QEventLoop::AllEvents, 10);
}

// QApplication 必须先于任何 QWidget 构造：基类夹具在成员之前跑，承载这一步。
struct Fixture
{
    Fixture() { (void)app(); }
};

struct TestEditor : Fixture
{
    explicit TestEditor(const QByteArray &text) : ref(makeRef(dir, "contract.cpp", text))
    {
        editorWidget.applyModelText(text);
        editorWidget.show();
        pump();
    }

    QTemporaryDir dir;
    workbench::IResourceEditorInput ref;
    scintillaeditor::ScintillaEditorWidget editorWidget{nullptr, ref, nullptr, nullptr};
};

} // namespace

TEST_CASE("ICodeEditor 契约：getValue/setValue 与内容事件")
{
    TestEditor t("alpha\nbeta\ngamma\n");
    editor::ICodeEditor *codeEditor = &t.editorWidget;

    CHECK(codeEditor->getValue() == QStringLiteral("alpha\nbeta\ngamma\n"));

    int contentEvents = 0;
    double lastVersionId = -1.0;
    std::unique_ptr<nextpilot::plotscope::base::IDisposable> subscription = codeEditor->onDidChangeModelContent(
        [&contentEvents, &lastVersionId](const editor::IModelContentChangedEvent &event) {
            ++contentEvents;
            lastVersionId = event.versionId; // 负载是事件时刻快照，非回调回读 getter
        });
    REQUIRE(subscription != nullptr);

    codeEditor->setValue(QStringLiteral("one\ntwo\n"));
    CHECK(codeEditor->getValue() == QStringLiteral("one\ntwo\n"));
    // 基准 ITextModel 事件不分写入来源，置值同样通知。
    CHECK(contentEvents >= 1);
    CHECK(lastVersionId >= 0.0); // payload 携带到事件代际快照

    const int afterSetValue = contentEvents;
    subscription->dispose();
    codeEditor->setValue(QStringLiteral("three\n"));
    // 退订走 dispose（对位基准 Event 的 dispose 语义：LambdaDisposable 析构不自动撤销）。
    CHECK(contentEvents == afterSetValue);
}

TEST_CASE("ICodeEditor 契约：位置与选区")
{
    TestEditor t("alpha\nbeta\ngamma\n");
    editor::ICodeEditor *codeEditor = &t.editorWidget;

    codeEditor->setPosition(editor::core::Position{2, 3});
    const editor::core::Position position = codeEditor->getPosition();
    CHECK(position.lineNumber == 2);
    CHECK(position.column == 3);

    codeEditor->setSelection(editor::core::Selection(1, 2, 1, 5));
    const QList<editor::core::Selection> selections = codeEditor->getSelections();
    REQUIRE(selections.size() == 1);
    CHECK(selections.first().selectionStartLineNumber() == 1);
    CHECK(selections.first().selectionStartColumn() == 2);
    CHECK(selections.first().positionColumn() == 5);

    int selectionEvents = 0;
    int selectionRows = 0;
    auto subscription = codeEditor->onDidChangeCursorSelection(
        [&selectionEvents, &selectionRows](const editor::ICursorSelectionChangedEvent &event) {
            ++selectionEvents;
            selectionRows = event.selection.positionLineNumber(); // 负载携带当前选区快照
            CHECK(event.oldSelections.has_value());               // 基准每次通知携带变化前选区
        });
    REQUIRE(subscription != nullptr);
    codeEditor->setSelections({editor::core::Selection(3, 1, 3, 4)});
    CHECK(selectionEvents >= 1);
    const QList<editor::core::Selection> updated = codeEditor->getSelections();
    REQUIRE(updated.size() == 1);
    CHECK(updated.first().selectionStartLineNumber() == 3);
    CHECK(updated.first().positionColumn() == 4);
}

TEST_CASE("ICodeEditor 契约：可见区与滚动")
{
    QByteArray text;
    for (int i = 0; i < 400; ++i)
        text += "line " + QByteArray::number(i) + "\n";
    TestEditor t(text);
    editor::ICodeEditor *codeEditor = &t.editorWidget;

    // getScrollTop/getScrollLeft 对位 editorBrowser.ts:979/965：都是像素量（未滚动时为 0）。
    CHECK(codeEditor->getScrollTop() == 0);
    CHECK(codeEditor->getScrollLeft() == 0);
    // getScrollWidth/getScrollHeight 对位 :961/:975：内容宽高（像素）。
    CHECK(codeEditor->getScrollWidth() > 0);
    const int lineHeight0 = static_cast<int>(t.editorWidget.send(SCI_TEXTHEIGHT, 0));
    REQUIRE(lineHeight0 > 0);
    // 内容高度按 Scintilla 文档行数口径：末尾 '\n' 产生一个空行，故实际行数为文档
    // SCI_GETLINECOUNT（此处 401），而非源文件循环次数 400；getScrollHeight 按同一口径推导。
    const int docLineCount = static_cast<int>(t.editorWidget.send(SCI_GETLINECOUNT));
    CHECK(codeEditor->getScrollHeight() == docLineCount * lineHeight0);
    const QList<editor::core::Range> ranges = codeEditor->getVisibleRanges();
    REQUIRE(ranges.size() == 1);
    CHECK(ranges.first().startLineNumber == 1);
    CHECK(ranges.first().startColumn == 1);
    CHECK(ranges.first().endLineNumber >= 1);

    int scrollEvents = 0;
    int scrollTopSnapshot = -1;
    auto subscription =
        codeEditor->onDidScrollChange([&scrollEvents, &scrollTopSnapshot](const editor::IScrollEvent &event) {
            ++scrollEvents;
            scrollTopSnapshot = event.scrollTop; // 负载是事件时刻滚动量快照
            CHECK(event.scrollTopChanged);
        });
    REQUIRE(subscription != nullptr);
    t.editorWidget.send(SCI_SETFIRSTVISIBLELINE, 120);
    pump();
    // 像素口径：首可见行 120 × 行高（Scintilla 垂直滚动以行为单位，像素与行严格成比例）。
    const int expectedTop = 120 * lineHeight0;
    CHECK(codeEditor->getScrollTop() == expectedTop);
    CHECK(scrollEvents >= 1);
    CHECK(scrollTopSnapshot == expectedTop); // payload 与 getScrollTop 同源
    // 滚动后可见区起点跟随首可见行（0 基 120 → 行 121）。
    const QList<editor::core::Range> scrolled = codeEditor->getVisibleRanges();
    REQUIRE(scrolled.size() == 1);
    CHECK(scrolled.first().startLineNumber == 121);
}

TEST_CASE("ICodeEditor 契约：executeEdits 整批一个撤销单元")
{
    TestEditor t("alpha\nbeta\ngamma\n");
    editor::ICodeEditor *codeEditor = &t.editorWidget;

    QList<editor::core::ISingleEditOperation> edits;
    editor::core::ISingleEditOperation first;
    first.range = editor::core::Range(1, 1, 1, 6);
    first.text = QStringLiteral("ALPHA");
    edits.append(first);
    editor::core::ISingleEditOperation second;
    second.range = editor::core::Range(3, 1, 3, 6);
    second.text = QStringLiteral("GAMMA");
    edits.append(second);

    CHECK(codeEditor->executeEdits(QStringLiteral("test.batch"), edits));
    CHECK(codeEditor->getValue() == QStringLiteral("ALPHA\nbeta\nGAMMA\n"));

    // 空批次不下发（对位基准 executeEdits 空数组直接返回）。
    CHECK_FALSE(codeEditor->executeEdits(QStringLiteral("test.batch"), {}));

    // 整批可一次撤销回原状（批次外无孤立撤销单元）。
    codeEditor->getModel()->undo();
    CHECK(codeEditor->getValue() == QStringLiteral("alpha\nbeta\ngamma\n"));
}

TEST_CASE("ICodeEditor 契约：pushUndoStop/popUndoStop 配对承载撤销单元")
{
    TestEditor t("alpha\nbeta\n");
    editor::ICodeEditor *codeEditor = &t.editorWidget;

    CHECK(codeEditor->pushUndoStop());
    t.editorWidget.send(SCI_INSERTTEXT, 0, reinterpret_cast<sptr_t>("X\n"));
    CHECK(codeEditor->popUndoStop());
    CHECK(codeEditor->getValue() == QStringLiteral("X\nalpha\nbeta\n"));

    codeEditor->getModel()->undo();
    CHECK(codeEditor->getValue() == QStringLiteral("alpha\nbeta\n"));
}

// ---- 装饰组（对位 ICodeEditor 装饰面 :672/:1059/:1064/:1077/:1343）----

TEST_CASE("ICodeEditor 契约：deltaDecorations 增删查与 id 回收")
{
    TestEditor t("alpha\nbeta\ngamma\n");
    editor::ICodeEditor *codeEditor = &t.editorWidget;

    int events = 0;
    auto sub =
        codeEditor->onDidChangeModelDecorations([&events](const editor::IModelDecorationsChangedEvent &) { ++events; });
    REQUIRE(sub != nullptr);

    editor::IModelDeltaDecoration first;
    first.range = editor::core::Range(1, 1, 1, 6);
    first.options.className = QStringLiteral("hl");
    editor::IModelDeltaDecoration second;
    second.range = editor::core::Range(3, 1, 3, 6);
    second.options.className = QStringLiteral("hl");

    const QStringList ids = codeEditor->deltaDecorations({}, {first, second});
    REQUIRE(ids.size() == 2);
    CHECK(events == 1);

    // 经基类指针查询：按行、按区间反查都命中，options 指向落表值。
    CHECK(codeEditor->getLineDecorations(1).size() == 1);
    CHECK(codeEditor->getLineDecorations(2).isEmpty());
    CHECK(codeEditor->getDecorationsInRange(editor::core::Range(1, 1, 3, 6)).size() == 2);
    CHECK(codeEditor->getLineDecorations(1).first().options->className == QStringLiteral("hl"));

    // 回收一个 id：该行不再命中，事件再发一次。
    codeEditor->deltaDecorations({ids.first()}, {});
    CHECK(codeEditor->getLineDecorations(1).isEmpty());
    CHECK(codeEditor->getLineDecorations(3).size() == 1);
    CHECK(events == 2);

    // 重复删除不存在的 id 幂等：不新增事件、不改表。
    codeEditor->deltaDecorations({ids.first()}, {});
    CHECK(events == 2);
    CHECK(codeEditor->getLineDecorations(3).size() == 1);
}

TEST_CASE("IActiveCodeEditor 契约：changeDecorations 经 accessor 批量增删，整批一次事件")
{
    TestEditor t("alpha\nbeta\n");
    // changeDecorations 对位基准归 IActiveCodeEditor（editorBrowser.ts:1343）。
    editor::IActiveCodeEditor *codeEditor = &t.editorWidget;

    int events = 0;
    auto sub =
        codeEditor->onDidChangeModelDecorations([&events](const editor::IModelDecorationsChangedEvent &) { ++events; });
    REQUIRE(sub != nullptr);

    QString added;
    codeEditor->changeDecorations([&added](editor::IModelDecorationsChangeAccessor &accessor) {
        editor::IModelDeltaDecoration delta;
        delta.range = editor::core::Range(2, 1, 2, 5);
        delta.options.className = QStringLiteral("mark");
        added = accessor.addDecoration(delta);
    });
    CHECK_FALSE(added.isEmpty());
    CHECK(codeEditor->getLineDecorations(2).size() == 1);
    // 整批（本例一次 add）完成后只发一次事件。
    CHECK(events == 1);

    codeEditor->changeDecorations(
        [&added](editor::IModelDecorationsChangeAccessor &accessor) { accessor.removeDecoration(added); });
    CHECK(codeEditor->getLineDecorations(2).isEmpty());
    CHECK(events == 2);
}

TEST_CASE("EditorDecorationsCollection 契约：set/append/clear 记账与 glyph margin 同步")
{
    TestEditor t("alpha\nbeta\ngamma\n");
    // createDecorationsCollection 对位 codeEditorWidget.ts:1330（具体类成员），
    // 集合类 EditorDecorationsCollection 对位 :2431-2520。
    auto collection = t.editorWidget.createDecorationsCollection();
    REQUIRE(collection != nullptr);
    CHECK(collection->length() == 0);

    editor::IModelDeltaDecoration first;
    first.range = editor::core::Range(1, 1, 1, 6);
    first.options.glyphMarginClassName = QStringLiteral("codicon codicon-debug-breakpoint");
    editor::IModelDeltaDecoration second;
    second.range = editor::core::Range(3, 1, 3, 6);
    second.options.glyphMarginClassName = QStringLiteral("codicon codicon-debug-stackframe");
    second.options.isWholeLine = true;
    second.options.className = QStringLiteral("debug-top-stack-frame-line");

    const QStringList ids = collection->set({first, second});
    REQUIRE(ids.size() == 2);
    CHECK(collection->length() == 2);
    CHECK(collection->getRanges().size() == 2);
    // getRange 越界与负索引返回空（对位基准 this._decorationIds[index] 未命中）。
    CHECK_FALSE(collection->getRange(5).has_value());
    CHECK(collection->getRange(0).has_value());

    // glyph margin 图元随集合增删：内核 marker 掩码非 0，清空后归 0。
    CHECK((t.editorWidget.send(SCI_MARKERGET, 0) & (1u << 0)) != 0);
    CHECK((t.editorWidget.send(SCI_MARKERGET, 2) & (1u << 1)) != 0);
    // 整行背景类名（对位 .debug-top-stack-frame-line）另占一个 SC_MARK_BACKGROUND marker。
    CHECK((t.editorWidget.send(SCI_MARKERGET, 2) & (1u << 2)) != 0);

    // 整行装饰在范围内每行都画（本例单行 range）。
    collection->clear();
    CHECK(collection->length() == 0);
    CHECK(collection->getRanges().isEmpty());
    CHECK(t.editorWidget.getLineDecorations(1).isEmpty());
    CHECK((t.editorWidget.send(SCI_MARKERGET, 0) & (1u << 0)) == 0);
    CHECK((t.editorWidget.send(SCI_MARKERGET, 2) & (1u << 2)) == 0);

    // append 累加、目标 id 追加在后（对位基准 append = deltaDecorations([], new) 后 concat）。
    const QStringList appended = collection->append({first});
    REQUIRE(appended.size() == 1);
    CHECK(collection->length() == 1);
    CHECK(collection->has(t.editorWidget.getLineDecorations(1).first()));
}

// ---- 选项组（对位 ICodeEditor 选项面 :647/:905/:910/:915，updateOptions 承 editorCommon.ts:250）----

TEST_CASE("ICodeEditor 契约：选项读默认、改值经基类指针可达并发事件")
{
    TestEditor t("alpha\nbeta\n");
    editor::ICodeEditor *codeEditor = &t.editorWidget;

    // 默认：未 updateOptions 时 raw 全空，getOption 取不到值。
    const editor::config::IEditorOptions initial = codeEditor->getRawOptions();
    CHECK_FALSE(initial.readOnly.has_value());
    const std::any none = codeEditor->getOption(editor::config::EditorOption::readOnly);
    CHECK_FALSE(none.has_value());
    CHECK(&codeEditor->getOptions() != nullptr);

    int events = 0;
    bool readOnlyFlagged = false;
    auto sub = codeEditor->onDidChangeConfiguration(
        [&events, &readOnlyFlagged](const editor::config::ConfigurationChangedEvent &event) {
            ++events;
            readOnlyFlagged = event.hasChanged(editor::config::EditorOption::readOnly);
        });
    REQUIRE(sub != nullptr);

    editor::config::IEditorOptions patch;
    patch.readOnly = true;
    patch.ariaLabel = QStringLiteral("code cell");
    codeEditor->updateOptions(patch);

    // 经基类指针读回：raw 反映传入值，computed 按 EditorOption 取生效值。
    // 负载口径：变化的那一项必须被置位（对位 hasChanged(EditorOption.readOnly)），未改项为 false。
    CHECK(readOnlyFlagged);
    const editor::config::IEditorOptions raw = codeEditor->getRawOptions();
    REQUIRE(raw.readOnly.has_value());
    CHECK(raw.readOnly.value_or(false) == true);
    REQUIRE(raw.ariaLabel.has_value());
    CHECK(raw.ariaLabel.value_or(QString()) == QStringLiteral("code cell"));

    const std::any ro = codeEditor->getOption(editor::config::EditorOption::readOnly);
    REQUIRE(ro.has_value());
    CHECK(std::any_cast<bool>(ro) == true);
    const std::any label = codeEditor->getOption(editor::config::EditorOption::ariaLabel);
    REQUIRE(label.has_value());
    CHECK(std::any_cast<QString>(label) == QStringLiteral("code cell"));

    // getOptions() 的计算视图与 getOption 一致。
    const std::any viaOptions = codeEditor->getOptions().get(editor::config::EditorOption::readOnly);
    REQUIRE(viaOptions.has_value());
    CHECK(std::any_cast<bool>(viaOptions) == true);
    CHECK(events == 1);

    // 再次 updateOptions 仅改部分项：未提及的项保留，事件再发一次。
    editor::config::IEditorOptions patch2;
    patch2.readOnly = false;
    codeEditor->updateOptions(patch2);
    CHECK(std::any_cast<bool>(codeEditor->getOption(editor::config::EditorOption::readOnly)) == false);
    CHECK(codeEditor->getRawOptions().ariaLabel.has_value());
    CHECK(events == 2);
}

// ---- 滚动/布局面（对位 ICodeEditor 滚动组 :819/:992/:1102）----

TEST_CASE("ICodeEditor 契约：setScrollPosition/getLayoutInfo/onDidLayoutChange")
{
    // 足够多行使首可见行可被推动（视口约容纳数十行，内容需远超一屏才能滚动）。
    QByteArray scrollText;
    for (int i = 1; i <= 200; ++i)
        scrollText += "line " + QByteArray::number(i) + "\n";
    TestEditor t(scrollText);
    editor::ICodeEditor *codeEditor = &t.editorWidget;

    // 布局信息经基类指针可读：宽高为正、按屏行数折算视口列。
    const editor::config::EditorLayoutInfo info = codeEditor->getLayoutInfo();
    CHECK(info.width > 0.0);
    CHECK(info.height > 0.0);
    CHECK(info.viewportColumn >= 1.0);

    // setScrollPosition 的 scrollTop 是像素偏移（对位 INewScrollPosition）：像素 → 首可见行。
    // Scintilla 垂直滚动只到行边界，故像素取整到行（内核能力边界，与 getScrollTop 互为逆映射）。
    const int lineHeight = static_cast<int>(t.editorWidget.send(SCI_TEXTHEIGHT, 0));
    REQUIRE(lineHeight > 0);
    editor::INewScrollPosition pos;
    pos.scrollLeft = 0;
    pos.scrollTop = lineHeight * 5;
    codeEditor->setScrollPosition(pos, editor::ScrollType::Immediate);
    CHECK(codeEditor->getScrollTop() == lineHeight * 5);
    // setScrollTop 直接可用（对位 editorBrowser.ts:988）。
    codeEditor->setScrollTop(lineHeight * 7, editor::ScrollType::Immediate);
    CHECK(codeEditor->getScrollTop() == lineHeight * 7);
    // setScrollLeft 直接可用（对位 editorBrowser.ts:984），水平本即像素。
    codeEditor->setScrollLeft(37, editor::ScrollType::Immediate);
    CHECK(codeEditor->getScrollLeft() == 37);

    // onDidLayoutChange 事件可达：resize 触发一次，且负载是事件时刻快照。
    // 对位基准 fire(layoutInfo)：连续两次 resize，前一次回调持有的 info 副本不得被后一次改写。
    QVector<editor::config::EditorLayoutInfo> snapshots;
    auto sub = codeEditor->onDidLayoutChange(
        [&snapshots](const editor::config::EditorLayoutInfo &event) { snapshots.append(event); });
    REQUIRE(sub != nullptr);
    t.editorWidget.resize(641, 481);
    CHECK(snapshots.size() >= 1); // 一次 resize 只发一次
    const double firstWidth = snapshots.isEmpty() ? -1.0 : snapshots.first().width;
    CHECK(firstWidth > 0.0);

    // 第二次 resize 后，第一次回调拿到的快照仍是旧值（证明负载是快照而非回读最新值）。
    t.editorWidget.resize(900, 700);
    REQUIRE(snapshots.size() >= 2);
    CHECK(snapshots.first().width == firstWidth); // 前一次快照未被改写
    CHECK(snapshots.last().width != firstWidth);  // 后一次是新事件时刻快照（尺寸确实变化）
}

// ---- ITextModel 装饰查询（IL43YG，对位 model.ts:1153/:1174/:1188）----

TEST_CASE("ITextModel 契约：装饰查询 getLinesDecorations/getAllDecorations/getOverviewRulerDecorations")
{
    TestEditor t("l1\nl2\nl3\nl4\nl5\n");
    editor::ICodeEditor *codeEditor = &t.editorWidget;
    editor::ITextModel *model = codeEditor->getModel();
    REQUIRE(model != nullptr);

    // 空表：三条查询都返回空（对位基准：无装饰时空数组）。
    CHECK(model->getAllDecorations().isEmpty());
    CHECK(model->getLinesDecorations(1, 5).isEmpty());
    CHECK(model->getOverviewRulerDecorations().isEmpty());

    // 下推两条装饰：第一条跨行 2-3 且带 overviewRuler，第二条在第 4 行不带 overviewRuler。
    editor::IModelDeltaDecoration first;
    first.range = editor::core::Range(2, 1, 3, 3);
    first.options.overviewRuler = editor::IModelDecorationOverviewRulerOptions{};
    editor::IModelDeltaDecoration second;
    second.range = editor::core::Range(4, 1, 4, 5);
    const QStringList ids = codeEditor->deltaDecorations({}, {first, second});
    REQUIRE(ids.size() == 2);

    // getAllDecorations：经 ITextModel* 断言全量可达。
    const QList<editor::IModelDecoration> all = model->getAllDecorations();
    CHECK(all.size() == 2);

    // getLinesDecorations：对位基准 textModel.ts:1813 的相交语义——构造行区间后走区间树查相交项，
    // 非"被行区间完全包含"。第一条 range(2,1)-(3,3) 与 [2,3]/[2,2]/[3,3] 均相交；第二条在第 4 行。
    CHECK(model->getLinesDecorations(2, 2).size() == 1);
    CHECK(model->getLinesDecorations(2, 3).size() == 1); // 第一条相交命中；第二条(行4)不相交
    CHECK(model->getLinesDecorations(3, 3).size() == 1); // 跨行装饰尾行仍相交
    CHECK(model->getLinesDecorations(4, 4).size() == 1); // 命中第二条
    CHECK(model->getLinesDecorations(1, 1).isEmpty());

    // getOverviewRulerDecorations：只返回带 overviewRuler 的那条。
    const QList<editor::IModelDecoration> ruler = model->getOverviewRulerDecorations();
    REQUIRE(ruler.size() == 1);
    CHECK(ruler.first().options != nullptr);

    // ownerId 过滤：本仓装饰归属者为 "editor"（载体差异），传匹配值保留、不匹配值过滤为空。
    CHECK(model->getAllDecorations(QStringLiteral("editor")).size() == 2);
    CHECK(model->getAllDecorations(QStringLiteral("other")).isEmpty());
}

// ---- 编辑器类型判别（对位 editorBrowser.ts:1478 isCodeEditor / :1510 getCodeEditor）----

TEST_CASE("编辑器契约：getEditorType/isCodeEditor/getCodeEditor 对位基准")
{
    TestEditor t("x\n");
    editor::ICodeEditor *codeEditor = &t.editorWidget;

    // 对位基准 EditorType.ICodeEditor = 'vs.editor.ICodeEditor'（editorCommon.ts:741）。
    CHECK(codeEditor->getEditorType() == QStringLiteral("vs.editor.ICodeEditor"));
    CHECK(editor::isCodeEditor(codeEditor));
    CHECK(editor::getCodeEditor(codeEditor) == codeEditor);

    // widget 同时满足 IActiveCodeEditor（对位 IActiveCodeEditor extends ICodeEditor）。
    editor::IActiveCodeEditor *active = &t.editorWidget;
    REQUIRE(active != nullptr);
    CHECK(editor::isCodeEditor(active)); // 继承面的 getEditorType 同样可达
}

// ---- 接口判别（对位 editorBrowser.ts:1478 isCodeEditor / :1510 getCodeEditor）----

TEST_CASE("ICodeEditor 契约：widget 同时可 qobject_cast 到 ICodeEditor 与 IActiveCodeEditor")
{
    TestEditor t("alpha\n");
    // 两条 Q_INTERFACES 必须都被 moc 收进元对象：漏一条会让 editorPart / fileActions 拿到空指针，
    // 而编译期不报错（静默回归），故此处以断言钉住。
    auto *asCode = qobject_cast<editor::ICodeEditor *>(&t.editorWidget);
    auto *asActive = qobject_cast<editor::IActiveCodeEditor *>(&t.editorWidget);
    REQUIRE(asCode != nullptr);
    REQUIRE(asActive != nullptr);
    CHECK(asCode == asActive);

    // 类型判别走基准 EditorType 字符串（非 instanceof），值逐字对位 editorCommon.ts:741。
    CHECK(editor::isCodeEditor(asCode));
    CHECK_FALSE(editor::isDiffEditor(static_cast<editor::IDiffEditor *>(nullptr)));
    CHECK(editor::getCodeEditor(asCode) == asCode);
}

// ---- 装饰事件影响面（对位 textModel.ts:2662-2665 checkAffectedAndFire 的四类判据）----

TEST_CASE("ICodeEditor 契约：装饰事件影响面按基准字段判定（glyphMarginClassName/lineNumberClassName）")
{
    TestEditor t("alpha\nbeta\n");
    editor::ICodeEditor *codeEditor = &t.editorWidget;

    editor::IModelDecorationsChangedEvent last{false, false, false, false};
    auto sub = codeEditor->onDidChangeModelDecorations(
        [&last](const editor::IModelDecorationsChangedEvent &event) { last = event; });
    REQUIRE(sub != nullptr);

    // className 只管文字装饰：不得置 affectsLineNumber / affectsGlyphMargin（基准判据只认
    // glyphMarginClassName / lineNumberClassName，不认 className 与 glyphMargin 选项对象）。
    editor::IModelDeltaDecoration textOnly;
    textOnly.range = editor::core::Range(1, 1, 1, 3);
    textOnly.options.className = QStringLiteral("txt");
    REQUIRE(codeEditor->deltaDecorations({}, {textOnly}).size() == 1);
    CHECK_FALSE(last.affectsLineNumber);
    CHECK_FALSE(last.affectsGlyphMargin);

    // lineNumberClassName（model.ts:261）命中 affectsLineNumber。
    editor::IModelDeltaDecoration lineNumberDeco;
    lineNumberDeco.range = editor::core::Range(2, 1, 2, 2);
    lineNumberDeco.options.lineNumberClassName = QStringLiteral("ln");
    REQUIRE(codeEditor->deltaDecorations({}, {lineNumberDeco}).size() == 1);
    CHECK(last.affectsLineNumber);
    CHECK_FALSE(last.affectsGlyphMargin);

    // glyphMarginClassName（model.ts:224）命中 affectsGlyphMargin。
    editor::IModelDeltaDecoration glyphDeco;
    glyphDeco.range = editor::core::Range(1, 1, 1, 2);
    glyphDeco.options.glyphMarginClassName = QStringLiteral("gm");
    REQUIRE(codeEditor->deltaDecorations({}, {glyphDeco}).size() == 1);
    CHECK(last.affectsGlyphMargin);

    // 基准 doFire 只复位 minimap/overviewRuler/glyphMargin 三项，affectsLineNumber 不复位
    // （textModel.ts:2694-2697）：置真后后续事件持续报真，此处钉住该口径。
    editor::IModelDeltaDecoration plain;
    plain.range = editor::core::Range(2, 1, 2, 3);
    REQUIRE(codeEditor->deltaDecorations({}, {plain}).size() == 1);
    CHECK(last.affectsLineNumber);
    CHECK_FALSE(last.affectsGlyphMargin);
}

// ---- 异常行终止符（对位 textModel.ts:742 mightContain / :750 removeUnusualLineTerminators）----

TEST_CASE("ITextModel 契约：mightContainUnusualLineTerminators 与 removeUnusualLineTerminators 保选区")
{
    // 判据算法（对位 textModel.ts:742 buffer.mightContainUnusualLineTerminators）：直接在字节层
    // 验证 U+2028/U+2029 命中与复位。载体差异登记：Scintilla 文档在 UTF-8 codepage 下不保留
    // U+2028 字节（实测 SCI_SETTEXT 吞掉、REPLACETARGET 转 U+FFFD），故正向判据不能在 widget
    // 文档层构造，改由纯字节判据函数验证算法本体；widget 层只验证无异常终止符时的契约行为。
    const QByteArray withLS("ab\xE2\x80\xA8"
                            "cd\n");
    const QByteArray withPS("ab\xE2\x80\xA9"
                            "cd\n");
    CHECK(scintillaeditor::ScintillaTextModel::containsUnusualLineTerminatorBytes(withLS));
    CHECK(scintillaeditor::ScintillaTextModel::containsUnusualLineTerminatorBytes(withPS));
    CHECK_FALSE(scintillaeditor::ScintillaTextModel::containsUnusualLineTerminatorBytes(QByteArray("abcd\n")));
    // 非 E2 80 [A8|A9] 序列不得误判（边界：前缀命中但尾字节不符）。
    CHECK_FALSE(scintillaeditor::ScintillaTextModel::containsUnusualLineTerminatorBytes(QByteArray("ab\xE2\x80\xA7"
                                                                                                   "cd\n")));

    TestEditor t(QByteArray("abcd\n"));
    editor::ICodeEditor *codeEditor = &t.editorWidget;
    editor::ITextModel *model = codeEditor->getModel();
    REQUIRE(model != nullptr);

    // 无异常终止符时判据为假。
    CHECK_FALSE(model->mightContainUnusualLineTerminators());

    // 主选区落在行 1 末（a b c d 共 4 个字符 → 光标在列 5）。
    codeEditor->setSelections({editor::core::Selection::collapsed(1, 5)});
    pump();
    model->removeUnusualLineTerminators(codeEditor->getSelections());

    // 无异常终止符时 remove 幂等：文本与选区不变（对位基准 findMatches 空命中不产生编辑）。
    CHECK(model->getValue() == QStringLiteral("abcd\n"));
    const editor::core::Position caret = codeEditor->getPosition();
    CHECK(caret.lineNumber == 1);
    CHECK(caret.column == 5);

    // 再次调用仍幂等，判据持续为假。
    model->removeUnusualLineTerminators({});
    CHECK(model->getValue() == QStringLiteral("abcd\n"));
    CHECK_FALSE(model->mightContainUnusualLineTerminators());
}
