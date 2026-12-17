#include "XlsxWriter.h"

#include <QByteArray>
#include <QDataStream>
#include <QFile>
#include <QScopeGuard>
#include <QStringList>

#include <cmath>

namespace nextpilot::plotscope::data {
namespace {

// ZIP 用 CRC-32（IEEE 802.3），自实现以免引 zlib 链接依赖。
quint32 zipCrc32(const QByteArray &bytes)
{
    static quint32 table[256] = {};
    static const bool initialized = [] {
        for (quint32 i = 0; i < 256; ++i)
        {
            quint32 c = i;
            for (int k = 0; k < 8; ++k)
                c = (c & 1u) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
            table[i] = c;
        }
        return true;
    }();
    Q_UNUSED(initialized);
    quint32 crc = 0xFFFFFFFFu;
    for (char ch : bytes)
        crc = table[(crc ^ static_cast<uchar>(ch)) & 0xFFu] ^ (crc >> 8);
    return crc ^ 0xFFFFFFFFu;
}

QString xmlEscape(const QString &text)
{
    QString out;
    out.reserve(text.size());
    for (QChar ch : text)
    {
        switch (ch.unicode())
        {
            case '&': out += QStringLiteral("&amp;"); break;
            case '<': out += QStringLiteral("&lt;"); break;
            case '>': out += QStringLiteral("&gt;"); break;
            case '"': out += QStringLiteral("&quot;"); break;
            case '\'': out += QStringLiteral("&apos;"); break;
            default:
                // XML 1.0 非法控制字符直接丢；换行/制表保留。
                if (ch.unicode() < 0x20 && ch != QLatin1Char('\n') && ch != QLatin1Char('\t') &&
                    ch != QLatin1Char('\r'))
                    continue;
                out += ch;
        }
    }
    return out;
}

QString columnName(int index)
{
    QString name;
    int n = index + 1; // 0-based → 1-based
    while (n > 0)
    {
        --n;
        name.prepend(QChar(QLatin1Char('A').unicode() + (n % 26)));
        n /= 26;
    }
    return name;
}

QString sanitizeSheetName(QString name, int fallbackIndex)
{
    if (name.trimmed().isEmpty())
        name = QStringLiteral("Sheet%1").arg(fallbackIndex + 1);
    for (QChar &ch : name)
    {
        // Excel sheet 名禁止这些字符：方括号、冒号、星号、问号、斜杠、反斜杠
        if (ch == QLatin1Char('[') || ch == QLatin1Char(']') || ch == QLatin1Char(':') || ch == QLatin1Char('*') ||
            ch == QLatin1Char('?') || ch == QLatin1Char('/') || ch == QLatin1Char('\\'))
            ch = QLatin1Char('_');
    }
    return name.left(31); // Excel sheet 名上限 31 字符
}

bool looksNumeric(const QString &text, QString *normalized)
{
    if (text.isEmpty())
        return false;
    bool ok = false;
    const double value = text.toDouble(&ok);
    if (!ok || !std::isfinite(value))
        return false;
    if (normalized)
        *normalized = text;
    return true;
}

QByteArray sheetXml(const XlsxSheet &sheet, int index, QString *err)
{
    QString xml;
    xml += QStringLiteral("<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>");
    xml += QStringLiteral("<worksheet xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\">");
    xml += QStringLiteral("<sheetData>");
    // Excel 上限：1048576 行 × 16384 列；越界截掉，避免生成打不开的文件。
    const int rowLimit = qMin(sheet.rows.size(), 1048576);
    for (int r = 0; r < rowLimit; ++r)
    {
        const QStringList &cells = sheet.rows.at(r);
        xml += QStringLiteral("<row r=\"%1\">").arg(r + 1);
        const int colLimit = qMin(cells.size(), 16384);
        for (int c = 0; c < colLimit; ++c)
        {
            const QString &value = cells.at(c);
            if (value.isEmpty())
                continue;
            const QString ref = columnName(c) + QString::number(r + 1);
            if (looksNumeric(value, nullptr))
                xml += QStringLiteral("<c r=\"%1\"><v>%2</v></c>").arg(ref, xmlEscape(value));
            else
                xml += QStringLiteral("<c r=\"%1\" t=\"inlineStr\"><is><t>%2</t></is></c>").arg(ref, xmlEscape(value));
        }
        xml += QStringLiteral("</row>");
    }
    xml += QStringLiteral("</sheetData></worksheet>");
    Q_UNUSED(index);
    Q_UNUSED(err);
    return xml.toUtf8();
}

struct ZipEntry
{
    QString name;
    QByteArray data;
    quint32 crc = 0;
    quint32 offset = 0;
};

void writeU16(QDataStream &out, quint16 v) { out << v; }
void writeU32(QDataStream &out, quint32 v) { out << v; }

} // namespace

bool writeXlsx(const QString &path, const QVector<XlsxSheet> &sheets, QString *err)
{
    if (path.isEmpty())
    {
        if (err)
            *err = QStringLiteral("导出路径为空");
        return false;
    }

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
    {
        if (err)
            *err = file.errorString();
        return false;
    }
    const auto closeGuard = qScopeGuard([&file] { file.close(); });

    // ---- 生成 OOXML 部件 ----
    QString contentTypes;
    contentTypes += QStringLiteral("<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>");
    contentTypes += QStringLiteral("<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\">");
    contentTypes += QStringLiteral(
        "<Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/>");
    contentTypes += QStringLiteral("<Default Extension=\"xml\" ContentType=\"application/xml\"/>");
    contentTypes +=
        QStringLiteral("<Override PartName=\"/xl/workbook.xml\" "
                       "ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.sheet.main+xml\"/>");
    for (int i = 0; i < sheets.size(); ++i)
        contentTypes +=
            QStringLiteral(
                "<Override PartName=\"/xl/worksheets/sheet%1.xml\" "
                "ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml\"/>")
                .arg(i + 1);
    contentTypes += QStringLiteral("</Types>");

    const QByteArray rootRels =
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>"
        "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
        "<Relationship Id=\"rId1\" "
        "Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument\" "
        "Target=\"xl/workbook.xml\"/>"
        "</Relationships>";

    QString workbook;
    workbook += QStringLiteral("<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>");
    workbook +=
        QStringLiteral("<workbook xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\" "
                       "xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\"><sheets>");
    for (int i = 0; i < sheets.size(); ++i)
    {
        workbook += QStringLiteral("<sheet name=\"%1\" sheetId=\"%2\" r:id=\"rId%2\"/>")
                        .arg(xmlEscape(sanitizeSheetName(sheets.at(i).name, i)))
                        .arg(i + 1);
    }
    workbook += QStringLiteral("</sheets></workbook>");

    QString workbookRels;
    workbookRels += QStringLiteral("<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>");
    workbookRels +=
        QStringLiteral("<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">");
    for (int i = 0; i < sheets.size(); ++i)
    {
        workbookRels +=
            QStringLiteral("<Relationship Id=\"rId%1\" "
                           "Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/worksheet\" "
                           "Target=\"worksheets/sheet%1.xml\"/>")
                .arg(i + 1);
    }
    workbookRels += QStringLiteral("</Relationships>");

    QVector<ZipEntry> entries;
    auto addEntry = [&entries](const QString &name, const QByteArray &data) {
        entries.append(ZipEntry{name, data, 0, 0});
    };
    addEntry(QStringLiteral("[Content_Types].xml"), contentTypes.toUtf8());
    addEntry(QStringLiteral("_rels/.rels"), rootRels);
    addEntry(QStringLiteral("xl/workbook.xml"), workbook.toUtf8());
    addEntry(QStringLiteral("xl/_rels/workbook.xml.rels"), workbookRels.toUtf8());
    for (int i = 0; i < sheets.size(); ++i)
        addEntry(QStringLiteral("xl/worksheets/sheet%1.xml").arg(i + 1), sheetXml(sheets.at(i), i, err));

    // ---- 写 ZIP（STORE：不压缩，Excel/WPS 完全兼容，省掉 zlib 依赖）----
    QDataStream out(&file);
    out.setByteOrder(QDataStream::LittleEndian);
    const quint16 version = 20;
    const quint16 utf8Flag = 0x0800;
    const quint16 method = 0; // stored
    const quint16 modTime = 0;
    const quint16 modDate = 0x21; // 1980-01-01

    for (ZipEntry &entry : entries)
    {
        const QByteArray nameBytes = entry.name.toUtf8();
        entry.crc = zipCrc32(entry.data);
        entry.offset = static_cast<quint32>(file.pos());
        writeU32(out, 0x04034b50u); // local file header signature
        writeU16(out, version);
        writeU16(out, utf8Flag);
        writeU16(out, method);
        writeU16(out, modTime);
        writeU16(out, modDate);
        writeU32(out, entry.crc);
        writeU32(out, static_cast<quint32>(entry.data.size()));
        writeU32(out, static_cast<quint32>(entry.data.size()));
        writeU16(out, static_cast<quint16>(nameBytes.size()));
        writeU16(out, 0); // extra length
        file.write(nameBytes);
        file.write(entry.data);
    }

    const quint32 cdOffset = static_cast<quint32>(file.pos());
    for (const ZipEntry &entry : entries)
    {
        const QByteArray nameBytes = entry.name.toUtf8();
        writeU32(out, 0x02014b50u); // central directory signature
        writeU16(out, version);     // version made by
        writeU16(out, version);     // version needed
        writeU16(out, utf8Flag);
        writeU16(out, method);
        writeU16(out, modTime);
        writeU16(out, modDate);
        writeU32(out, entry.crc);
        writeU32(out, static_cast<quint32>(entry.data.size()));
        writeU32(out, static_cast<quint32>(entry.data.size()));
        writeU16(out, static_cast<quint16>(nameBytes.size()));
        writeU16(out, 0); // extra length
        writeU16(out, 0); // comment length
        writeU16(out, 0); // disk number
        writeU16(out, 0); // internal attrs
        writeU32(out, 0); // external attrs
        writeU32(out, entry.offset);
        file.write(nameBytes);
    }
    const quint32 cdSize = static_cast<quint32>(file.pos()) - cdOffset;
    writeU32(out, 0x06054b50u); // EOCD signature
    writeU16(out, 0);           // disk number
    writeU16(out, 0);           // disk with CD
    writeU16(out, static_cast<quint16>(entries.size()));
    writeU16(out, static_cast<quint16>(entries.size()));
    writeU32(out, cdSize);
    writeU32(out, cdOffset);
    writeU16(out, 0); // comment length

    if (out.status() != QDataStream::Ok)
    {
        if (err)
            *err = QStringLiteral("写入工作簿失败");
        return false;
    }
    return true;
}

} // namespace nextpilot::plotscope::data
