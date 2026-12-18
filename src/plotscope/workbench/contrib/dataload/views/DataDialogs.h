#pragma once

// 数据源相关对话框（1:1 复刻老 ImportDialog / LiveConnectDialog / FilterEditorDialog
// 的用户可见交互，改走 VSCode 命令面 + 当前架构可用底座）。
//
// 分层：纯 GUI 值对象，不持有 DataEngineService/QWidget 长生命周期；结果以结构化 QVariantMap
// 返回，由调用方（DataExplorerContribution 的命令 handler）发命令，对话框本身不知道命令细节。
// 这是最小 Studio 里可真建对话框的实证（老机制删除后可以重建）。

#include <QJsonObject>
#include <QString>
#include <QStringList>

class QWidget;

namespace nextpilot::plotscope::dialogs {
class IFileDialogService;
}

namespace nextpilot::plotscope::contrib::data {

// ── 导入对话框：格式探测 + schema 字段 + 文件信息预览 ─────────────────────
struct ImportDialogResult
{
    bool accepted = false;
    QString path;
    QString format;      // parser id
    QString optionsJson; // 解析参数 JSON（空 = 用解析器默认）
};

// drivers：当前注册的解析器 id 列表（调用方从 ParserCatalog/parserProviders 取）。
// initialPath：可选，给定后按后缀自动选格式并预览。
// fileDialogs 可为 nullptr（headless）：文件选择回退为空，对话框其余交互不变。
ImportDialogResult runImportDialog(const QStringList &parserIds, const QString &initialPath, QWidget *parent,
                                   nextpilot::plotscope::dialogs::IFileDialogService *fileDialogs = nullptr);

// ── 实时连接对话框：UDP / TCP / 串口 ──────────────────────────────────────
struct LiveConnectDialogResult
{
    bool accepted = false;
    QString url;          // udp://host:port / tcp://host:port / serial://dev:baud
    QString parser;       // 解析器 id
    QString templatePath; // 协议模板（custom-protocol 用，可空）
};

// parserIds：当前注册的解析器 id（空则给默认 custom-protocol）。
LiveConnectDialogResult runLiveConnectDialog(const QStringList &parserIds, QWidget *parent,
                                             nextpilot::plotscope::dialogs::IFileDialogService *fileDialogs = nullptr);

// ── 过滤器/派生编辑器：算子选择 + 参数编辑 ────────────────────────────────
struct FilterEditorDialogResult
{
    bool accepted = false;
    QString filterId;   // 算子 id（传给 data.derive 的 filter 参数）
    QJsonObject params; // 算子参数
    QString name;       // 派生名（可选）
};

// contextTitle：表.列（仅标题展示）；filterIds：可用算子 id（空则用内置配方列表）。
FilterEditorDialogResult runFilterEditorDialog(const QString &contextTitle, const QStringList &filterIds,
                                               QWidget *parent);

// ── 属性详情对话框：对位老属性面板的 Source/Dataset/Table/Column/Param/Message provider ──
// 数据树节点的只读属性（"键=值"表），VSCode 贡献内自包含展示，不依赖老 AppContext。
// schema 形状：{"title":..., "objects":[{"label":..., "rows":[{"label","value"}...]}]}
void runPropertiesDialog(const QJsonObject &schema, QWidget *parent);

} // namespace nextpilot::plotscope::contrib::data
