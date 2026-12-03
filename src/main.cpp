// Yue — hold Left Alt to type Cantonese into the focused window.

#include <QAction>
#include <QApplication>
#include <QCoreApplication>
#include <QIcon>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalServer>
#include <QLocalSocket>
#include <QMenu>
#include <QPainter>
#include <QPixmap>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSystemTrayIcon>
#include <QTimer>
#include <QUrl>

#include "backend.h"
#include "dictation.h"
#include "library.h"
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
        QJsonArray history;
        for (const auto &clip : YueLibrary::recent())
            history.append(QJsonObject{{"text", clip.text}, {"ms", clip.ms}});
        const QJsonObject object{{"models", YueDictation::modelsPresent()},
                                 {"server", YueDictation::serverRunning() ? "running" : "stopped"},
                                 {"last", YueDictation::lastTranscript()},
                                 {"hotkey", YueLibrary::hotkeyName()},
                                 {"history", history},
                                 {"cacheMb", YueLibrary::cacheBytes() / (1024.0 * 1024.0)},
                                 {"cacheLimitMb", YueLibrary::cacheLimitMb()}};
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

    const bool background = hasFlag(argc, argv, "--background");
    const QString instance = qEnvironmentVariable("YUE_INSTANCE", "yue-gui");
    {
        QLocalSocket socket;
        socket.connectToServer(instance);
        if (socket.waitForConnected(200)) {
            socket.write(background ? "ping\n" : "show\n");
            socket.waitForBytesWritten(200);
            return 0;
        }
    }

    QApplication app(argc, argv);
    app.setApplicationName("yue");
    app.setApplicationVersion("0.2.0");
    app.setDesktopFileName("yue");
    app.setQuitOnLastWindowClosed(false);
    QQuickStyle::setStyle("Material");

    QPixmap pixmap(64, 64);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(QStringLiteral("#FFD60A")));
    painter.drawRoundedRect(QRectF(1, 1, 62, 62), 14, 14);
    painter.setBrush(QColor(QStringLiteral("#1a1a1a")));
    const qreal barHeights[5] = {16, 28, 40, 24, 18};
    for (int i = 0; i < 5; ++i) {
        const qreal height = barHeights[i];
        painter.drawRoundedRect(QRectF(12 + i * 9, 32 - height / 2, 5, height), 2, 2);
    }
    painter.end();
    const QIcon icon(pixmap);
    app.setWindowIcon(icon);

    YueLibrary::syncHotkeyFile();
    Translator translator;
    app.installTranslator(&translator);
    Theme theme;
    Backend backend;

    QQmlApplicationEngine engine;
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    engine.rootContext()->setContextProperty("translator", &translator);
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("backend", &backend);
    engine.rootContext()->setContextProperty("startHidden", background && !qEnvironmentVariableIsSet("YUE_GRAB"));
    engine.load(QUrl(QStringLiteral("qrc:/Main.qml")));
    if (engine.rootObjects().isEmpty())
        return 1;

    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
    auto showWindow = [window] {
        window->show();
        window->raise();
        window->requestActivate();
    };

    QSystemTrayIcon tray(icon);
    tray.setToolTip(QStringLiteral("Yue — %1").arg(backend.hotkeyName()));
    QObject::connect(&backend, &Backend::changed, &tray, [&tray, &backend] {
        tray.setToolTip(QStringLiteral("Yue — %1").arg(backend.hotkeyName()));
    });
    QMenu menu;
    QObject::connect(menu.addAction(QStringLiteral("Open")), &QAction::triggered, &app, showWindow);
    QObject::connect(menu.addAction(QStringLiteral("Quit")), &QAction::triggered, &backend, &Backend::requestQuit);
    tray.setContextMenu(&menu);
    QObject::connect(&tray, &QSystemTrayIcon::activated, &app, [showWindow](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick)
            showWindow();
    });
    if (!qEnvironmentVariableIsSet("YUE_GRAB"))
        tray.show();

    QObject::connect(&backend, &Backend::quit, &app, &QCoreApplication::quit);

    QLocalServer server;
    QLocalServer::removeServer(instance);
    server.listen(instance);
    QObject::connect(&server, &QLocalServer::newConnection, &server, [&server, showWindow] {
        while (auto *socket = server.nextPendingConnection()) {
            QObject::connect(socket, &QLocalSocket::readyRead, socket, [socket, showWindow] {
                if (socket->readAll().contains("show"))
                    showWindow();
                socket->disconnectFromServer();
            });
        }
    });

    if (qEnvironmentVariableIsSet("YUE_GRAB")) {
        QTimer::singleShot(200, window, [window, &app] {
            window->grabWindow().save(qEnvironmentVariable("YUE_GRAB"));
            app.exit(0);
        });
    }

    return app.exec();
}
