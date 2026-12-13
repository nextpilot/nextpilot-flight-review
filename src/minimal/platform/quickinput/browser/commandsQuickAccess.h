#pragma once

#include <QHash>
#include <QStringList>
#include <QWidget>

#include <functional>

class QLabel;
class QLineEdit;
class QTreeWidget;

namespace nextpilot::plotscope::workbench {

class IQuickAccessProvider;

// VS Code 式快速访问面板：MainWindow 的子控件叠加层。
// 同一面板按输入前缀分派 IQuickAccessProvider（默认 / ">" 命令 / ":" 行号），
// 候选由 provider 实时提供，面板统一做模糊打分与排序。
// 子控件而非独立窗口，便于随主窗口截图，也不需要额外的窗口生命周期。
class CommandPalette : public QWidget
{
public:
    struct Item
    {
        QString id;
        QString title;
        QString category;
        QString shortcut;
        QString reason; // 非空 = 灰显
        QString keywords;
        // 对位基准 IQuickPickItem.alwaysShow（quickInput.ts:96）：忽略匹配分数照常展示。
        // goto line 的单候选就必须置真——查询串形如 "-1" / "::0" / "5:3"，
        // 这些字符不在标题里，模糊打分是负分，不豁免就会被过滤成空列表。
        bool alwaysShow = false;
        std::function<void()> action;
    };

    explicit CommandPalette(QWidget *parent = nullptr);

    void setActivationHandler(std::function<void(const QString &)> handler);

    // 注册 provider；前缀空串者为 default。同名前缀后注册覆盖前者。
    // provider 所有权归调用方，面板不析构它。
    void registerProvider(IQuickAccessProvider *provider);

    // 以指定前缀打开面板（""=default；">"=命令；":"=行号）。
    // title 为空时用模式默认标题；非空前缀会预填进输入框。
    void openWithPrefix(const QString &prefix, const QString &title = QString());
    void closePalette();

    QString mode() const { return m_mode; }
    // 输入框原始文本（含模式前缀，如 ">打开设置"）。
    QString query() const;
    // 设置搜索词：保留当前模式前缀（用户靠改写前缀切模式，setQuery 只改词）。
    void setQuery(const QString &query);
    QStringList visibleIds() const;
    int visibleCount() const;
    bool activateCurrent();

    // 最近使用：Palette 实例跨会话保留，打开时命中项排前。
    QStringList mru() const { return m_mru; }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    bool event(QEvent *event) override;

private:
    void rebuild();
    int itemScore(const Item &item, const QString &query) const;
    // prefix → mode 的唯一映射：""=quick、">"=commands、其它已注册前缀=goto、未注册=quick。
    QString modeForPrefix(const QString &prefix) const;
    QString detectPrefix(const QString &text, QString *providerQuery) const;
    IQuickAccessProvider *providerForPrefix(const QString &prefix) const;
    void activateItem(const Item &item);

    QLineEdit *m_input = nullptr;
    QLabel *m_titleLabel = nullptr;
    QTreeWidget *m_list = nullptr;
    QList<Item> m_items;                                // 无 provider 时的一次性回退数据源（兼容纯控件用例）
    QHash<QString, IQuickAccessProvider *> m_providers; // key=prefix，"" 为 default
    QString m_mode = QStringLiteral("quick");
    QStringList m_mru;
    std::function<void(const QString &)> m_activationHandler;
};

} // namespace nextpilot::plotscope::workbench
