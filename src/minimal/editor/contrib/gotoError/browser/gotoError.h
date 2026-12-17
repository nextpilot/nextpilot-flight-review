#pragma once

// gotoError.h —— 对位 VSCode `editor/contrib/gotoError/browser/gotoError.ts`
// （1.148.0，约 300 行命令面）+ markerNavigationService.ts。
//
// 基准出处：MarkerNavigationAction(:175) NextMarkerAction(:192)/PrevMarkerAction(:216)/
// NextMarkerInFilesAction(:240)/PrevMarkerInFilesAction(:262)，id 分别为
// editor.action.marker.next / editor.action.marker.prev /
// editor.action.marker.nextInFiles / editor.action.marker.prevInFiles，
// registerEditorCommand closeMarkersNavigation(:295)，注册 :285-288。
// markerNavigationService.ts :26 IMarkerNavigationService/MarkerNavigationService。
//
// 载体差异（登记）：
//   1. 基准 widget（gotoErrorWidget.ts，zoneWidget 派生的 marker 消息浮层）不承载——
//      消息呈现走编辑器状态栏（notifyStatusChanged）/宿主通知，本单元承载命令面 +
//      MarkerNavigationService（导航跳转语义逐字）。
//   2. 基准 markers 按 severity 排序（MarkerSeverity Hint→Error 权重 :100-120 系），
//      files 范围变体跨文件导航；本仓 MarkerService 单文档承载（platform/markers），
//      inFiles 变体与文件内变体同语义（单文档）。
//   3. closeMarkersNavigation（ESC 关闭浮层命令）随 widget 不承载（差异 1）。

#include "editor/browser/editorExtensions.h"

namespace nextpilot::plotscope::editor {

// 对位 gotoError.ts:28 MarkerController implements IEditorContribution：编辑器维度 marker
// 导航控制器（get 单例 + navigate(next, multiFile)）。本仓导航落地到 MarkerNavigationService。
class MarkerController
{
public:
    static constexpr const char *ID = "editor.contrib.markerController";
    static MarkerController *get(scintillaeditor::ScintillaEditorWidget *editor);

    explicit MarkerController(scintillaeditor::ScintillaEditorWidget *editor);

    // 对位 :navigate：下一/上一条 marker，multiFile 变体本仓单文档同语义（差异 2）。
    void navigate(bool next, bool multiFile);

private:
    scintillaeditor::ScintillaEditorWidget *m_editor = nullptr;
};

// 对位 markerNavigationService.ts :26 MarkerNavigationService：marker 有序导航。
class MarkerNavigationService
{
public:
    static MarkerNavigationService &instance();

    // 对位 move(focus, next)：聚焦处下一/上一条 marker（循环）；返回是否命中。
    bool move(bool next, int currentLine1, int &outLine1);

    // 当前文档 markers 注入（对位 service.setMarkers 由 MarkerService 订阅回填）。
    void setMarkers(const QList<QPair<int, int>> &lineSeverityList); // (1 基行, severity)

private:
    QList<QPair<int, int>> m_markers; // (1 基行号, severity) 按 severity 降序 + 行升序
    int m_index = -1;
};

// 对位 gotoError.ts:175 MarkerNavigationAction extends EditorAction：next/prev × 文件内/跨文件
// 导航命令基类（构造 next + multiFile + opts，run 调 MarkerController.navigate）。
class MarkerNavigationAction : public EditorAction
{
public:
    MarkerNavigationAction(bool next, bool multiFile, const IActionOptions &opts);
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;

protected:
    bool m_next;
    bool m_multiFile;
};

// 对位 gotoError.ts:192 NextMarkerAction（ID 'editor.action.marker.next'）。
class NextMarkerAction final : public MarkerNavigationAction
{
public:
    NextMarkerAction();
};

// 对位 gotoError.ts:216 PrevMarkerAction（ID 'editor.action.marker.prev'）。
class PrevMarkerAction final : public MarkerNavigationAction
{
public:
    PrevMarkerAction();
};

// 对位 gotoError.ts:240 NextMarkerInFilesAction（ID 'editor.action.marker.nextInFiles'）。
class NextMarkerInFilesAction final : public MarkerNavigationAction
{
public:
    NextMarkerInFilesAction();
};

// 对位 gotoError.ts:262 PrevMarkerInFilesAction（ID 'editor.action.marker.prevInFiles'）。
class PrevMarkerInFilesAction final : public MarkerNavigationAction
{
public:
    PrevMarkerInFilesAction();
};

} // namespace nextpilot::plotscope::editor
