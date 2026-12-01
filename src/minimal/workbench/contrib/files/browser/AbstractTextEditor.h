#pragma once

#include <QMetaObject>
#include <QPlainTextEdit>

#include <memory>

class QKeyEvent;
class QPaintEvent;
class QResizeEvent;

namespace nextpilot::plotscope::workbench {
class IThemeService;
}

namespace nextpilot::plotscope::workbench::files {

class FindController;
class FindWidget;
class LineNumbers;
class SyntaxHighlighter;

// 文本编辑器基类。对位 VSCode `AbstractTextEditor`
// （`vs/workbench/browser/parts/editor/textEditor.ts`）：只管编辑视图与编辑器动作，
// 不认识文件、不落盘、不判脏。
//
// Qt 侧差异：VSCode 的 AbstractTextEditor 是 EditorPane 容器、内嵌 CodeEditorWidget；
// 本仓编辑器面板自带容器，故 QPlainTextEdit 同时承担这两层的编辑面，类名与继承关系
// 仍按 VSCode：`TextFileEditor` 继承本类。
//
// 编辑辅助能力（A0-M7i）：行号、语法高亮、查找替换、缩进与自动缩进、
// 括号匹配与自动补全、当前行高亮。只做到「看得懂、改得动」这一档，
// 不含符号表、代码补全、LSP 与代码折叠。
class AbstractTextEditor : public QPlainTextEdit
{
public:
    explicit AbstractTextEditor(QWidget *parent = nullptr, IThemeService *theme = nullptr);
    ~AbstractTextEditor() override;

    // 按文件路径选语法规则集；无规则时不装配高亮器。
    // 无 VSCode 对位：VSCode 由 IModelService 在 setInput 时按 languageId 建 tokenization。
    void setLanguageFromPath(const QString &path);

    // --- 行号 ---
    int lineNumbersWidth() const;
    // 无 VSCode 对位：QPlainTextEdit 的块几何是 protected，绘制入口只能留在子类。
    void paintLineNumbers(QPaintEvent *event);

    // --- 定位与查找 ---
    // 光标落到第 line 行（1 起）并让该行居中可见；越界按边界夹取。
    // 对位 VSCode `ICodeEditor.revealLineInCenter`。
    void revealLineInCenter(int line);
    // 无 VSCode 对位：Ctrl+F/Ctrl+H 的本地入口，VSCode 由 FindController.start 触发。
    void revealFindWidget(bool withReplace);
    // 无 VSCode 对位：Qt 侧浮层定位（VSCode 的 FindWidget 自算布局）。
    void layoutFindWidget();
    FindController *findController() const { return m_findController.get(); }

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    QColor colorOf(const QString &token) const;
    void updateLineNumbersWidth(int blockCount);
    void updateLineNumbers(const QRect &rect, int dy);
    void refreshExtraSelections();
    void insertAutoIndent();
    void indentSelection(bool outdent);
    bool tryAutoCloseBracket(QKeyEvent *event);

    IThemeService *m_themeService = nullptr;
    QMetaObject::Connection m_themeConnection;
    LineNumbers *m_lineNumbers = nullptr;
    SyntaxHighlighter *m_highlighter = nullptr;
    FindWidget *m_findWidget = nullptr;
    // 值语义所有权：FindController 不是 QObject，不随父对象析构，必须由编辑器持有。
    std::unique_ptr<FindController> m_findController;
};

} // namespace nextpilot::plotscope::workbench::files
