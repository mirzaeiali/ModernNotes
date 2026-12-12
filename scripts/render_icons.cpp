// Small development utility: rasterise the master SVG at fixed sizes.
// Built on demand by scripts/render_icons.ps1; not part of the application.
#include <QDir>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QSvgRenderer>
#include <QTextStream>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    if (argc < 3) {
        QTextStream(stderr) << "usage: render_icons <master.svg> <output-dir>\n";
        return 2;
    }

    const QString source = QString::fromLocal8Bit(argv[1]);
    const QString outputDir = QString::fromLocal8Bit(argv[2]);
    QSvgRenderer renderer(source);
    if (!renderer.isValid()) {
        QTextStream(stderr) << "invalid SVG: " << source << "\n";
        return 1;
    }

    QDir().mkpath(outputDir);
    const QList<int> sizes = { 16, 24, 32, 48, 64, 128, 256, 512 };
    for (int size : sizes) {
        QImage image(size, size, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
        renderer.render(&painter, QRectF(0, 0, size, size));
        painter.end();
        const QString path = QStringLiteral("%1/telenote-%2.png").arg(outputDir).arg(size);
        if (!image.save(path))
            return 1;
    }
    return 0;
}
