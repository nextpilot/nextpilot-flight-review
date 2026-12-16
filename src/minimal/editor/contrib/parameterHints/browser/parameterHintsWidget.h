#pragma once

// parameterHintsWidget.h —— 对位 VSCode
// `editor/contrib/parameterHints/browser/parameterHintsWidget.ts`（1.148.0）。
//
// 基准出处：parameterHintsWidget.ts :36 ParameterHintsWidget（IContentWidget，
// :39 ID = 'editor.widget.parameterHintsWidget'、:184 render(hints)——signatures 列表 +
// activeSignature/activeParameter 高亮、:155 visible class 切换）。
//
// 载体差异（登记）：
//   1. IContentWidget 浮动布局 → editor 子 QWidget 覆层承载（SCI_POINTX/Y 定位，
//      同 renameWidget 载体差异 1）；hint 容器样式收敛为 palette 承载。
//   2. 多 signature 面板切换（overload 计数翻页 UI，:192 multiple）→ 当前签名单行
//      承载（"第 i/共 n" 前缀计数）。
//   3. renderMarkdownDocs 富文档面 → 纯文本承载（markdown 渲染随 workbench 拉起）。

#include <QObject>
#include <QPointer>

class QLabel;

namespace nextpilot::plotscope
{
namespace scintillaeditor
{
class ScintillaEditorWidget;
} // namespace scintillaeditor
} // namespace nextpilot::plotscope

namespace nextpilot::plotscope::editor {
struct SignatureHelp;

// 对位 parameterHintsWidget.ts :36 ParameterHintsWidget。
class ParameterHintsWidget : public QObject
{
    Q_OBJECT
public:
    static constexpr const char *ID = "editor.widget.parameterHintsWidget"; // 对位 :39 逐字

    explicit ParameterHintsWidget(scintillaeditor::ScintillaEditorWidget *editor,
                                  QObject *parent = nullptr);
    ~ParameterHintsWidget() override;

    // 对位 :184 render(hints)：activeSignature 渲染 + activeParameter 加深。
    void render(const SignatureHelp &hints, int line1, int column1);

    // 对位 :155/:170 visible 切换。
    void hide();

    bool isVisible() const;

private:
    QPointer<scintillaeditor::ScintillaEditorWidget> m_editor;
    QLabel *m_label = nullptr;
};

} // namespace nextpilot::plotscope::editor
