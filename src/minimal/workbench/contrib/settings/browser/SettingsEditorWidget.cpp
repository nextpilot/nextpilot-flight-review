// 内置 Settings editor（控件 + provider）。
// provider 是工作台内置 owner core.settings 的编辑器实现，经 registerEditorProvider
// 注册（M3-a 通道，无第二注册面）；控件只依赖 IConfigurationService（职责边界：
// owner 不读写配置文件，持久化归壳的 ConfigurationService）。

#include "SettingsEditorWidget.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

namespace nextpilot::plotscope::workbench::settings {

namespace {
using nextpilot::plotscope::workbench::ConfigurationPropertySchema;
namespace wb = nextpilot::plotscope::workbench;

// 行标题：● 标记（已修改）+ key。
QString rowTitle(const QString &key, bool modified) { return modified ? QStringLiteral("● %1").arg(key) : key; }
} // namespace

// ================= SettingsEditorWidget =================

SettingsEditorWidget::SettingsEditorWidget(std::shared_ptr<wb::IConfigurationService> svc, QWidget *parent)
    : QWidget(parent), m_svc(std::move(svc))
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);

    // ---- 顶部：搜索 + Modified 过滤 + 层级提示 ----
    auto *top = new QHBoxLayout;
    m_search = new QLineEdit(this);
    m_search->setPlaceholderText(QStringLiteral("搜索设置（键名 / 描述）"));
    m_modifiedOnly = new QCheckBox(QStringLiteral("Modified"), this);
    m_layerBanner = new QLabel(QStringLiteral("写入层级：user"), this);
    top->addWidget(m_search, 1);
    top->addWidget(m_modifiedOnly);
    top->addWidget(m_layerBanner);
    root->addLayout(top);

    // ---- 中部：左目录 + 右内容（属性表 / JSON 视图）----
    auto *body = new QHBoxLayout;
    m_toc = new QListWidget(this);
    m_toc->setMaximumWidth(180);
    m_toc->addItem(QStringLiteral("全部"));
    for (const auto &cfg : m_svc->configurations()) // configurations() 保持声明序；
        m_toc->addItem(cfg.title);                  // 目录排序 (order,title) 归渲染层（§5）
    body->addWidget(m_toc);

    m_jsonView = new QPlainTextEdit(this);
    m_jsonView->setReadOnly(true);
    m_jsonView->setVisible(false);
    body->addWidget(m_jsonView, 1);

    m_scroll = new QScrollArea(this);
    m_scroll->setWidgetResizable(true);
    auto *formHost = new QWidget(m_scroll);
    m_scroll->setWidget(formHost);
    body->addWidget(m_scroll, 1);
    root->addLayout(body);

    // 信号接线（PIMPL 无关，直接 lambda）。
    connect(m_search, &QLineEdit::textChanged, this, [this](const QString &) { rebuild(); });
    connect(m_modifiedOnly, &QCheckBox::toggled, this, [this](bool) { rebuild(); });
    connect(m_toc, &QListWidget::currentRowChanged, this, [this](int) { rebuild(); });

    rebuild();
    rebuildJson();
}

void SettingsEditorWidget::setSearch(const QString &text)
{
    m_search->setText(text); // 触发 textChanged → rebuild
}

void SettingsEditorWidget::setModifiedFilter(bool on) { m_modifiedOnly->setChecked(on); }

void SettingsEditorWidget::setJsonView(bool on)
{
    m_jsonMode = on;
    m_jsonView->setVisible(on);
    m_scroll->setVisible(!on);
    if (on)
        rebuildJson();
}

QString SettingsEditorWidget::jsonText() const { return m_jsonView->toPlainText(); }

int SettingsEditorWidget::visibleSettingCount() const
{
    int n = 0;
    // 用 isHidden（显式隐藏位）：控件可能未 show，isVisible 会把全部行算成不可见。
    for (const Row &r : m_rows)
        if (r.widget && !r.widget->isHidden())
            ++n;
    return n;
}

void SettingsEditorWidget::setSettingValue(const QString &key, const QJsonValue &value)
{
    m_svc->setUserValue(key, value);
    // 只就地刷新该行的标记与来源层：控件写回发生在自己的信号回调里，
    // 此时整表重建会 delete sender，Qt 明令禁止。行外的 refresh() 才走全量重建。
    for (Row &row : m_rows)
    {
        if (row.key != key)
            continue;
        row.modifiedMarked = isModified(key);
        row.keyLabel->setText(rowTitle(key, row.modifiedMarked));
        row.sourceLabel->setText(firstSetLayer(key));
        break;
    }
    if (m_jsonMode)
        rebuildJson();
}

QString SettingsEditorWidget::layerHintOf(const QString &key) const { return firstSetLayer(key); }

void SettingsEditorWidget::refresh()
{
    rebuild();
    if (m_jsonMode)
        rebuildJson();
}

void SettingsEditorWidget::resetFiltersWithoutRebuild()
{
    const QSignalBlocker blockSearch(m_search);
    const QSignalBlocker blockToc(m_toc);
    m_search->clear();
    m_toc->setCurrentRow(0);
}

bool SettingsEditorWidget::focusSection(const QString &section)
{
    const QString group = section.trimmed();
    if (group.isEmpty())
    {
        m_focusCategory.clear();
        m_focusKeys.clear();
        m_focusDiagnostic.clear();
        rebuild();
        return false;
    }

    // section 是 ConfigurationNode.id（稳定分组 id，如 core.data），不是 category
    // 显示标题——按 id 精确匹配 spec，命中后聚焦该组（用其属性 category 过滤行）。
    bool hit = false;
    QString matchedCategory;
    QString matchedTitle;
    QStringList matchedKeys;
    for (const auto &cfg : m_svc->configurations())
    {
        if (cfg.id.compare(group, Qt::CaseInsensitive) != 0)
            continue;
        hit = true;
        matchedTitle = cfg.title.isEmpty() ? cfg.id : cfg.title;
        // 该组属性的 category（设置目录分组标题）即过滤键；无 category 时按 key 集合过滤。
        for (const auto &prop : cfg.properties)
        {
            matchedKeys.append(prop.key);
            if (matchedCategory.isEmpty() && !prop.category.isEmpty())
                matchedCategory = prop.category;
        }
        break;
    }

    if (hit)
    {
        m_focusCategory = matchedCategory;
        m_focusKeys = matchedKeys;
        // 聚焦时清掉搜索框，避免旧的 key 子串把分组内的项也滤掉；目录回「全部」。
        // 两个控件都会触发 rebuild，屏蔽信号后只保留末尾一次全量重建。
        resetFiltersWithoutRebuild();
        m_focusDiagnostic = QStringLiteral("已聚焦分组：%1").arg(matchedTitle);
    }
    else
    {
        // 无命中：退回全屏列表，并给出诊断——绝不静默吞掉 section。
        m_focusCategory.clear();
        m_focusKeys.clear();
        resetFiltersWithoutRebuild();
        m_focusDiagnostic = QStringLiteral("未找到设置分组「%1」，已显示全部").arg(group);
    }
    rebuild();
    return hit;
}

bool SettingsEditorWidget::isModified(const QString &key) const
{
    const auto ins = m_svc->inspect(key);
    if (!ins.declared)
        return false;
    // application 作用域只看 user；其余作用域才是任一层显式设置过。
    if (ins.scope == QLatin1String("application"))
        return ins.user.set;
    return ins.user.set || ins.workspace.set || ins.document.set;
}

QString SettingsEditorWidget::firstSetLayer(const QString &key) const
{
    const auto ins = m_svc->inspect(key);
    if (ins.scope != QLatin1String("application"))
    {
        if (ins.document.set)
            return QStringLiteral("document");
        if (ins.workspace.set)
            return QStringLiteral("workspace");
    }
    if (ins.user.set)
        return QStringLiteral("user");
    return QStringLiteral("默认");
}

bool SettingsEditorWidget::matchesFilter(const ConfigurationPropertySchema &prop) const
{
    // 目录过滤：第 0 行 = 全部；否则按标题精确匹配所属组。
    const int toc = m_toc->currentRow();
    if (toc > 0 && m_ownerTitleByKey.value(prop.key) != m_toc->item(toc)->text())
        return false;
    // 分组聚焦：有 key 集合时按精确 key（组内无 category 也成立）；否则按 category。
    if (!m_focusKeys.isEmpty())
    {
        if (!m_focusKeys.contains(prop.key))
            return false;
    }
    else if (!m_focusCategory.isEmpty() && prop.category != m_focusCategory)
        return false;
    // 搜索：key + description 子串（不区分大小写）。
    const QString needle = m_search->text().trimmed();
    if (!needle.isEmpty())
    {
        const QString hay =
            (prop.key + QLatin1Char(' ') + prop.description + QLatin1Char(' ') + prop.markdownDescription).toLower();
        if (!hay.contains(needle.toLower()))
            return false;
    }
    // Modified 过滤：只显示改过的项。
    if (m_modifiedOnly->isChecked() && !m_modifiedByKey.value(prop.key, false))
        return false;
    return true;
}

void SettingsEditorWidget::rebuild()
{
    if (m_rebuilding)
        return;
    m_rebuilding = true;
    // 整表重建用 takeWidget 一次性换掉宿主：旧宿主连同全部行控件一起 deleteLater。
    // 先断开旧行到本控件的信号，避免 deleteLater 前仍有排队回调打到新表。
    if (auto *oldHost = m_scroll->takeWidget())
    {
        const auto children = oldHost->findChildren<QObject *>();
        for (QObject *child : children)
            QObject::disconnect(child, nullptr, this, nullptr);
        oldHost->deleteLater();
    }
    auto *formHost = new QWidget;
    m_scroll->setWidget(formHost);
    auto *form = new QFormLayout(formHost);
    form->setContentsMargins(4, 4, 4, 4);
    m_rows.clear();

    // 属性按 category 分组渲染（§4.1：category = 设置目录分组标题）：
    // 同一 category 的行连续显示，切换 category 时插入一条分组标题；
    // 无 category 的属性散排在最后（保持声明序）。标题行不进 m_rows（不计可见行数）。
    struct Entry
    {
        ConfigurationPropertySchema prop;
    };
    const auto configs = m_svc->configurations();
    m_ownerTitleByKey.clear();
    m_modifiedByKey.clear();
    QList<Entry> entries;
    for (const auto &cfg : configs)
    {
        for (const auto &prop : cfg.properties)
        {
            entries.append(Entry{prop});
            m_ownerTitleByKey.insert(prop.key, cfg.title);
            m_modifiedByKey.insert(prop.key, isModified(prop.key));
        }
    }
    std::stable_sort(entries.begin(), entries.end(), [](const Entry &a, const Entry &b) {
        if (a.prop.category.isEmpty() != b.prop.category.isEmpty())
            return !a.prop.category.isEmpty(); // 非空 category 在前，空 category 散排在最后
        return a.prop.category < b.prop.category;
    });

    QString currentCategory;
    QLabel *currentHeader = nullptr; // 分组标题随组内行显隐（搜索过滤后组空则藏标题）
    for (const auto &entry : entries)
    {
        const auto &prop = entry.prop;
        if (!prop.category.isEmpty() && prop.category != currentCategory)
        {
            currentCategory = prop.category;
            currentHeader = new QLabel(prop.category, formHost);
            currentHeader->setStyleSheet(QStringLiteral("font-weight: bold; color: palette(mid);"));
            currentHeader->setHidden(true); // 等组内首个可见行点亮
            form->addRow(currentHeader);
        }
        {
            const bool visible = matchesFilter(prop);
            auto *row = new QWidget(formHost);
            auto *lay = new QHBoxLayout(row);
            lay->setContentsMargins(0, 0, 0, 0);

            auto *keyLabel = new QLabel(rowTitle(prop.key, m_modifiedByKey.value(prop.key, false)), row);
            keyLabel->setToolTip(prop.description.isEmpty() ? prop.markdownDescription : prop.description);
            lay->addWidget(keyLabel, 0);

            // 控件按元数据生成（§5）。
            const QJsonValue cur = m_svc->effectiveValue(prop.key);
            QWidget *ctl = nullptr;
            if (prop.type == QLatin1String("boolean"))
            {
                auto *cb = new QCheckBox(row);
                cb->setChecked(cur.toBool());
                connect(cb, &QCheckBox::toggled, this,
                        [this, key = prop.key](bool v) { setSettingValue(key, QJsonValue(v)); });
                ctl = cb;
            }
            else if (!prop.enumValues.isEmpty())
            {
                auto *box = new QComboBox(row);
                for (int i = 0; i < prop.enumValues.size(); ++i)
                {
                    const QString desc =
                        i < prop.enumDescriptions.size() ? prop.enumDescriptions.at(i) : prop.enumValues.at(i);
                    box->addItem(desc, prop.enumValues.at(i));
                }
                const int idx = box->findData(cur.toString());
                if (idx >= 0)
                    box->setCurrentIndex(idx);
                else
                {
                    // 生效值不在声明枚举里时不能静默落到第一项：把它作为临时项显示，
                    // 让 UI 与实际生效值保持一致。
                    box->addItem(cur.toString(), cur.toString());
                    box->setCurrentIndex(box->count() - 1);
                }
                connect(box, &QComboBox::currentIndexChanged, this, [this, key = prop.key, box](int) {
                    setSettingValue(key, QJsonValue(box->currentData().toString()));
                });
                ctl = box;
            }
            else if (prop.type == QLatin1String("number"))
            {
                auto *spin = new QDoubleSpinBox(row);
                if (prop.hasMinimum)
                    spin->setMinimum(prop.minimum);
                if (prop.hasMaximum)
                    spin->setMaximum(prop.maximum);
                spin->setValue(cur.toDouble());
                connect(spin, &QDoubleSpinBox::valueChanged, this,
                        [this, key = prop.key](double v) { setSettingValue(key, QJsonValue(v)); });
                ctl = spin;
            }
            else if (prop.editPresentation == QLatin1String("multiline"))
            {
                auto *multi = new QPlainTextEdit(row);
                multi->setPlainText(cur.toString());
                multi->setMaximumHeight(72);
                connect(multi, &QPlainTextEdit::textChanged, this,
                        [this, key = prop.key, multi] { setSettingValue(key, QJsonValue(multi->toPlainText())); });
                ctl = multi;
            }
            else // string（含缺省类型）→ 输入框
            {
                auto *edit = new QLineEdit(row);
                edit->setText(cur.toString());
                connect(edit, &QLineEdit::textChanged, this,
                        [this, key = prop.key](const QString &v) { setSettingValue(key, QJsonValue(v)); });
                ctl = edit;
            }
            lay->addWidget(ctl, 1);

            // 层级提示（来源层）。
            auto *src = new QLabel(firstSetLayer(prop.key), row);
            lay->addWidget(src);

            // 逐项 reset。
            auto *resetBtn = new QPushButton(QStringLiteral("重置"), row);
            resetBtn->setToolTip(QStringLiteral("恢复 %1 的默认值").arg(prop.key));
            connect(resetBtn, &QPushButton::clicked, this, [this, key = prop.key]() {
                m_svc->reset(key);
                // 同样不重建：只更新该行；Modified 过滤下已回默认的行直接隐藏。
                for (Row &row : m_rows)
                {
                    if (row.key != key)
                        continue;
                    row.modifiedMarked = m_modifiedByKey.value(key, isModified(key));
                    row.keyLabel->setText(rowTitle(key, row.modifiedMarked));
                    row.sourceLabel->setText(firstSetLayer(key));
                    if (m_modifiedOnly->isChecked())
                        row.widget->setVisible(false);
                    break;
                }
                if (m_jsonMode)
                    rebuildJson();
            });
            lay->addWidget(resetBtn);

            form->addRow(row);
            m_rows.append(Row{prop.key, row, src, keyLabel, m_modifiedByKey.value(prop.key, false)});
            row->setVisible(visible);
            if (visible && currentHeader)
                currentHeader->setHidden(false);
        }
    }
    m_rebuilding = false;
}

void SettingsEditorWidget::rebuildJson()
{
    QJsonObject obj;
    for (const auto &cfg : m_svc->configurations())
        for (const auto &prop : cfg.properties)
            obj.insert(prop.key, m_svc->effectiveValue(prop.key));
    m_jsonView->setPlainText(QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Indented)));
}
} // namespace nextpilot::plotscope::workbench::settings
