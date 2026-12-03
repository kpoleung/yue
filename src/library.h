#pragma once

#include <QString>
#include <QVariantList>
#include <QVector>

// The last three transcripts, and the audio kept until the cache limit.
struct YueClip {
    QString text;
    QString audio;
    qint64 bytes = 0;
    qint64 ms = 0;
};

// Settings live in the config dir. The Hyprland listener reads `hotkey` there,
// a single evdev+8 keycode, so a change applies on the next press.
class YueLibrary {
public:
    static QString iconStyle();
    static bool setIconStyle(const QString &style);

    static int hotkey();
    static QString hotkeyName(int code = -1);
    static bool hotkeyAllowed(int code);
    static int hotkeyFromQt(int qtKey);
    static bool setHotkey(int code);
    static void syncHotkeyFile();

    static int cacheLimitMb();
    static void setCacheLimitMb(int mb);
    static qint64 cacheBytes();
    static void pruneTo(qint64 limitBytes);
    static void clearAudio();

    static QVector<YueClip> recent();
    static QVariantList recentVariant();
    static void remember(const QString &text, const QString &wavPath);
};
