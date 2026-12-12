#include <QDir>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QIcon>
#include <QLoggingCategory>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStandardPaths>
#include <cstdio>
#include <memory>
#include "backend.hpp"
#include "devtools.hpp"

int main(int argc, char* argv[]) {
    // Estilo "Basic": el más liviano de Qt Quick Controls; todo el look lo pone nuestro QML.
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    // Aviso inofensivo del portal de escritorio cuando se corre sin instalar.
    QLoggingCategory::setFilterRules(QStringLiteral("qt.qpa.services.warning=false"));
    QGuiApplication app(argc, argv);
    QGuiApplication::setOrganizationName(QStringLiteral("Finanzas"));
    QGuiApplication::setApplicationName(QStringLiteral("Finanzas"));
    QGuiApplication::setApplicationVersion(QStringLiteral(FINANZAS_VERSION));
    QGuiApplication::setDesktopFileName(QStringLiteral("finanzas"));
    QGuiApplication::setWindowIcon(QIcon(QStringLiteral(":/qt/qml/Finanzas/assets/icon.svg")));

    const int fid = QFontDatabase::addApplicationFont(QStringLiteral(":/qt/qml/Finanzas/assets/fonts/Geist.ttf"));
    QFontDatabase::addApplicationFont(QStringLiteral(":/qt/qml/Finanzas/assets/fonts/GeistMono.ttf"));
    if (fid >= 0) {
        QFont f(QFontDatabase::applicationFontFamilies(fid).value(0), 10);
        f.setHintingPreference(QFont::PreferNoHinting);
        QGuiApplication::setFont(f);
    }

    // Herramienta de ícono: sale antes de abrir cualquier base de datos.
    if (devtools::renderIcon()) return 0;

    // Base de datos: un archivo en la carpeta de datos del usuario.
    //   Linux:   ~/.local/share/Finanzas/Finanzas/finanzas.db
    //   Windows: %APPDATA%\Finanzas\Finanzas\finanzas.db
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    const QString dbPath = qEnvironmentVariable("FINANZAS_DB", dir + QStringLiteral("/finanzas.db"));

    std::unique_ptr<Backend> backend;
    try {
        backend = std::make_unique<Backend>(dbPath);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "Error al abrir la base de datos: %s\n", e.what());
        return 1;
    }

    if (devtools::selfTestRequested()) devtools::captureMessages();

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(2); }, Qt::QueuedConnection);
    engine.loadFromModule("Finanzas", "Main");

    devtools::installScreenshots(engine);
    devtools::installSelfTest(engine);
    const int rc = QGuiApplication::exec();
    return rc;
}
