// Yue — hold Left Alt to type Cantonese into the focused window.

#include <QCoreApplication>
#include <QGuiApplication>
#include <QIcon>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>
#include <QUrl>

#include "backend.h"
#include "dictation.h"
#include "theme.h"
#include "translator.h"

#include <stdio.h>

static bool hasFlag(int argc, char **argv, const char *flag) {
    for (int i = 2; i < argc; ++i)
        if (qstrcmp(argv[i], flag) == 0)
            return true;
    return false;
}

static int runCli(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    const QString command = QString::fromLocal8Bit(argv[1]);

    if (command == QLatin1String("press"))
        return YueDictation::press(hasFlag(argc, argv, "--armed"));
    if (command == QLatin1String("cancel"))
        return YueDictation::cancel();
    if (command == QLatin1String("release") || command == QLatin1String("stop")) {
        QString text;
        return YueDictation::release(!hasFlag(argc, argv, "--no-paste"), &text);
    }
    if (command == QLatin1String("status")) {
        const QJsonObject object{{"models", YueDictation::modelsPresent()},
                                 {"server", YueDictation::serverRunning() ? "running" : "stopped"},
                                 {"last", YueDictation::lastTranscript()}};
        fprintf(stdout, "%s\n", QJsonDocument(object).toJson(QJsonDocument::Compact).constData());
        return 0;
    }
    if (command == QLatin1String("asr")) {
        const QString action = argc > 2 ? QString::fromLocal8Bit(argv[2]) : QString();
        if (action == QLatin1String("start")) {
            QString message;
            const int code = YueDictation::serverStart(&message);
            fprintf(code == 0 ? stdout : stderr, "%s\n", message.toUtf8().constData());
            return code;
        }
        if (action == QLatin1String("stop"))
            return YueDictation::serverStop();
        if (action == QLatin1String("status")) {
            fprintf(stdout, "%s\n", YueDictation::serverRunning() ? "running" : "stopped");
            return 0;
        }
    }

    fprintf(stderr, "usage: yue [open]\n"
                    "       yue press [--armed]\n"
                    "       yue release [--no-paste]\n"
                    "       yue cancel\n"
                    "       yue status\n"
                    "       yue asr start|stop|status\n");
    return 2;
}

int main(int argc, char *argv[]) {
    const QString command = argc > 1 ? QString::fromLocal8Bit(argv[1]) : QStringLiteral("open");
    if (command != QLatin1String("open"))
        return runCli(argc, argv);

    QGuiApplication app(argc, argv);
    app.setApplicationName("yue");
    app.setApplicationVersion("0.1.0");
    app.setDesktopFileName("yue");
    app.setWindowIcon(QIcon::fromTheme("yue"));
    QQuickStyle::setStyle("Material");

    Translator translator;
    app.installTranslator(&translator);
    Theme theme;
    Backend backend;

    QQmlApplicationEngine engine;
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    engine.rootContext()->setContextProperty("translator", &translator);
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("backend", &backend);
    engine.load(QUrl(QStringLiteral("qrc:/Main.qml")));
    if (engine.rootObjects().isEmpty())
        return 1;

    if (qEnvironmentVariableIsSet("YUE_GRAB")) {
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
        QTimer::singleShot(200, window, [window, &app] {
            window->grabWindow().save(qEnvironmentVariable("YUE_GRAB"));
            app.exit(0);
        });
    }

    return app.exec();
}
