#include "DataDialogs.h"

#include "ParserCatalog.h"
#include "platform/dialogs/common/dialogs.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

namespace nextpilot::plotscope::contrib::data {
namespace {

// 解析器信息统一从 context 门面读取，本模块不直接依赖解析器实现。
QString displayNameOf(const QString &id) { return context::ParserCatalog::displayNameOf(id); }

QStringList extensionsOf(const QString &id) { return context::ParserCatalog::extensionsOf(id); }

// 门面不提供可配置 schema；返回空让字段区走"无可配置选项"降级。
QString schemaOf(const QString &) { return QString(); }

QString protocolNameOf(const QString &id) { return displayNameOf(id); }

QString usageOf(const QString &id)
{
    if (!context::ParserCatalog::ids().contains(id))
        return QString();
    if (context::ParserCatalog::canSniff(id))
        return QStringLiteral("支持按内容嗅探识别；按扩展名 %1 加载。").arg(extensionsOf(id).join(QLatin1Char(' ')));
    return QStringLiteral("按扩展名 %1 加载。").arg(extensionsOf(id).join(QLatin1Char(' ')));
}

// 按后缀嗅探格式（与老 ImportDialog::setPath 同口径）。
QString guessFormat(const QString &path, const QStringList &ids)
{
    const QString suffix = QFileInfo(path).suffix().toLower();
    for (const QString &id : ids)
        for (const QString &ext : extensionsOf(id))
            if (QString(ext).remove(QLatin1Char('.')).toLower() == suffix)
                return id;
    return QString();
}

// config_schema_json → 基础字段渲染。schema 形状：{"fields":[{"key","label","type","default","options"}...]}。
// 不引 uischema_widgets（业务包边界），只渲染常见的 string/number/bool/enum（覆盖内置解析器）。
QJsonObject collectSchemaFields(QWidget *host, QFormLayout *form, const QString &schemaJson)
{
    QJsonObject options;
    if (schemaJson.isEmpty())
        return options;
    QJsonParseError perr;
    const QJsonDocument doc = QJsonDocument::fromJson(schemaJson.toUtf8(), &perr);
    if (perr.error != QJsonParseError::NoError || !doc.isObject())
        return options;
    const QJsonArray fields = doc.object().value(QStringLiteral("fields")).toArray();
    for (const QJsonValue &fv : fields)
    {
        const QJsonObject f = fv.toObject();
        const QString key = f.value(QStringLiteral("key")).toString();
        if (key.isEmpty())
            continue;
        const QString label = f.value(QStringLiteral("label")).toString(key);
        const QString type = f.value(QStringLiteral("type")).toString();
        if (type == QStringLiteral("bool"))
        {
            auto *cb = new QCheckBox(host);
            cb->setChecked(f.value(QStringLiteral("default")).toBool(false));
            cb->setProperty("schemaKey", key);
            form->addRow(label, cb);
        }
        else if (f.value(QStringLiteral("options")).isArray())
        {
            auto *cb = new QComboBox(host);
            const QString def = f.value(QStringLiteral("default")).toString();
            for (const QJsonValue &ov : f.value(QStringLiteral("options")).toArray())
            {
                const QJsonObject o = ov.toObject();
                cb->addItem(o.value(QStringLiteral("label")).toString(o.value(QStringLiteral("value")).toString()),
                            o.value(QStringLiteral("value")).toString());
            }
            const int idx = cb->findData(def);
            if (idx >= 0)
                cb->setCurrentIndex(idx);
            cb->setProperty("schemaKey", key);
            form->addRow(label, cb);
        }
        else
        {
            auto *edit = new QLineEdit(host);
            edit->setText(f.value(QStringLiteral("default")).toVariant().toString());
            if (type == QStringLiteral("number") || type == QStringLiteral("integer"))
                edit->setPlaceholderText(QStringLiteral("数值"));
            edit->setProperty("schemaKey", key);
            form->addRow(label, edit);
        }
    }
    return options;
}

QJsonObject readSchemaFields(QWidget *host)
{
    QJsonObject out;
    const auto widgets = host->findChildren<QWidget *>();
    for (QWidget *w : widgets)
    {
        const QString key = w->property("schemaKey").toString();
        if (key.isEmpty())
            continue;
        if (auto *cb = qobject_cast<QCheckBox *>(w))
            out.insert(key, cb->isChecked());
        else if (auto *combo = qobject_cast<QComboBox *>(w))
            out.insert(key, combo->currentData().toString());
        else if (auto *edit = qobject_cast<QLineEdit *>(w))
        {
            const QString text = edit->text().trimmed();
            if (!text.isEmpty())
                out.insert(key, text);
        }
    }
    return out;
}

} // namespace

ImportDialogResult runImportDialog(const QStringList &parserIds, const QString &initialPath, QWidget *parent,
                                   dialogs::IFileDialogService *fileDialogs)
{
    ImportDialogResult result;
    QDialog dlg(parent);
    dlg.setWindowTitle(QStringLiteral("打开数据"));
    dlg.setMinimumSize(640, 520);
    dlg.resize(760, 600);
    auto *root = new QVBoxLayout(&dlg);

    // 1 · 数据源
    auto *srcBox = new QGroupBox(QStringLiteral("1 · 数据源"));
    auto *srcForm = new QFormLayout(srcBox);
    auto *formatCombo = new QComboBox(&dlg);
    for (const QString &id : parserIds)
        formatCombo->addItem(displayNameOf(id), id);
    auto *pathEdit = new QLineEdit(&dlg);
    pathEdit->setReadOnly(true);
    auto *browse = new QPushButton(QStringLiteral("选择文件…"), &dlg);
    auto *pathRow = new QWidget(&dlg);
    auto *pathLay = new QHBoxLayout(pathRow);
    pathLay->setContentsMargins(0, 0, 0, 0);
    pathLay->addWidget(pathEdit, 1);
    pathLay->addWidget(browse);
    srcForm->addRow(QStringLiteral("格式"), formatCombo);
    srcForm->addRow(QStringLiteral("文件"), pathRow);
    root->addWidget(srcBox);

    // 2 · 解析选项（schema 字段）
    auto *optBox = new QGroupBox(QStringLiteral("2 · 解析选项"));
    auto *optLay = new QVBoxLayout(optBox);
    auto *fieldsHost = new QWidget(optBox);
    auto *fieldsForm = new QFormLayout(fieldsHost);
    optLay->addWidget(fieldsHost);
    root->addWidget(optBox, 1);

    // 3 · 文件信息预览
    auto *prevBox = new QGroupBox(QStringLiteral("3 · 预览"));
    auto *prevLay = new QFormLayout(prevBox);
    auto *nameLabel = new QLabel(QStringLiteral("—"), prevBox);
    auto *usageLabel = new QLabel(QStringLiteral("—"), prevBox);
    auto *usageWrap = new QLabel(QStringLiteral("—"), prevBox);
    usageWrap->setWordWrap(true);
    auto *fileInfo = new QLabel(QStringLiteral("—"), prevBox);
    prevLay->addRow(QStringLiteral("协议"), nameLabel);
    prevLay->addRow(QStringLiteral("说明"), usageWrap);
    prevLay->addRow(QStringLiteral("扩展名"), usageLabel);
    prevLay->addRow(QStringLiteral("文件"), fileInfo);
    root->addWidget(prevBox);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("加载"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    root->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    // 切换格式：重建 schema 字段 + 更新协议信息。
    auto refreshSchema = [&]() {
        while (fieldsForm->count() > 0)
        {
            QLayoutItem *item = fieldsForm->takeAt(0);
            if (!item)
                break;
            if (QWidget *w = item->widget())
            {
                w->setParent(nullptr);
                delete w;
            }
            delete item;
        }
        const QString id = formatCombo->currentData().toString();
        nameLabel->setText(protocolNameOf(id));
        usageWrap->setText(usageOf(id).isEmpty() ? QStringLiteral("（无说明）") : usageOf(id));
        usageLabel->setText(extensionsOf(id).join(QStringLiteral(", ")));
        collectSchemaFields(fieldsHost, fieldsForm, schemaOf(id));
    };
    QObject::connect(formatCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), &dlg, refreshSchema);

    auto setPath = [&](const QString &path) {
        pathEdit->setText(path);
        const QString guessed = guessFormat(path, parserIds);
        if (!guessed.isEmpty())
        {
            const int idx = formatCombo->findData(guessed);
            if (idx >= 0)
                formatCombo->setCurrentIndex(idx);
        }
        QFileInfo fi(path);
        fileInfo->setText(fi.exists() ? QStringLiteral("%1  ·  %2 字节").arg(fi.fileName()).arg(fi.size())
                                      : QStringLiteral("%1（文件不存在）").arg(fi.fileName()));
    };

    QObject::connect(browse, &QPushButton::clicked, &dlg, [&]() {
        // 文件选择统一走 VSCode IFileDialogService 契约；原生 QFileDialog 渲染由组合根注入，
        // headless 未注入时契约返回空（用户取消），dataload 不直接依赖 Qt 对话框。
        QString path;
        if (fileDialogs)
        {
            dialogs::IOpenDialogOptions options;
            options.title = QStringLiteral("选择数据文件");
            dialogs::FileFilter dataFilter;
            for (const QString &id : parserIds)
                for (const QString &ext : extensionsOf(id))
                    dataFilter.extensions << ext;
            dataFilter.name = QStringLiteral("数据文件");
            dialogs::FileFilter allFilter{{QStringLiteral("*")}, QStringLiteral("所有文件")};
            options.filters = QList<dialogs::FileFilter>{dataFilter, allFilter};
            const QList<foundation::URI> picked = fileDialogs->showOpenDialog(options);
            if (!picked.isEmpty())
                path = picked.first().path();
        }
        if (!path.isEmpty())
            setPath(path);
    });

    if (!initialPath.isEmpty())
        setPath(initialPath);
    if (formatCombo->count() > 0)
        refreshSchema();
    else
        nameLabel->setText(QStringLiteral("（没有已注册的解析器）"));

    if (dlg.exec() != QDialog::Accepted || pathEdit->text().isEmpty())
        return result;
    result.accepted = true;
    result.path = pathEdit->text();
    result.format = formatCombo->currentData().toString();
    const QJsonObject params = readSchemaFields(fieldsHost);
    if (!params.isEmpty())
        result.optionsJson = QString::fromUtf8(QJsonDocument(params).toJson(QJsonDocument::Compact));
    return result;
}

LiveConnectDialogResult runLiveConnectDialog(const QStringList &parserIds, QWidget *parent,
                                             dialogs::IFileDialogService *fileDialogs)
{
    LiveConnectDialogResult result;
    QDialog dlg(parent);
    dlg.setWindowTitle(QStringLiteral("连接实时源"));
    dlg.setModal(true);
    dlg.setMinimumWidth(440);
    auto *lay = new QVBoxLayout(&dlg);
    lay->setContentsMargins(16, 14, 16, 12);
    lay->setSpacing(10);

    auto *title = new QLabel(QStringLiteral("接一个正在输出数据的源"), &dlg);
    lay->addWidget(title);
    auto *sub = new QLabel(QStringLiteral("字节到达即按解析器落库；断流不会关掉数据源，可随时暂停/重连。"), &dlg);
    sub->setWordWrap(true);
    lay->addWidget(sub);

    auto *formHost = new QWidget(&dlg);
    auto *formV = new QVBoxLayout(formHost);
    formV->setContentsMargins(0, 0, 0, 0);
    formV->setSpacing(8);
    auto addRow = [&](const QString &label, QWidget *field, QWidget *trailing = nullptr) {
        auto *row = new QWidget(formHost);
        auto *h = new QHBoxLayout(row);
        h->setContentsMargins(0, 0, 0, 0);
        h->setSpacing(6);
        auto *lab = new QLabel(label, row);
        lab->setFixedWidth(48);
        h->addWidget(lab);
        h->addWidget(field, 1);
        if (trailing)
            h->addWidget(trailing);
        formV->addWidget(row);
        return row;
    };

    auto *transport = new QComboBox(formHost);
    transport->addItems({QStringLiteral("UDP"), QStringLiteral("TCP"), QStringLiteral("串口")});
    addRow(QStringLiteral("传输"), transport);

    auto *host = new QLineEdit(formHost);
    host->setText(QStringLiteral("0.0.0.0"));
    host->setPlaceholderText(QStringLiteral("0.0.0.0 = 监听"));
    auto *hostRow = addRow(QStringLiteral("地址"), host);
    auto *port = new QSpinBox(formHost);
    port->setRange(1, 65535);
    port->setValue(14550);
    auto *portRow = addRow(QStringLiteral("端口"), port);
    auto *device = new QLineEdit(formHost);
    device->setPlaceholderText(QStringLiteral("/dev/ttyUSB0 或 COM3"));
    auto *browseDev = new QPushButton(QStringLiteral("浏览"), formHost);
    browseDev->setFixedWidth(64);
    auto *deviceRow = addRow(QStringLiteral("设备"), device, browseDev);
    auto *baud = new QComboBox(formHost);
    baud->setEditable(true);
    baud->addItems({QStringLiteral("115200"), QStringLiteral("57600"), QStringLiteral("921600"),
                    QStringLiteral("460800"), QStringLiteral("230400"), QStringLiteral("38400"),
                    QStringLiteral("9600")});
    auto *baudRow = addRow(QStringLiteral("波特率"), baud);

    auto *parser = new QComboBox(formHost);
    for (const QString &id : parserIds)
        parser->addItem(id);
    if (parser->count() == 0)
        parser->addItem(QStringLiteral("custom-protocol"));
    else if (int cp = parser->findText(QStringLiteral("custom-protocol")); cp >= 0)
        parser->setCurrentIndex(cp);
    addRow(QStringLiteral("解析器"), parser);

    auto *tpl = new QLineEdit(formHost);
    tpl->setPlaceholderText(QStringLiteral("协议模板（custom-protocol 必填）"));
    auto *browseTpl = new QPushButton(QStringLiteral("选择"), formHost);
    browseTpl->setFixedWidth(64);
    auto *tplRow = addRow(QStringLiteral("模板"), tpl, browseTpl);
    lay->addWidget(formHost);

    auto *preview = new QLabel(&dlg);
    preview->setWordWrap(true);
    preview->setTextInteractionFlags(Qt::TextSelectableByMouse);
    lay->addWidget(preview);
    auto *error = new QLabel(&dlg);
    error->setWordWrap(true);
    error->hide();
    lay->addWidget(error);

    auto composeUrl = [&]() -> QString {
        const int t = transport->currentIndex();
        if (t == 0 || t == 1)
            return QStringLiteral("%1://%2:%3")
                .arg(t == 0 ? QStringLiteral("udp") : QStringLiteral("tcp"), host->text().trimmed())
                .arg(port->value());
        if (device->text().trimmed().isEmpty())
            return QString();
        return QStringLiteral("serial://%1:%2").arg(device->text().trimmed()).arg(baud->currentText().trimmed());
    };
    auto refresh = [&]() {
        const bool serial = transport->currentIndex() == 2;
        hostRow->setVisible(!serial);
        portRow->setVisible(!serial);
        deviceRow->setVisible(serial);
        baudRow->setVisible(serial);
        tplRow->setVisible(parser->currentText() == QLatin1String("custom-protocol"));
        error->hide();
        const QString url = composeUrl();
        preview->setText(url.isEmpty() ? QStringLiteral("填写端点后这里显示最终 url") : url);
    };
    QObject::connect(transport, QOverload<int>::of(&QComboBox::currentIndexChanged), &dlg, refresh);
    QObject::connect(parser, &QComboBox::currentTextChanged, &dlg, refresh);
    QObject::connect(port, QOverload<int>::of(&QSpinBox::valueChanged), &dlg, refresh);
    QObject::connect(host, &QLineEdit::textChanged, &dlg, refresh);
    QObject::connect(device, &QLineEdit::textChanged, &dlg, refresh);
    QObject::connect(baud, &QComboBox::currentTextChanged, &dlg, refresh);
    QObject::connect(browseDev, &QPushButton::clicked, &dlg, [&]() {
        if (!fileDialogs)
            return;
        dialogs::IOpenDialogOptions options;
        options.title = QStringLiteral("选择串口设备");
        const QList<foundation::URI> picked = fileDialogs->showOpenDialog(options);
        if (!picked.isEmpty())
            device->setText(picked.first().path());
    });
    QObject::connect(browseTpl, &QPushButton::clicked, &dlg, [&]() {
        if (!fileDialogs)
            return;
        dialogs::IOpenDialogOptions options;
        options.title = QStringLiteral("选择协议模板");
        options.filters = QList<dialogs::FileFilter>{{{QStringLiteral("*.json")}, QStringLiteral("协议模板")},
                                                     {{QStringLiteral("*")}, QStringLiteral("所有文件")}};
        const QList<foundation::URI> picked = fileDialogs->showOpenDialog(options);
        if (!picked.isEmpty())
            tpl->setText(picked.first().path());
    });

    auto *btnRow = new QHBoxLayout();
    btnRow->addStretch(1);
    auto *cancel = new QPushButton(QStringLiteral("取消"), &dlg);
    cancel->setFixedWidth(80);
    auto *ok = new QPushButton(QStringLiteral("连接"), &dlg);
    ok->setFixedWidth(96);
    ok->setDefault(true);
    btnRow->addWidget(cancel);
    btnRow->addWidget(ok);
    lay->addLayout(btnRow);
    QObject::connect(cancel, &QPushButton::clicked, &dlg, &QDialog::reject);
    QObject::connect(ok, &QPushButton::clicked, &dlg, [&]() {
        error->hide();
        const QString url = composeUrl();
        if (url.isEmpty())
        {
            error->setText(QStringLiteral("请填写端点（串口需要设备路径）"));
            error->show();
            return;
        }
        if (parser->currentText() == QLatin1String("custom-protocol") && tpl->text().trimmed().isEmpty())
        {
            error->setText(QStringLiteral("custom-protocol 需要一个协议模板，请选择模板文件"));
            error->show();
            return;
        }
        result.accepted = true;
        result.url = url;
        result.parser = parser->currentText();
        result.templatePath = tpl->text().trimmed();
        dlg.accept();
    });

    refresh();
    dlg.exec();
    return result;
}

FilterEditorDialogResult runFilterEditorDialog(const QString &contextTitle, const QStringList &filterIds,
                                               QWidget *parent)
{
    FilterEditorDialogResult result;
    QDialog dlg(parent);
    dlg.setWindowTitle(
        QStringLiteral("过滤器 · %1").arg(contextTitle.isEmpty() ? QStringLiteral("通道") : contextTitle));
    dlg.resize(520, 420);
    auto *root = new QVBoxLayout(&dlg);

    auto *combo = new QComboBox(&dlg);
    const QStringList ids = filterIds.isEmpty()
                                ? QStringList{QStringLiteral("absolute"),   QStringLiteral("normalize"),
                                              QStringLiteral("scale"),      QStringLiteral("derivative"),
                                              QStringLiteral("integral"),   QStringLiteral("moving_average"),
                                              QStringLiteral("moving_rms"), QStringLiteral("moving_variance")}
                                : filterIds;
    for (const QString &id : ids)
        combo->addItem(id, id);
    root->addWidget(new QLabel(QStringLiteral("选择算子："), &dlg));
    root->addWidget(combo);

    auto *desc = new QLabel(&dlg);
    desc->setWordWrap(true);
    desc->setText(QStringLiteral("算子的输出结果作为独立派生序列登记，不写回原始数据。"));
    root->addWidget(desc);

    auto *paramHost = new QWidget(&dlg);
    auto *paramForm = new QFormLayout(paramHost);
    root->addWidget(paramHost);
    root->addStretch(1);

    // scale / 滑动窗口类算子需要数值参数。按算子 id 给对应参数控件。
    auto rebuildParams = [&]() {
        while (paramForm->count() > 0)
        {
            QLayoutItem *item = paramForm->takeAt(0);
            if (!item)
                break;
            if (QWidget *w = item->widget())
            {
                w->setParent(nullptr);
                delete w;
            }
            delete item;
        }
        const QString id = combo->currentData().toString();
        if (id == QStringLiteral("scale"))
        {
            auto *s = new QLineEdit(paramHost);
            s->setProperty("schemaKey", QStringLiteral("value_scale"));
            s->setText(QStringLiteral("1"));
            paramForm->addRow(QStringLiteral("比例"), s);
            auto *o = new QLineEdit(paramHost);
            o->setProperty("schemaKey", QStringLiteral("value_offset"));
            o->setText(QStringLiteral("0"));
            paramForm->addRow(QStringLiteral("偏移"), o);
        }
        else if (id.startsWith(QStringLiteral("moving_")))
        {
            auto *w = new QSpinBox(paramHost);
            w->setRange(1, 10000);
            w->setValue(10);
            w->setProperty("schemaKey", QStringLiteral("window"));
            paramForm->addRow(QStringLiteral("窗口"), w);
        }
        else
            paramForm->addRow(new QLabel(QStringLiteral("（该算子无参数）"), paramHost));
    };
    QObject::connect(combo, QOverload<int>::of(&QComboBox::currentIndexChanged), &dlg, rebuildParams);
    rebuildParams();

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    root->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() != QDialog::Accepted)
        return result;
    result.accepted = true;
    result.filterId = combo->currentData().toString();
    const auto widgets = paramHost->findChildren<QWidget *>();
    for (QWidget *w : widgets)
    {
        const QString key = w->property("schemaKey").toString();
        if (key.isEmpty())
            continue;
        if (auto *spin = qobject_cast<QSpinBox *>(w))
            result.params.insert(key, spin->value());
        else if (auto *edit = qobject_cast<QLineEdit *>(w))
        {
            bool ok = false;
            const double d = edit->text().toDouble(&ok);
            if (ok)
                result.params.insert(key, d);
        }
    }
    return result;
}

void runPropertiesDialog(const QJsonObject &schema, QWidget *parent)
{
    QDialog dlg(parent);
    dlg.setWindowTitle(QStringLiteral("属性 · %1").arg(schema.value(QStringLiteral("title")).toString()));
    dlg.setMinimumSize(420, 300);
    auto *root = new QVBoxLayout(&dlg);

    const QJsonArray objects = schema.value(QStringLiteral("objects")).toArray();
    for (const QJsonValue &ov : objects)
    {
        const QJsonObject obj = ov.toObject();
        const QString label = obj.value(QStringLiteral("label")).toString();
        auto *box = new QGroupBox(label.isEmpty() ? QStringLiteral("属性") : label, &dlg);
        auto *form = new QFormLayout(box);
        const QJsonArray rows = obj.value(QStringLiteral("rows")).toArray();
        for (const QJsonValue &rv : rows)
        {
            const QJsonObject row = rv.toObject();
            auto *value = new QLabel(row.value(QStringLiteral("value")).toString(), box);
            value->setWordWrap(true);
            value->setTextInteractionFlags(Qt::TextSelectableByMouse);
            form->addRow(row.value(QStringLiteral("label")).toString(), value);
        }
        root->addWidget(box);
    }
    if (objects.isEmpty())
        root->addWidget(new QLabel(QStringLiteral("（无属性）"), &dlg));
    root->addStretch(1);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dlg);
    root->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    dlg.exec();
}

} // namespace nextpilot::plotscope::contrib::data
