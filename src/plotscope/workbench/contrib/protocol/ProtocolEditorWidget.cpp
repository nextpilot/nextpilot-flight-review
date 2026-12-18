#include "ProtocolEditorWidget.h"

#include "platform/theme/common/themeService.h"
#include "protocol/CompiledProgram.h"
#include "protocol/ProtocolDocument.h"
#include "protocol/ProtocolSpec.h"
#include "protocol/SequentialCodec.h"

#include <QComboBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSplitter>
#include <QTableWidget>
#include <QTextEdit>
#include <QToolBar>
#include <QVBoxLayout>

namespace nextpilot::plotscope::protocol {
namespace {

// "AA 55 0C" / "AA550C" → 字节（空格/逗号/竖线分隔，与试算框口径一致）。
bool parseHexBytes(const QString &text, QByteArray *out, QString *err)
{
    QString clean;
    for (QChar c : text)
    {
        if (c.isSpace() || c == QLatin1Char(',') || c == QLatin1Char('|'))
            continue;
        clean.append(c);
    }
    if (clean.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive))
        clean = clean.mid(2);
    clean.remove(QStringLiteral("0x"), Qt::CaseInsensitive);
    if (clean.isEmpty())
    {
        *err = QStringLiteral("帧为空");
        return false;
    }
    if (clean.size() % 2 != 0)
    {
        *err = QStringLiteral("帧十六进制位数必须是偶数：%1").arg(text);
        return false;
    }
    QByteArray bytes;
    for (int i = 0; i < clean.size(); i += 2)
    {
        bool ok = false;
        const int b = clean.mid(i, 2).toInt(&ok, 16);
        if (!ok)
        {
            *err = QStringLiteral("帧含非十六进制字符：%1").arg(clean.mid(i, 2));
            return false;
        }
        bytes.append(static_cast<char>(b));
    }
    *out = bytes;
    return true;
}

QJsonObject defaultDocument()
{
    QJsonObject seg1;
    seg1.insert(QStringLiteral("name"), QStringLiteral("sync1"));
    seg1.insert(QStringLiteral("role"), QStringLiteral("sync"));
    seg1.insert(QStringLiteral("size"), 1);
    seg1.insert(QStringLiteral("type"), QStringLiteral("u8"));
    QJsonObject seg2;
    seg2.insert(QStringLiteral("name"), QStringLiteral("a"));
    seg2.insert(QStringLiteral("role"), QStringLiteral("data"));
    seg2.insert(QStringLiteral("size"), 1);
    seg2.insert(QStringLiteral("type"), QStringLiteral("u16"));
    QJsonObject seg3;
    seg3.insert(QStringLiteral("name"), QStringLiteral("b"));
    seg3.insert(QStringLiteral("role"), QStringLiteral("data"));
    seg3.insert(QStringLiteral("size"), 1);
    seg3.insert(QStringLiteral("type"), QStringLiteral("u16"));

    QJsonArray segments;
    segments.append(seg1);
    segments.append(seg2);
    segments.append(seg3);

    QJsonObject doc;
    doc.insert(QStringLiteral("description"), QString());
    doc.insert(QStringLiteral("endian"), QStringLiteral("little"));
    doc.insert(QStringLiteral("layout"), QStringLiteral("sequential"));
    doc.insert(QStringLiteral("maxsize"), 256);
    doc.insert(QStringLiteral("name"), QStringLiteral("新协议"));
    doc.insert(QStringLiteral("segments"), segments);
    doc.insert(QStringLiteral("version"), 1);
    return doc;
}

} // namespace

ProtocolEditorWidget::ProtocolEditorWidget(nextpilot::plotscope::workbench::IThemeService *theme,
                                           const nextpilot::plotscope::workbench::IResourceEditorInput &ref,
                                           QWidget *parent)
    : QWidget(parent), m_theme(theme), m_ref(ref)
{
    auto *root = new QVBoxLayout(this);

    auto *toolbar = new QToolBar(this);
    auto *newButton = new QPushButton(QStringLiteral("新建"), toolbar);
    auto *openButton = new QPushButton(QStringLiteral("打开"), toolbar);
    m_saveButton = new QPushButton(QStringLiteral("保存"), toolbar);
    auto *validateButton = new QPushButton(QStringLiteral("校验"), toolbar);
    toolbar->addWidget(newButton);
    toolbar->addWidget(openButton);
    toolbar->addWidget(m_saveButton);
    toolbar->addWidget(validateButton);
    root->addWidget(toolbar);

    auto *splitter = new QSplitter(Qt::Horizontal, this);

    auto *left = new QWidget(splitter);
    auto *leftLayout = new QVBoxLayout(left);
    leftLayout->addWidget(new QLabel(QStringLiteral("协议模板 JSON"), left));
    m_editor = new QPlainTextEdit(left);
    m_editor->setTabStopDistance(24);
    leftLayout->addWidget(m_editor);

    auto *right = new QWidget(splitter);
    auto *rightLayout = new QVBoxLayout(right);
    rightLayout->addWidget(new QLabel(QStringLiteral("校验结果"), right));
    m_validation = new QTextEdit(right);
    m_validation->setReadOnly(true);
    m_validation->setMaximumHeight(120);
    rightLayout->addWidget(m_validation);
    rightLayout->addWidget(new QLabel(QStringLiteral("样例帧（hex，如 AA 55 0C 00 01）"), right));
    m_frame = new QLineEdit(right);
    m_frame->setPlaceholderText(QStringLiteral("AA 55 0C 00 01"));
    rightLayout->addWidget(m_frame);
    auto *previewButton = new QPushButton(QStringLiteral("试算单帧"), right);
    rightLayout->addWidget(previewButton);
    rightLayout->addWidget(new QLabel(QStringLiteral("字段    值"), right));
    m_fields = new QTableWidget(right);
    m_fields->setColumnCount(2);
    m_fields->setHorizontalHeaderLabels({QStringLiteral("字段"), QStringLiteral("值")});
    m_fields->horizontalHeader()->setStretchLastSection(true);
    m_fields->verticalHeader()->setVisible(false);
    rightLayout->addWidget(m_fields);

    splitter->addWidget(left);
    splitter->addWidget(right);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);
    root->addWidget(splitter);

    connect(newButton, &QPushButton::clicked, this, &ProtocolEditorWidget::onNew);
    connect(openButton, &QPushButton::clicked, this, &ProtocolEditorWidget::onOpen);
    connect(m_saveButton, &QPushButton::clicked, this, &ProtocolEditorWidget::onSave);
    connect(validateButton, &QPushButton::clicked, this, &ProtocolEditorWidget::onValidate);
    connect(previewButton, &QPushButton::clicked, this, &ProtocolEditorWidget::onPreview);
    connect(m_editor, &QPlainTextEdit::textChanged, this, &ProtocolEditorWidget::onTextChanged);

    if (!m_ref.resource.isEmpty() && QFile::exists(m_ref.resource))
        loadFrom(m_ref.resource);
    else
        m_editor->setPlainText(QString::fromUtf8(QJsonDocument(defaultDocument()).toJson(QJsonDocument::Indented)));
    markDirty(false);
    applyTheme();
    if (m_theme)
        m_themeConnection = m_theme->onDidChangeTheme([this](const QString &) { applyTheme(); });
}

ProtocolEditorWidget::~ProtocolEditorWidget() { disconnect(m_themeConnection); }

void ProtocolEditorWidget::applyTheme()
{
    if (!m_theme)
        return;
    const QString background = m_theme->color(QStringLiteral("editor.background")).name();
    const QString foreground = m_theme->color(QStringLiteral("editor.foreground")).name();
    const QString dim = m_theme->color(QStringLiteral("descriptionForeground")).name();
    const QString border = m_theme->color(QStringLiteral("tree.indentGuidesStroke")).name();
    const QString style =
        QStringLiteral(
            "QPlainTextEdit, QTextEdit, QLineEdit, QTableWidget { background: %1; color: %2; border: 1px solid %3; } QLabel { color: %4; }")
            .arg(background, foreground, border, dim);
    setStyleSheet(style);
}

QJsonObject ProtocolEditorWidget::currentDocument(QString *err) const
{
    QJsonParseError perr;
    const QJsonObject root = QJsonDocument::fromJson(m_editor->toPlainText().toUtf8(), &perr).object();
    if (perr.error != QJsonParseError::NoError)
    {
        if (err)
            *err = QStringLiteral("JSON 解析失败：%1").arg(perr.errorString());
        return {};
    }
    return root;
}

void ProtocolEditorWidget::onNew()
{
    m_editor->setPlainText(QString::fromUtf8(QJsonDocument(defaultDocument()).toJson(QJsonDocument::Indented)));
    m_ref.resource.clear();
    m_validation->clear();
    m_fields->setRowCount(0);
}

void ProtocolEditorWidget::onOpen()
{
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("打开协议模板"), QString(),
                                                      QStringLiteral("协议模板 (*.psproto);;JSON (*.json)"));
    if (path.isEmpty())
        return;
    loadFrom(path);
    m_ref.resource = path;
}

void ProtocolEditorWidget::onSave()
{
    if (m_ref.resource.isEmpty())
    {
        const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("保存协议模板"), QString(),
                                                          QStringLiteral("协议模板 (*.psproto)"));
        if (path.isEmpty())
            return;
        m_ref.resource = path;
    }
    if (!writeTo(m_ref.resource))
        QMessageBox::warning(this, QStringLiteral("保存失败"), QStringLiteral("无法写入：%1").arg(m_ref.resource));
}

void ProtocolEditorWidget::onValidate()
{
    QString err;
    const QJsonObject root = currentDocument(&err);
    if (!err.isEmpty())
    {
        m_validation->setPlainText(err);
        return;
    }

    QStringList issues = validate(root);
    QString stage = QStringLiteral("spec");
    if (issues.isEmpty())
    {
        ProtocolDocument doc;
        std::string perr;
        if (!parseDocument(root, doc, perr))
        {
            issues << QString::fromStdString(perr);
            stage = QStringLiteral("parse");
        }
        else
        {
            CompiledProgram prog;
            std::string cerr;
            if (!compileProgram(doc, prog, cerr))
            {
                issues << QString::fromStdString(cerr);
                stage = QStringLiteral("compile");
            }
        }
    }

    if (issues.isEmpty())
        m_validation->setPlainText(
            QStringLiteral("校验通过（%1 段）").arg(root.value(QStringLiteral("segments")).toArray().size()));
    else
        m_validation->setPlainText(QStringLiteral("[%1] %2").arg(stage, issues.join(QStringLiteral("；"))));
}

void ProtocolEditorWidget::onPreview()
{
    QString err;
    const QJsonObject root = currentDocument(&err);
    if (!err.isEmpty())
    {
        m_validation->setPlainText(err);
        return;
    }
    const QStringList issues = validate(root);
    if (!issues.isEmpty())
    {
        m_validation->setPlainText(QStringLiteral("模板校验失败：%1").arg(issues.join(QStringLiteral("；"))));
        return;
    }

    ProtocolDocument doc;
    std::string derr;
    if (!parseDocument(root, doc, derr))
    {
        m_validation->setPlainText(QStringLiteral("模板解析失败：%1").arg(QString::fromStdString(derr)));
        return;
    }

    QByteArray frame;
    QString frameErr;
    if (!parseHexBytes(m_frame->text(), &frame, &frameErr))
    {
        m_validation->setPlainText(frameErr);
        return;
    }

    const auto preview = previewSequentialFrame(frame, doc);
    m_fields->setRowCount(preview.lines.size());
    for (int i = 0; i < preview.lines.size(); ++i)
    {
        const QString line = preview.lines.at(i);
        const int sep = line.indexOf(QLatin1Char(':'));
        if (sep > 0)
        {
            m_fields->setItem(i, 0, new QTableWidgetItem(line.left(sep).trimmed()));
            m_fields->setItem(i, 1, new QTableWidgetItem(line.mid(sep + 1).trimmed()));
        }
        else
        {
            m_fields->setItem(i, 0, new QTableWidgetItem(line));
            m_fields->setItem(i, 1, new QTableWidgetItem());
        }
    }
    m_validation->setPlainText(preview.ok ? QStringLiteral("试算完成：%1 项").arg(preview.lines.size())
                                          : QStringLiteral("试算失败：%1").arg(preview.error));
}

void ProtocolEditorWidget::onTextChanged() { markDirty(true); }

bool ProtocolEditorWidget::save() { return writeTo(m_ref.resource); }

bool ProtocolEditorWidget::saveAs(const nextpilot::plotscope::workbench::IResourceEditorInput &ref)
{
    if (!writeTo(ref.resource))
        return false;
    m_ref = ref;
    return true;
}

bool ProtocolEditorWidget::dirty() const { return m_dirty; }

void ProtocolEditorWidget::markDirty(bool dirty)
{
    if (m_dirty == dirty)
        return;
    m_dirty = dirty;
    if (m_dirtyCallback)
        m_dirtyCallback(dirty);
}

bool ProtocolEditorWidget::writeTo(const QString &path)
{
    if (path.isEmpty())
        return false;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    const QByteArray content = m_editor->toPlainText().toUtf8();
    if (file.write(content) != content.size())
        return false;
    file.close();
    markDirty(false);
    return true;
}

void ProtocolEditorWidget::loadFrom(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
    {
        m_validation->setPlainText(QStringLiteral("无法读取：%1").arg(path));
        return;
    }
    m_editor->setPlainText(QString::fromUtf8(file.readAll()));
    markDirty(false);
}

} // namespace nextpilot::plotscope::protocol
