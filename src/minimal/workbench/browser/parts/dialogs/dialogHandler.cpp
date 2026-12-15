#include "workbench/browser/parts/dialogs/dialogHandler.h"

#include <QCheckBox>
#include <QInputDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QWidget>

namespace nextpilot::plotscope::workbench {

BrowserDialogHandler::BrowserDialogHandler(dialogs::DialogService *dialogService, QWidget *parent)
    : QObject(parent), m_service(dialogService), m_parent(parent)
{
    if (m_service)
        m_subscription = m_service->onWillShowDialog([this]() { onWillShow(); });
}

BrowserDialogHandler::~BrowserDialogHandler()
{
    if (m_subscription)
        m_subscription->dispose();
}

// 把 foundation::Severity / DialogType 映射成 QMessageBox 图标。
static QMessageBox::Icon iconFor(dialogs::DialogType type)
{
    switch (type)
    {
        case dialogs::DialogType::Error: return QMessageBox::Critical;
        case dialogs::DialogType::Warning: return QMessageBox::Warning;
        case dialogs::DialogType::Question: return QMessageBox::Question;
        case dialogs::DialogType::Info:
        case dialogs::DialogType::None:
        default: return QMessageBox::Information;
    }
}

void BrowserDialogHandler::onWillShow()
{
    if (!m_service || m_service->model().dialogs().isEmpty())
        return;
    auto item = m_service->model().dialogs().first(); // 值拷贝：close 会令 model 队列元素失效
    const auto &args = item.args;
    if (!item.close)
        return;

    dialogs::IDialogResult result;
    switch (args.kind)
    {
        case dialogs::IDialogArgs::Kind::Confirm: {
            result.kind = dialogs::IDialogResult::Kind::Confirmation;
            const auto &c = args.confirmation;
            QMessageBox box(iconFor(c.type), c.title.isEmpty() ? QStringLiteral("确认") : c.title, c.message,
                            QMessageBox::NoButton, m_parent.data());
            const QString yes = c.primaryButton.isEmpty() ? QStringLiteral("是") : c.primaryButton;
            const QString no = c.cancelButton.isEmpty() ? QStringLiteral("取消") : c.cancelButton;
            QPushButton *yesBtn = box.addButton(yes, QMessageBox::AcceptRole);
            box.addButton(no, QMessageBox::RejectRole);
            QCheckBox *check = nullptr;
            if (c.hasCheckbox)
            {
                check = new QCheckBox(c.checkbox.label, &box);
                check->setChecked(c.checkbox.checked);
                box.setCheckBox(check);
            }
            if (!c.detail.isEmpty())
                box.setDetailedText(c.detail);
            box.exec();
            result.confirmation.confirmed = qobject_cast<QPushButton *>(box.clickedButton()) == yesBtn;
            result.confirmation.hasCheckbox = c.hasCheckbox;
            result.confirmation.checkboxChecked = check && check->isChecked();
            break;
        }
        case dialogs::IDialogArgs::Kind::Input: {
            result.kind = dialogs::IDialogResult::Kind::Input;
            const auto &in = args.input;
            bool ok = false;
            const QString value = QInputDialog::getText(
                m_parent.data(), in.title.isEmpty() ? QStringLiteral("输入") : in.title, in.message, QLineEdit::Normal,
                in.inputs.isEmpty() ? QString() : in.inputs.first().value, &ok);
            result.input.confirmed = ok;
            result.input.hasCheckbox = in.hasCheckbox;
            result.input.checkboxChecked = false;
            if (ok)
                result.input.values.append(value);
            break;
        }
        case dialogs::IDialogArgs::Kind::Prompt: {
            result.kind = dialogs::IDialogResult::Kind::Prompt;
            const auto &p = args.prompt;
            QMessageBox box(iconFor(p.type), p.title.isEmpty() ? QStringLiteral("提示") : p.title, p.message,
                            QMessageBox::NoButton, m_parent.data());
            // 按钮顺序与 args.prompt.buttons 一致；run 在按下时以 checkbox 结果调用，返回序号。
            QList<QPushButton *> added;
            for (const auto &button : p.buttons)
                added.append(box.addButton(button.label, QMessageBox::ActionRole));
            if (p.cancelConfigured)
                added.append(
                    box.addButton(p.cancelButton.label.isEmpty() ? QStringLiteral("取消") : p.cancelButton.label,
                                  QMessageBox::RejectRole));
            QCheckBox *check = nullptr;
            if (p.hasCheckbox)
            {
                check = new QCheckBox(p.checkbox.label, &box);
                check->setChecked(p.checkbox.checked);
                box.setCheckBox(check);
            }
            if (!p.detail.isEmpty())
                box.setDetailedText(p.detail);
            box.exec();
            QPushButton *clicked = qobject_cast<QPushButton *>(box.clickedButton());
            int idx = added.indexOf(clicked);
            dialogs::ICheckboxResult cb{check && check->isChecked(), p.hasCheckbox};
            if (idx >= 0 && idx < p.buttons.size())
                result.prompt.result = p.buttons.at(idx).run ? p.buttons.at(idx).run(cb) : idx;
            else if (p.cancelConfigured && idx == p.buttons.size())
                result.prompt.result = p.cancelButton.run ? p.cancelButton.run(cb) : -1;
            else
                result.prompt.result = -1;
            result.prompt.hasCheckbox = p.hasCheckbox;
            result.prompt.checkboxChecked = check && check->isChecked();
            break;
        }
        case dialogs::IDialogArgs::Kind::About: {
            result.kind = dialogs::IDialogResult::Kind::Confirmation;
            // about 的实际文案由 Workbench 的 showAboutDialog 命令拼装；这里保留默认无操作。
            break;
        }
    }

    item.close(result);
}

} // namespace nextpilot::plotscope::workbench
