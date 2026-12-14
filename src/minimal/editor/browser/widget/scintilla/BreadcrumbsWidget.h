#pragma once

#include "breadcrumbModel.h"

#include <QColor>
#include <QWidget>

#include <functional>

class QHBoxLayout;

namespace nextpilot::plotscope::workbench {
class IThemeService;
}

namespace nextpilot::plotscope::scintillaeditor {

// 面包屑条高度：对位 VSCode breadcrumbs 控制条 22px（breadcrumbscontrol.css 的
// picker line-height:22px / item height:100%）。
inline constexpr int kBreadcrumbsHeight = 22;

// 面包屑叠加条：对位 VSCode breadcrumbsControl.ts。显示 文件 › 符号 › 子符号 路径，
// 每段带 SymbolKind codicon 图标（breadcrumbs.icons）并可点击跳转或弹出 picker。
class BreadcrumbsWidget final : public QWidget
{
    Q_OBJECT
public:
    explicit BreadcrumbsWidget(QWidget *parent = nullptr, workbench::IThemeService *theme = nullptr);

    // 推入路径：fileName 为文件名段，symbols 为符号链，icons 控制是否渲染图标，
    // sortOrder 供 picker 弹层内排序使用，onJump(line) 点击符号段时回调（1 基行）。
    void setPath(const QString &fileName, const QList<BreadcrumbSymbol> &symbols, bool icons, const QString &sortOrder,
                 std::function<void(int)> onJump);

    // 主题切换后按 breadcrumb.* token 重取色并重绘各段（对位 registerThemingParticipant）。
    void refreshTheme();

    QString symbolSortOrder() const { return m_sortOrder; }
    QList<BreadcrumbSymbol> symbols() const { return m_symbols; }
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
    workbench::IThemeService *m_theme = nullptr;
    QList<BreadcrumbSymbol> m_symbols;
    QString m_fileName;
    QString m_sortOrder = QStringLiteral("position");
    bool m_icons = true;
};

} // namespace nextpilot::plotscope::scintillaeditor
