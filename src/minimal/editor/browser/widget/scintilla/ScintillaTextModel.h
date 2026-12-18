#pragma once

// 对位 VSCode src/vs/editor/common/model/textModel.ts 的 TextModel：Scintilla 承载下的
// 文本文档模型。基准 TextModel 自带 piece-tree、undo 栈、marker 等全套；本仓的文本、
// 撤销栈与 marker 都由 Scintilla 内核持有，本类只做契约转发（不做第二份文本缓冲，
// 避免两套真相）。
//   ITextModel.undo()/redo()            → undo()/redo()（model.ts:1307/1318 → SCI_UNDO/SCI_REDO）
//   ITextModel.pushStackElement()       → pushStackElement()（model.ts:1242）
//   ITextModel.getValueInRange(range)   → getValueInRange()（model.ts:836）
//   ITextModel.getLineMaxColumn(line)   → getLineMaxColumn()
//   ITextModel.getFullModelRange()      → getFullModelRange()（model.ts:967）

#include "base/common/uri.h"
#include "editor/common/model.h"

#include <QString>

#include <optional>

namespace nextpilot::plotscope::scintillaeditor {

class ScintillaEditorWidget;

// 对位 TextModel：Scintilla 视图的文档模型（契约转发层）。
class ScintillaTextModel final : public editor::ITextModel
{
public:
    explicit ScintillaTextModel(ScintillaEditorWidget *view);

    const foundation::URI &uri() const override;
    int getVersionId() const override;
    QString getValue() const override;
    std::unique_ptr<editor::ITextSnapshot> createSnapshot() const override;
    int getLineCount() const override;
    QString getLineContent(int lineNumber) const override;
    bool isReadonly() const override;
    foundation::Event<void> onDidChangeContent() const override;
    foundation::Event<void> onWillDispose() const override;
    void dispose() override;

    QString getEncoding() const override;
    QString getEOL() const override;
    int tabSize() const override;
    bool insertSpaces() const override;
    QString getLanguageId() const override;

    void pushStackElement() override;
    void undo() override;
    void redo() override;
    bool mightContainUnusualLineTerminators() const override;
    // 纯字节判据（对位 textModel.ts:742 buffer.mightContainUnusualLineTerminators 的算法面）：
    // 扫描 UTF-8 字节找 U+2028(E2 80 A8)/U+2029(E2 80 A9)。抽为静态纯函数，使判据可脱离
    // widget 验证——Scintilla 文档在 UTF-8 codepage 下不保留 U+2028 字节（SETTEXT 吞、
    // REPLACETARGET 转 U+FFFD），载体差异故正向判据须在字节层测。
    static bool containsUnusualLineTerminatorBytes(const QByteArray &text);
    void removeUnusualLineTerminators(const QList<editor::core::Selection> &selections) override;
    int getLineMaxColumn(int lineNumber) const override;
    QString getValueInRange(const editor::core::Range &range) const override;
    // 位置↔偏移（对位 model.ts ITextModel.getOffsetAt/getPositionAt）：Scintilla 载体
    // 以字节位记账，覆写基类按 QString 字符数的默认实现，走 widget 的字节位换算
    // （SCI_LINEFROMPOSITION/GETCOLUMN + positionFromLineColumn），UTF-8 下坐标不漂移。
    int getOffsetAt(const editor::core::Position &position) const override;
    editor::core::Position getPositionAt(int offset) const override;

    // 词查询（对位 model.ts getWordAtPosition）：承载层用 SCI_WORDSTARTPOSITION/END
    // 保住 Scintilla 分词语义（whitespace=true，光标当前词），换算成 1 基 startColumn/endColumn。
    std::optional<editor::core::IWordAtPosition>
    getWordAtPosition(const editor::core::Position &position) const override;

    // 查找（对位 model.ts findMatchesLineByLine）：承载层翻译成 SCI_SEARCHINTARGET，
    // wholeWord/matchCase 由 SearchData 映射到 SCFIND 标志，保住 Scintilla 整词/大小写语义。
    QList<editor::FindMatch> findMatchesLineByLine(const editor::core::Range &searchRange,
                                                   const editor::SearchData &searchData, bool captureMatches,
                                                   int limitResultCount) const override;

    // ITextModel 装饰查询（IL43YG）：从编辑器承载的装饰表只读过滤，经基类指针可达。
    QList<editor::IModelDecoration> getLinesDecorations(int startLineNumber, int endLineNumber,
                                                        const QString &ownerId = {}, bool filterOutValidation = false,
                                                        bool filterFontDecorations = false) const override;
    QList<editor::IModelDecoration> getAllDecorations(const QString &ownerId = {}, bool filterOutValidation = false,
                                                      bool filterFontDecorations = false) const override;
    QList<editor::IModelDecoration> getOverviewRulerDecorations(const QString &ownerId = {},
                                                                bool filterOutValidation = false,
                                                                bool filterFontDecorations = false) const override;

    // 内容代际：由视图在每次文档变更后递增（对位基准 model 的 versionId 单调递增语义）。
    void bumpVersion() { ++m_version; }

private:
    ScintillaEditorWidget *m_view = nullptr;
    mutable foundation::URI m_uri;
    mutable bool m_uriReady = false;
    int m_version = 0;
};

} // namespace nextpilot::plotscope::scintillaeditor
