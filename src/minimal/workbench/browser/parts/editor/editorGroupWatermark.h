#pragma once

#include <QIcon>
#include <QList>
#include <QPixmap>
#include <QString>
#include <QWidget>

#include <functional>

#include "platform/theme/common/theme.h"

class QLabel;
class QVBoxLayout;

namespace nextpilot::plotscope::workbench {

// 空组水印的一条快捷键（对位 VSCode `editorGroupWatermark.ts` 的 WatermarkEntry）：
// 文案 + 图标 + 键位由组合根注入，本控件只负责呈现与点击转发。
struct WatermarkEntry
{
    QString command;    // 命令 id：点击该条目执行的命令
    QString label;      // 条目文案（基准 watermarkEntry.text）
    QIcon icon;         // 条目图标（基准 Codicon）
    QString keybinding; // 键位文本；空串表示该命令没有绑定，条目不渲染（基准 filterEntries）
};

// 对位 benchmark 水印条目 `newUntitledFile` 指向的命令 id
// （editorGroupWatermark.ts:76；基准 fileConstants.ts:48 亦有同名常量）。
// 字面量只留在本文件，消费点（组合根 ＋ 按钮回调）引用本常量。
constexpr const char *NEW_UNTITLED_FILE_COMMAND_ID = "workbench.action.files.newUntitledFile";

// 编辑器空组水印（对位 VSCode `EditorGroupWatermark`：editorGroupWatermark.ts +
// media/editorgroupview.css 的 `.editor-group-watermark`）。
//
// 基准语义：编辑器组永不消失，关掉组内最后一个编辑器后组变成"空组"——页签条不渲染
// （基准 `.tabs.hidden`），中央显示水印：居中的字标（letterpress，≤256px）+ 竖向快捷键
// 条目列表（≤5 条，点一条执行对应命令）。组内容器高度 ≤478px 或不止一个组时只留字标，
// 快捷键列表隐藏（基准 CSS 的 max-height 与 .content > .watermark 规则）。
class EditorGroupWatermark : public QWidget
{
    Q_OBJECT

public:
    explicit EditorGroupWatermark(QWidget *parent = nullptr);

    void setEntries(const QList<WatermarkEntry> &entries);
    void setCommandHandler(std::function<void(const QString &)> handler);
    // 基准「不止一个编辑器组时隐藏快捷键」：由 EditorPart 按组数下发。
    void setCompact(bool compact);
    // 字标随主题切换两套资源（基准 CSS 的 `letterpress-light/dark.svg`）。
    void setScheme(theme::ColorScheme scheme);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void rebuildRows();
    void updateShortcutVisibility();
    void applyBrand();

    QList<WatermarkEntry> m_entries;
    std::function<void(const QString &)> m_handler;
    QWidget *m_body = nullptr; // 居中块（基准 .editor-group-watermark，max-width 320）
    QLabel *m_brand = nullptr; // 字标（基准 .letterpress）
    QPixmap m_logo;            // 当前主题的字标图，随组尺寸等比缩放
    theme::ColorScheme m_scheme = theme::ColorScheme::DARK;
    QWidget *m_shortcuts = nullptr; // 条目列表（基准 .shortcuts）
    QVBoxLayout *m_shortcutLayout = nullptr;
    bool m_compact = false;
};

} // namespace nextpilot::plotscope::workbench
