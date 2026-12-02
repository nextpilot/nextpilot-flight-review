#pragma once

// 键位：默认键位 + 用户覆盖 + 冲突检测。纯数据，无 Widgets（QKeySequence 属 QtGui）。

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

namespace nextpilot::plotscope::commands {

struct KeybindingConflict
{
    QString sequence;
    QStringList commandIds;
};

// 默认键位 + 用户覆盖。一个 sequence 可以是单键（Ctrl+B），
// 也可以是两段 chord（Ctrl+K, Ctrl+P）。空覆盖串表示恢复默认。
class KeybindingsRegistry
{
public:
    void setDefault(const QString &commandId, const QString &sequence, const QString &when = QString());
    bool setOverride(const QString &commandId, const QString &sequence);
    bool clearOverride(const QString &commandId);
    bool hasOverride(const QString &commandId) const;
    QHash<QString, QString> overrides() const { return m_overrides; }
    void setOverrides(const QHash<QString, QString> &overrides);

    QString sequenceFor(const QString &commandId) const;
    QString defaultSequenceFor(const QString &commandId) const { return m_defaults.value(commandId); }
    // 快捷键的 when 表达式（VSCode IKeybindingItem.when）：只存串，求值归命令层。
    QString whenFor(const QString &commandId) const { return m_when.value(commandId); }
    QHash<QString, QString> bindings() const;
    QStringList commandIds() const;

    QList<KeybindingConflict> conflicts() const;

    // 规范化后的展示串；无效键位返回空串。
    static QString normalize(const QString &sequence);
    static bool isChord(const QString &sequence);
    static QStringList chordSteps(const QString &sequence);

private:
    QHash<QString, QString> m_defaults;
    QHash<QString, QString> m_overrides;
    QHash<QString, QString> m_when;
};

} // namespace nextpilot::plotscope::commands
