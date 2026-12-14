#include "base/browser/ui/themeIcon/themeIconRenderer.h"

#include <QFile>
#include <QImage>
#include <QPainter>

namespace nextpilot::plotscope::base {

QIcon renderThemeIcon(const ThemeIcon &icon, const QColor &color)
{
    if (icon.id.isEmpty())
        return QIcon();
    const QString path = QStringLiteral(":/icons/%1.svg").arg(icon.id);
    if (!QFile::exists(path))
        return QIcon();

    const QIcon source(path);
    if (source.isNull())
        return QIcon();
    if (!color.isValid())
        return source;

    QIcon rendered;
    for (const int size : {16, 20, 24, 32})
    {
        // pixmap 在缩放屏幕上按 devicePixelRatio 放大（16 逻辑 → 20 物理），
        // 这个比例必须带到输出上：fromImage 出来的 pixmap 默认 1.0，QIcon 会把
        // 20×20 当成 20 逻辑像素的图标，绘制到 16×16 区域时右下被裁（图标底边消失）。
        const QPixmap sourcePixmap = source.pixmap(QSize(size, size));
        QImage image = sourcePixmap.toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);
        if (image.isNull())
            continue;
        QPainter painter(&image);
        // SourceIn：保留原始 alpha（含抗锯齿边缘），RGB 整体替换成目标色。
        painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
        painter.fillRect(image.rect(), color);
        painter.end();
        QPixmap out = QPixmap::fromImage(image);
        out.setDevicePixelRatio(sourcePixmap.devicePixelRatio());
        rendered.addPixmap(out);
    }
    return rendered;
}

} // namespace nextpilot::plotscope::base
