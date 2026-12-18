#pragma once

#include <QPair>
#include <QVariant>
#include <QWidget>

#include "editor/browser/editorBrowser.h"

#include <functional>
#include <optional>
#include <utility>

class QCheckBox;
class QKeyEvent;
class QLabel;
class QLineEdit;
class QToolButton;

namespace nextpilot::plotscope::scintillaeditor {

// 查找/替换浮层。对位 VSCode `FindWidget`（`vs/editor/contrib/find/browser/findWidget.ts`）：
// 浮在编辑器底部，不占正文布局；输入与选项留在这里，匹配/替换经 ICodeEditor 契约面
// （find / replaceSelection / replaceAll / matchesCount）。关闭时把焦点还给编辑器。
class FindWidget final : public QWidget
{
public:
    explicit FindWidget(editor::ICodeEditor *editor, QWidget *parent = nullptr);

    // 展示浮层，初始查询取编辑器当前选中文本，替换行按 withReplace 展开。
    void reveal(bool withReplace);

protected:
    void keyPressEvent(QKeyEvent *event) override;

private:
    void find(bool backwards);
    void setStatus(const QString &text, bool warn);
    bool matchCase() const;
    bool wholeWord() const;
    bool isRegex() const;
    // 对位基准 FindState.searchScope：勾选"在选中内容中查找"时读取当前选区区间，
    // 未勾选返回 {-1,-1}（全文）。与 find/replaceAll/matchesCount 的 scope 参数同构。
    QPair<int, int> searchScope() const;

    editor::ICodeEditor *m_editor;
    QLineEdit *m_find = nullptr;
    QLineEdit *m_replace = nullptr;
    QLabel *m_status = nullptr;
    QCheckBox *m_caseSensitive = nullptr;
    QCheckBox *m_wholeWord = nullptr;
    QCheckBox *m_regex = nullptr;
    QCheckBox *m_inSelection = nullptr;
    // 勾选"所选"时冻结的选区字节区间；find 会移动选区，故不能每次现读。
    QPair<int, int> m_lockedScope = {-1, -1};
    QToolButton *m_previous = nullptr;
    QToolButton *m_next = nullptr;
    QToolButton *m_close = nullptr;
    QToolButton *m_toggleReplace = nullptr;
    QToolButton *m_replaceOne = nullptr;
    QToolButton *m_replaceAll = nullptr;
};

} // namespace nextpilot::plotscope::scintillaeditor

namespace nextpilot::plotscope::editor {

// 对位 IFindController（findWidget.ts:58）：查找部件对控制器的最小依赖面。
// Promise<string> 以同步 QString 承载。
class IFindController
{
public:
    virtual ~IFindController() = default;
    virtual void replace() = 0;                // :59
    virtual void replaceAll() = 0;             // :60
    virtual QString getGlobalBufferTerm() = 0; // :61
};

// 对位 FindWidgetViewZone（findWidget.ts:90）：查找部件占位视图区（IViewZone）。
struct FindWidgetViewZone
{
    explicit FindWidgetViewZone(int afterLineNumber) : afterLineNumber(afterLineNumber) {}
    int afterLineNumber = 0;        // :91
    int heightInPx = 33;            // :93 FIND_INPUT_AREA_HEIGHT
    bool suppressMouseDown = false; // :94
    QVariant domNode;               // :95 HTMLElement
};

// 对位 ISimpleButtonOpts（findWidget.ts:1388）：按钮配置面。
struct ISimpleButtonOpts
{
    QString label;                                   // :1389
    std::optional<QString> className;                // :1390
    QVariant icon;                                   // :1391 ThemeIcon
    std::function<void()> onTrigger;                 // :1394
    std::function<void(const QVariant &)> onKeyDown; // :1395
};

// 对位 SimpleButton（findWidget.ts:1397）：查找部件内的简单按钮。
// 本仓以数据+回调承载（DOM 以 QVariant），逐字对齐字段。
class SimpleButton
{
public:
    explicit SimpleButton(ISimpleButtonOpts opts) : opts(std::move(opts)) {}
    void trigger() const
    {
        if (opts.onTrigger)
            opts.onTrigger();
    }
    ISimpleButtonOpts opts; // :1398
    QVariant domNode;       // :1399
};

} // namespace nextpilot::plotscope::editor
