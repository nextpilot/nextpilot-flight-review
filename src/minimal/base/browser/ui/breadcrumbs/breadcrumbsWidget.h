#pragma once

#include <QColor>
#include <QWidget>
#include <QTreeWidget>
#include <QString>
#include <QList>
#include <QVariant>

#include <functional>
#include <optional>

class QHBoxLayout;
class QKeyEvent;
class QTreeWidgetItem;

namespace nextpilot::plotscope::scintillaeditor {

// 主题取色回调：对位基准 base/breadcrumbsWidget.ts 靠 CSS 类名外部着色（base 层不认识
// IThemeService）。Qt 侧无 CSS 变量，改由宿主注入取色函数；base 控件不反向依赖 workbench。
using BreadcrumbColorProvider = std::function<QColor(const QString &token)>;

// 面包屑条高度：对位 VSCode breadcrumbs 控制条 22px（breadcrumbscontrol.css 的
// picker line-height:22px / item height:100%）。
inline constexpr int kBreadcrumbsHeight = 22;

// 面包屑一段：对位 VSCode base/browser/ui/breadcrumbs/breadcrumbsWidget.ts 的 BreadcrumbsItem 接口。
// 本仓把基准的"接口 + 渲染期取图标"合成为一个值对象：iconId 由调用方按自己的符号分类
// 填好（base 层不认识业务符号枚举），kindRank 仅供 picker 的 type 排序使用，语义由调用方定义。
struct BreadcrumbsItem
{
    QString name;
    QString iconId;
    int kindRank = 0;
    int line = 1;                    // 1 基行号，点击 reveal 用。
    QList<BreadcrumbsItem> children; // 子项，供 picker 弹层列出候选。
};

// 对位基准 IBreadcrumbsWidgetStyles（breadcrumbsWidget.ts:23）：主题色的可选覆盖。
// C++ 无 `string | undefined` 的字面形态，未给即 std::nullopt。
struct IBreadcrumbsWidgetStyles
{
    std::optional<QString> breadcrumbsBackground;
    std::optional<QString> breadcrumbsForeground;
    std::optional<QString> breadcrumbsHoverForeground;
    std::optional<QString> breadcrumbsFocusForeground;
    std::optional<QString> breadcrumbsFocusAndSelectionForeground;
};

// 对位基准 IBreadcrumbsItemEvent（breadcrumbsWidget.ts:31）：某段被选中/聚焦的事件负载。
// 承载：基准 `node: HTMLElement` 是渲染期 DOM 节点，Qt 侧对应段控件（可为空表示无控件）；
// `payload: unknown` 由 QVariant 承载。
struct IBreadcrumbsItemEvent
{
    enum class Type
    {
        Select,
        Focus
    };

    Type type = Type::Select;
    BreadcrumbsItem item;
    QWidget *node = nullptr;
    QVariant payload;
};

// 面包屑叠加条：对位 VSCode breadcrumbsControl.ts。显示「文件 › 符号 › 子符号」路径，
// 每段带 SymbolKind codicon 图标（breadcrumbs.icons）并可点击跳转或弹出 picker。
class BreadcrumbsWidget final : public QWidget
{
    Q_OBJECT
public:
    explicit BreadcrumbsWidget(QWidget *parent = nullptr, BreadcrumbColorProvider colorProvider = {});

    // 推入路径：fileName 为文件名段，symbols 为符号链，icons 控制是否渲染图标，
    // sortOrder 供 picker 弹层内排序使用，onJump(line) 点击符号段时回调（1 基行）。
    void setPath(const QString &fileName, const QList<BreadcrumbsItem> &symbols, bool icons, const QString &sortOrder,
                 std::function<void(int)> onJump);

    // 主题切换后按 breadcrumb.* token 重取色并重绘各段（对位 registerThemingParticipant）。
    void refreshTheme();

    QString symbolSortOrder() const { return m_sortOrder; }
    QList<BreadcrumbsItem> symbols() const { return m_symbols; }
    QString fileName() const { return m_fileName; }
    int segmentCount() const;

signals:
    // 某段被点击：kindIndex 为符号链下标，file=true 表示文件段；pos 为段全局坐标，供上层定位弹层。
    void segmentPicked(int kindIndex, bool file, const QPoint &pos);
    // 右键"复制符号路径"：对位 VSCode breadcrumbs.copyPath（用 symbolPathSeparator 拼接）。
    void copyPathRequested();

protected:
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    void clearSegments();
    QHBoxLayout *m_layout = nullptr;
    BreadcrumbColorProvider m_colorProvider;
    QList<BreadcrumbsItem> m_symbols;
    QString m_fileName;
    QString m_sortOrder = QStringLiteral("position");
    bool m_icons = true;
};

// 面包屑符号 picker：对位 VSCode BreadcrumbsOutlinePicker（breadcrumbsControl.ts 内的类，
// 基准无独立文件，故并入本 breadcrumbsWidget 同名文件）。点击某符号段后在其下方弹出，
// 树列出该符号为根的子孙符号，键盘上下导航、回车 reveal；焦点行高亮对应焦点预览。
class BreadcrumbsPickerWidget final : public QTreeWidget
{
    Q_OBJECT
public:
    explicit BreadcrumbsPickerWidget(QWidget *parent = nullptr, BreadcrumbColorProvider colorProvider = {});

    // 以 symbol 为根构造符号树；sortOrder 取 position/name/type，对应三路排序。
    void setInput(const BreadcrumbsItem &symbol, const QString &sortOrder);

signals:
    void picked(int line);

protected:
    void keyPressEvent(QKeyEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void activate(QTreeWidgetItem *item);
    void closeSafely();
    BreadcrumbColorProvider m_colorProvider;
};

} // namespace nextpilot::plotscope::scintillaeditor
