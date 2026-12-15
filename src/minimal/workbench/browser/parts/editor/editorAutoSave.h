#pragma once

// editorAutoSave.h —— 对位 VSCode `workbench/browser/parts/editor/editorAutoSave.ts`
// 的 `EditorAutoSave`（editorAutoSave.ts:22 `export class EditorAutoSave extends Disposable
// implements IWorkbenchContribution`）。
//
// 承载 files.autoSave 行为：off / afterDelay / onFocusChange / onWindowChange。
// 基准把自动保存做成 IWorkbenchContribution（监听 working copy 的 dirty 变化 + 焦点/窗口事件 +
// 定时器）。本仓以同步 C++ 形态承载：一个 QObject 控制器，经回调注入取"活动编辑器状态/保存动作"，
// 不反向依赖 EditorPart 具体类型（遵守依赖矩阵：browser 层只用公开接口）。
//
// 触发语义逐项对位基准 1.148.0：
//   - off            ：从不自动保存；
//   - afterDelay     ：内容最后一次变化后 delay 毫秒保存（debounce，对位 editorAutoSave.ts 的
//                      maybeTriggerAutoSave(SaveReason.AUTO) + scheduledAutoSavesAfterDelay）；
//   - onFocusChange  ：焦点离开编辑器时保存（基准 onDidActiveEditorChange → SaveReason.FOCUS_CHANGE）；
//   - onWindowChange ：窗口失活时保存（基准 onDidWindowChange → SaveReason.WINDOW_CHANGE）。
// 保存仅作用于"活动且 dirty"的编辑器；untitled/无保存能力由 saver 回调内部按既有语义处理。

#include <QByteArray>
#include <QObject>
#include <QString>

#include <functional>

class QTimer;

namespace nextpilot::plotscope::workbench {

class EditorAutoSave : public QObject
{
    Q_OBJECT
public:
    // 对位基准 files.autoSave 配置取值（filesConfigurationService.ts AutoSaveMode 原字符串）。
    static constexpr const char *kOff = "off";
    static constexpr const char *kAfterDelay = "afterDelay";
    static constexpr const char *kOnFocusChange = "onFocusChange";
    static constexpr const char *kOnWindowChange = "onWindowChange";
    static constexpr int kDefaultDelayMs = 1000; // 对位 files.autoSaveDelay 默认值。

    struct State
    {
        bool hasEditor = false; // 是否存在活动文本编辑器
        bool dirty = false;     // 活动编辑器是否脏
        QByteArray content;     // 活动编辑器当前内容（用于 afterDelay 的 debounce 判定）
    };

    // 依赖注入：全部为回调，控制器不 #include 任何 editor part/服务头。
    using ModeProvider = std::function<QString()>;
    using DelayProvider = std::function<int()>;
    using StateProvider = std::function<State()>;
    using Saver = std::function<bool()>;
    using FocusInEditor = std::function<bool(QObject *)>;

    EditorAutoSave(ModeProvider mode, DelayProvider delay, StateProvider state, Saver saver,
                   FocusInEditor focusInEditor, QObject *parent = nullptr);
    ~EditorAutoSave() override;

    // 立即按当前模式评估一次（供配置变更/测试调用；对位基准 onDidChangeAutoSaveConfiguration 重算）。
    void reevaluate();

    // 处理应用焦点切换（对位基准 active editor change 的焦点路径）。
    void onFocusChanged(QObject *from, QObject *to);

    // 处理窗口失活（对位基准 onDidWindowChange）。
    void onWindowDeactivated();

private:
    void onTick();
    QString mode() const;
    int delayMs() const;

    ModeProvider m_mode;
    DelayProvider m_delay;
    StateProvider m_state;
    Saver m_saver;
    FocusInEditor m_focusInEditor;
    QTimer *m_timer = nullptr;

    // afterDelay debounce 状态：内容变化即重置起算点。
    QByteArray m_lastContent;
    qint64 m_dirtySinceMs = 0;
};

} // namespace nextpilot::plotscope::workbench
