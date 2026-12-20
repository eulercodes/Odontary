#include "presentation/MainWindow.h"
#include "presentation/Theme.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QPainter>
#include <QPixmap>
#include <QSettings>
#include <QSplashScreen>

namespace
{

QPixmap buildSplash()
{
    QPixmap pm(560, 300);
    pm.fill(QColor(11, 27, 43));
    QPainter p(&pm);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.drawPixmap(30, 40, QPixmap(QStringLiteral(":/icons/app-icon-128.png")));
    QFont title = p.font();
    title.setPointSize(30);
    title.setBold(true);
    p.setFont(title);
    p.setPen(QColor(232, 238, 244));
    p.drawText(190, 100, QStringLiteral("Odontary"));
    QFont sub = p.font();
    sub.setPointSize(13);
    sub.setBold(false);
    p.setFont(sub);
    p.setPen(QColor(22, 208, 220));
    p.drawText(192, 135, QStringLiteral("Better dental data. Better AI."));
    p.setPen(QColor(140, 160, 180));
    p.drawText(192, 260, QStringLiteral("Version %1").arg(QStringLiteral(ODONTARY_VERSION)));
    return pm;
}

} // namespace

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Odontary"));
    QApplication::setOrganizationName(QStringLiteral("Odontary"));
    QApplication::setApplicationVersion(QStringLiteral(ODONTARY_VERSION));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Odontary — Better dental data. Better AI."));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addPositionalArgument(QStringLiteral("project"), QStringLiteral("Project folder to open (optional)."));
    parser.process(app);

    const bool dark = QSettings().value(QStringLiteral("ui/theme"), QStringLiteral("dark")).toString() != QLatin1String("light");
    odontary::ui::applyTheme(app, dark ? odontary::ui::Theme::Dark : odontary::ui::Theme::Light);

    QSplashScreen splash(buildSplash());
    splash.show();
    app.processEvents();

    odontary::ui::MainWindow window;
    window.show();
    splash.finish(&window);

    const QStringList args = parser.positionalArguments();
    if (!args.isEmpty())
        window.openProject(args.first());
    return app.exec();
}
