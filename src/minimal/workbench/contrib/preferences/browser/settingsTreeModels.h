#pragma once

// 对位 VSCode 1.148.0 settingsTreeModels.ts:604 SettingsTreeModel 与其树元素
// （SettingsTreeGroupElement:70 / SettingsTreeSettingElement:117）：行数据（模型）与行控件
// （视口池）分离——数据行数随配置条目增长，而实例化的行控件数只随可见行数增长。
// 虚拟化视图载体对位 settingsTree.ts:2677 SettingsTree（继承 WorkbenchObjectTree）。
// 纯逻辑层（header-only），可 headless 单测。
//
// 形态差异（如实登记）：基准用 DOM 的 WorkbenchObjectTree + ITreeRenderer 做行模板复用；
// 本仓用配置数据账本 + QAbstractScrollArea 视口裁剪 + 固定行池（见 settingsWidgets.cpp）
// 达成等价的虚拟化行为，不替换控件库（IL2GJ3 §③ 排除项）。

#include "platform/configuration/common/configuration.h"

#include <QJsonValue>
#include <QString>
#include <QVector>

#include <algorithm>
#include <functional>
#include <utility>

namespace nextpilot::plotscope::workbench::settings {

using nextpilot::plotscope::workbench::IConfigurationNode;
using nextpilot::plotscope::workbench::IConfigurationPropertySchema;

// 对位 settingsTree.ts 的两类树元素：
//   SettingsTreeGroupElement → GroupHeader（分组标题，不可编辑的分段行）
//   SettingsTreeSettingElement → Setting（设置行，携带 schema 供控件绑定）
enum class SettingsTreeRowKind
{
    GroupHeader,
    Setting,
};

struct SettingsTreeRow
{
    SettingsTreeRowKind kind = SettingsTreeRowKind::Setting;
    QString key;                       // Setting：配置键；GroupHeader：空
    QString displayName;               // Setting：人类可读名
    QString category;                  // GroupHeader 标题 / Setting 所属 category
    IConfigurationPropertySchema prop; // Setting 携带的 schema（绑定行控件用）
    bool visible = true;               // 过滤后是否可见（GroupHeader：组内是否存在可见 Setting）
};

// 行数据账本。只存数据，不持有任何 QWidget——这是虚拟化的前提：
// 300 个键 = 300 条轻量数据 + 视口窗口内常数个行控件，而非 300 套 QWidget。
class SettingsTreeModel
{
public:
    void setRows(QVector<SettingsTreeRow> rows) { m_rows = std::move(rows); }
    const QVector<SettingsTreeRow> &rows() const { return m_rows; }
    int rowCount() const { return m_rows.size(); }
    const SettingsTreeRow *rowAt(int i) const { return (i >= 0 && i < m_rows.size()) ? &m_rows.at(i) : nullptr; }

    // 过滤后可见的设置行数（对位 visibleSettingCount，不再数 QWidget）。
    int visibleSettingCount() const
    {
        int n = 0;
        for (const auto &r : m_rows)
            if (r.kind == SettingsTreeRowKind::Setting && r.visible)
                ++n;
        return n;
    }

    // 可见设置行在模型中的下标序列（顺序同模型）。
    QVector<int> visibleSettingIndices() const
    {
        QVector<int> out;
        for (int i = 0; i < m_rows.size(); ++i)
            if (m_rows.at(i).kind == SettingsTreeRowKind::Setting && m_rows.at(i).visible)
                out.append(i);
        return out;
    }

    int indexOfKey(const QString &key) const
    {
        for (int i = 0; i < m_rows.size(); ++i)
            if (m_rows.at(i).kind == SettingsTreeRowKind::Setting && m_rows.at(i).key == key)
                return i;
        return -1;
    }

    // 虚拟化窗口：应实例化行控件的模型行下标闭区间 [first, last]（含上下 buffer 行）。
    // 对位 WorkbenchObjectTree 只渲染视口内 + 少量额外行；滚动时窗口平移、行控件复用。
    struct Window
    {
        int first = 0;
        int last = -1;
    };
    Window visibleWindow(int rowHeight, int viewportHeight, int scrollY, int bufferRows = 2) const
    {
        if (m_rows.isEmpty() || rowHeight <= 0)
            return {};
        const int total = static_cast<int>(m_rows.size());
        const int visRows = std::max(1, (viewportHeight + rowHeight - 1) / rowHeight + 2 * bufferRows);
        // first 锚定在 [0, total-visRows]：滚动超出内容时窗口贴住末尾，避免 first>last。
        const int maxFirst = std::max(0, total - visRows);
        const int first = std::min(maxFirst, std::max(0, scrollY / rowHeight - bufferRows));
        const int last = std::min(total - 1, first + visRows - 1);
        return Window{first, last};
    }

private:
    QVector<SettingsTreeRow> m_rows;
};

// 显示名：对位 VSCode setting-item label 的 "组: 可读名"（与 settingsWidgets.cpp 同语义，
// 抽到纯逻辑层供 headless 账本构建复用）。
inline QString displayNameForRow(const IConfigurationPropertySchema &prop)
{
    const QString name = prop.description.isEmpty() ? prop.key : prop.description;
    return prop.category.isEmpty() ? name : prop.category + QStringLiteral(": ") + name;
}

// 从配置 + 包含谓词构建行数据（对位 settingsTreeModels.ts 的分组分段 + settingsTree.ts 的
// category header）：非空 category 的 Setting 按 category 排序并插入 GroupHeader；无 category
// 的散排最后。include 决定 Setting.visible；GroupHeader.visible = 组内是否有可见 Setting。
inline SettingsTreeModel
buildSettingsTreeModel(const QList<IConfigurationNode> &configs,
                       const std::function<bool(const IConfigurationPropertySchema &)> &include)
{
    struct Item
    {
        IConfigurationPropertySchema prop;
    };
    QVector<Item> items;
    for (const auto &cfg : configs)
        for (const auto &prop : cfg.properties)
            items.append(Item{prop});
    std::stable_sort(items.begin(), items.end(), [](const Item &a, const Item &b) {
        if (a.prop.category.isEmpty() != b.prop.category.isEmpty())
            return !a.prop.category.isEmpty();
        return a.prop.category < b.prop.category;
    });

    QVector<SettingsTreeRow> rows;
    QString currentCategory;
    int currentHeader = -1;
    for (const auto &item : items)
    {
        const auto &prop = item.prop;
        if (!prop.category.isEmpty() && prop.category != currentCategory)
        {
            currentCategory = prop.category;
            currentHeader = rows.size();
            rows.append(
                SettingsTreeRow{SettingsTreeRowKind::GroupHeader, QString(), QString(), prop.category, {}, false});
        }
        const bool visible = include(prop);
        rows.append(SettingsTreeRow{SettingsTreeRowKind::Setting, prop.key, displayNameForRow(prop), prop.category,
                                    prop, visible});
        if (visible && currentHeader >= 0)
            rows[currentHeader].visible = true;
    }
    SettingsTreeModel model;
    model.setRows(std::move(rows));
    return model;
}

inline SettingsTreeModel buildSettingsTreeModel(const QList<IConfigurationNode> &configs)
{
    return buildSettingsTreeModel(configs, [](const IConfigurationPropertySchema &) { return true; });
}

} // namespace nextpilot::plotscope::workbench::settings
