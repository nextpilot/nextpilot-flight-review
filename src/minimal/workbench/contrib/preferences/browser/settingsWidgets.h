#pragma once

// 内置 Settings editor 的内容控件。
// 设置 = 一种编辑器（viewType workbench.editor.settings2，owner core.settings），
// 经 registerEditorProvider 注册，工作台不特判；本控件只依赖 workbench 的
// IConfigurationService（声明目录 + 分层读写 + reset），不碰 registry、不读配置文件。
//
// UI 规格（严格对位 VSCode 1.148.0 settingsEditor2.ts / settingsTree.ts / media CSS）：
//   - 顶部搜索框（search-container）：
//     · 一键清除（clearInputAction，QLineEdit 自带 clear button）；
//     · filter 漏斗下拉（preferencesFilterIcon / settingsSearchMenu.ts）——
//       Modified / Setting ID / Tag 过滤项，点选后往搜索框追加 @modified/@id:/@tag:；
//     · 结果计数徽章（countElement，".settings-count-widget"）——「N Settings Found」，
//       空串时隐藏（CSS :empty visibility:hidden）；
//     · 打开设置 JSON 的图标按钮（preferencesOpenSettingsIcon / goToFile）。
//     顶栏第二行 = User / 工作区 分段 tab（SettingsTargetsWidget），选中态决定设置写到哪一层
//     （ConfigurationTarget::User / Workspace）——真实写入语义，非空壳展示。
//   - 左目录：分层树（对位 VSCode TOCTree / ITOCEntry{id,label,children}）——
//     顶层「全部」+ 每个 configuration 组（id/title）+ 组内按 property.category 细分；
//     选中任一节点即按该节点覆盖的 key 集合过滤，新增组/分类无需改控件即可分层；
//   - 右侧设置行：标题 = "类别: 可读名"（对位 VSCode "Editor: Font Size"），key 副标题 +
//     描述句（setting-item 的 label / id / description 三段），控件按属性元数据生成
//     （bool→复选、enum→下拉、number→带 min/max、string→输入、multiline→多行）；
//     已修改项 = 行左侧竖线（对位 CSS .is-configured .setting-item-modified-indicator），
//     不再往标题塞圆点；分组标题用大字号（对位 setting-item 的 category header）；
//     "已在其他位置修改"覆盖标记（对位 setting-item-overrides）：当前 target 之外还有别的层显式设值；
//     行工具栏 = 齿轮图标（settingsMoreActionIcon = Codicon.gear，默认隐藏、hover/focus 才显），
//     点击弹 More Actions 菜单：Reset Setting / 分隔线 / Copy Setting ID / as JSON / as URL
//     （对位 SettingTreeRenderers.settingActions 顺序）——不把四个动作平铺成按钮。
//   - 无结果提示「未找到设置」+「清除过滤器」（对位 VSCode noResultsMessage + Clear Filters）。
//
// 未实现项（本仓无对应服务，如实记录，不渲染空壳）：
//   · "上次同步时间"徽章（vs/workbench/contrib/settingsSync Settings Sync）与搜索框 AI ✨ 开关
//     （VSCode 内嵌 Chat 入口）：本仓不提供 settings sync / AI 服务，故不实现这两项 UI。
//
// 测试驱动面（GUI e2e 用公开 API，不做合成鼠标事件）：setSearch / setModifiedFilter /
// setJsonView / jsonText / visibleSettingCount / setSettingValue / setSettingsTarget /
// layerHintOf / resultCountText / clearFilters / hasNoResults。

#include "platform/configuration/common/configuration.h"
#include "workbench/common/editor/editorInput.h"
#include "workbench/contrib/preferences/browser/settingsEditor2Input.h"
#include "workbench/contrib/preferences/browser/settingsSearchQuery.h"
#include "workbench/contrib/preferences/browser/settingsTreeModels.h"

#include <QHash>
#include <QJsonValue>
#include <QStringList>
#include <QWidget>

#include <memory>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QTreeWidget;
class QTreeWidgetItem;
class QPlainTextEdit;
class QPushButton;
class QScrollArea;
class QToolButton;

namespace nextpilot::plotscope::workbench::settings {

class SettingsEditorWidget : public QWidget
{
    Q_OBJECT
public:
    // 主构造：从 typed input 的 resolve() 拿到真实模型（对位基准 SettingsEditor2.setInput → model）。
    explicit SettingsEditorWidget(std::shared_ptr<Settings2EditorModel> model, QWidget *parent = nullptr);
    // 兼容构造：直接持服务（供不经过 editor 打开路径的测试/独立用法），内部建一个自有模型。
    explicit SettingsEditorWidget(IConfigurationService &svc, QWidget *parent = nullptr);
    ~SettingsEditorWidget() override;
    void setResource(const IResourceEditorInput &ref) { m_ref = ref; }
    // 当前视图绑定的真实模型（对位基准 defaultSettingsEditorModel），供测试断言数据经模型流转。
    std::shared_ptr<Settings2EditorModel> model() const { return m_editorModel; }

    // ---- 测试驱动面 ----
    void setSearch(const QString &text);
    QString searchText() const; // W53-G：viewState 恢复用（对位基准 viewState.query）
    void setModifiedFilter(bool on);
    void setJsonView(bool on);       // true = JSON 视图（只读文本），false = 属性表
    QString jsonText() const;        // 当前 JSON 视图内容（全部已声明键的 effective 值）
    int visibleSettingCount() const; // 当前属性表可见行数（过滤后）
    // 控件写入走服务（对位用户改控件）：写 user 层。
    void setSettingValue(const QString &key, const QJsonValue &value);
    // 显式刷新（服务在控件外被改后重建行与 JSON；行内 reset 按钮同样走它）。
    void refresh();
    // 按 IConfigurationNode.id 精确聚焦（对位 VSCode settingsEditor2.ts:1025 的 @id: 查询
    // 与 :1666 的 g.id === anchorId 分组定位）：
    // 命中 spec.id → 只显示该组属性（记录其 category 过滤），清搜索框避免叠加过滤；
    // 无命中 → 退回全屏并出诊断，不静默吞参数。返回值 = 是否命中（供调用方/测试断言）。
    bool focusSection(const QString &section);
    // 最近一次聚焦的状态（空 = 未聚焦；否则为诊断串，命中和未命中都有可读反馈）。
    QString focusDiagnostic() const { return m_focusDiagnostic; }
    // 本页签对应的资源（§3.0.12：中央区页签必须能回答"打开的是哪个 IResourceEditorInput"）。
    IResourceEditorInput resource() const { return m_ref; }
    // 层级提示：默认 / user / workspace / document。
    QString layerHintOf(const QString &key) const;
    // 结果计数文案（对位 VSCode「N Settings Found」），供测试断言过滤生效。
    QString resultCountText() const;
    // 清除全部过滤器（搜索框 / Modified / 目录 / 聚焦），对位 VSCode「Clear Filters」。
    void clearFilters();
    // W53-F 测试探针：当前实际实例化的行控件数（含分组标题）。虚拟化下它 ≤ 账本总行数，
    // 且随过滤可见行变化，而非随配置总数线性增长。
    int instantiatedRowCountForTest() const { return m_rows.size(); }
    // 当前是否处于「无结果」态（可见行 0 且属性集非空），供测试断言空态提示。
    bool hasNoResults() const;
    // W53 测试探针：搜索时 TOC 是否可见（对位 settingsSearchTocBehavior hide/filter）。
    bool isTocVisibleForTest() const;
    // W53 测试探针：某键控件的校验态（invalid + 错误文案）。对位 renderValidations。
    struct ValidationStateForTest
    {
        bool invalid = false;
        QString message;
    };
    ValidationStateForTest validationStateForTest(const QString &key) const;
    // 顶栏 User/工作区分段 tab 当前选中的写入层（对位 VSCode settingsTarget）。
    // User=写 user 层；Workspace=写 workspace 层。控件改动经此层写入。
    void setSettingsTarget(ConfigurationTarget target);
    ConfigurationTarget settingsTarget() const { return m_target; }

private:
    struct Row
    {
        SettingsTreeRowKind kind = SettingsTreeRowKind::Setting;
        QString key;               // Setting：配置键（复用锚点）；GroupHeader：空
        QString category;          // GroupHeader：分组标题
        QString displayName;       // 人类可读名（就地刷新时复用）
        QWidget *widget = nullptr; // 行容器（复用，不随搜索 deleteLater）
        QLabel *sourceLabel = nullptr;
        QLabel *keyLabel = nullptr;
        bool modifiedMarked = false;
        // F：复用该行控件时从服务重新读值并刷新（含 H 占位语义、校验态、modified 标记）。
        std::function<void()> refreshValues;
    };

    // 搜索查询解析结果，对位 VSCode settingsTreeModels.ts 的 IParsedQuery。
    // 解析逻辑抽到纯逻辑层 settingsSearchQuery.h（可 headless 单测）；此处用别名承接。
    using ParsedQuery = ParsedSettingsQuery;
    static ParsedQuery parseSearchQuery(const QString &raw);
    void buildToc(); // 构建分层目录树（全部 → 配置组 → category）
    void rebuild();  // 账本驱动：按可见行复用行控件（F 虚拟化）
    // F：把一条账本行绑定到一个可复用的行控件。从 reusable 里按锚点取旧行复用，
    // 取不到则新建；结果追加到 m_rows。GroupHeader 渲染为不可编辑分段标题。
    void bindRow(const SettingsTreeRow &data, QList<Row> &reusable);
    // F：重建某行齿轮菜单（复用行时 key 可能变化，故按当前 key 重建动作捕获）。
    void rebuildGearMenu(QToolButton *gear, const QString &key);
    void resetFiltersWithoutRebuild(); // 清搜索与目录且不触发中间态 rebuild
    void rebuildJson();                // 重建 JSON 视图文本
    bool matchesFilter(const IConfigurationPropertySchema &prop, const ParsedQuery &query) const;
    // 对位 VSCode renderValidations：为 string/number 控件接校验，非法时红框 + 行内错误文案。
    // 返回承载控件与错误标签的容器（错误标签初始隐藏）。
    QWidget *wrapWithValidation(const IConfigurationPropertySchema &prop, QWidget *ctl, QWidget *row,
                                std::function<void()> *refreshOut = nullptr);
    bool isModified(const QString &key) const;
    // H：该键是否在任一写入层被显式设置（对位基准 inspect 的 user/workspace/document 层 set 标记）。
    bool isExplicitlySet(const QString &key) const;
    QString firstSetLayer(const QString &key) const;

    std::shared_ptr<Settings2EditorModel> m_editorModel; // 对位基准 defaultSettingsEditorModel（数据模型）
    IConfigurationService *m_svc = nullptr;
    // 对位基准 SettingsEditor2 订阅 model.onDidChangeGroups → 重建分组。
    std::unique_ptr<base::IDisposable> m_groupsChangedSub;
    // W53-E：订阅配置全量重载（settings.json 外部编辑保存后 reload），刷新生效值。
    std::unique_ptr<base::IDisposable> m_configChangeSub;
    QHash<QString, QString> m_ownerTitleByKey;
    QHash<QString, bool> m_modifiedByKey;
    bool m_rebuilding = false;

    QLineEdit *m_search = nullptr;
    QLabel *m_countLabel = nullptr; // 结果计数徽章（N Settings Found，空时隐藏）
    bool m_modifiedOnly = false;    // filter 下拉里的 Modified 开关（对位 @modified）
    bool m_searchActive = false;    // 本次 rebuild 是否有搜索查询（对位 hideTocForSearch：搜索时 TOC/focus 不参与交集）
    QString m_tocBehavior;          // workbench.settings.settingsSearchTocBehavior：hide(默认)/filter
    QTreeWidget *m_toc = nullptr;   // 分层目录树（全部 → 配置组 → category）
    QScrollArea *m_scroll = nullptr;
    QPlainTextEdit *m_jsonView = nullptr;
    QPushButton *m_viewToggle = nullptr;                      // 打开设置 JSON 图标按钮（对位 goToFile）
    QWidget *m_noResults = nullptr;                           // 无结果提示（label + 清除过滤器），过滤后无行时显示
    int m_totalSettingCount = 0;                              // 属性总数（区分「无匹配」与「无声明」）
    ConfigurationTarget m_target = ConfigurationTarget::User; // User/工作区 tab 选中的写入层
    QPushButton *m_userTab = nullptr;                         // 顶栏「用户」tab（对位 SettingsTargetsWidget）
    QPushButton *m_workspaceTab = nullptr;                    // 顶栏「工作区」tab
    // F：当前已实例化并挂载的行控件（数量 = 可见账本行数，随搜索/过滤复用而非整表重建）。
    QList<Row> m_rows;
    SettingsTreeModel m_model; // 行数据账本（全部行，含不可见；不含任何 QWidget）
    bool m_jsonMode = false;
    IResourceEditorInput m_ref; // createEditor 传入的资源
    QString m_focusCategory;    // 非空 = 按 spec.id 聚焦命中后的 category（只显示该组）
    QStringList m_focusKeys;    // 聚焦命中组的属性 key；组内无 category 时也按 key 精确过滤
    QString m_focusDiagnostic;  // 最近一次 focusSection 的反馈
};

} // namespace nextpilot::plotscope::workbench::settings
