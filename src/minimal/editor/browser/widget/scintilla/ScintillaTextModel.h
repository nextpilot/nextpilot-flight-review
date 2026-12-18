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
    int getLineMaxColumn(int lineNumber) const override;
    QString getValueInRange(const editor::core::Range &range) const override;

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
