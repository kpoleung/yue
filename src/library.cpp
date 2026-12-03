#include "library.h"

#include "paths.h"

#include <algorithm>

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QVariantMap>

namespace {

QString hotkeyPath() {
    return YuePaths::configDir() + "/hotkey";
}

QString settingsPath() {
    return YuePaths::configDir() + "/settings.json";
}

QString historyPath() {
    return YuePaths::libraryDir() + "/history.json";
}

void writeAtomic(const QString &path, const QByteArray &bytes) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    const QString temporary = path + ".tmp";
    QFile file(temporary);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return;
    file.write(bytes);
    file.close();
    QFile::remove(path);
    QFile::rename(temporary, path);
}

QJsonObject readSettings() {
    QFile file(settingsPath());
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QJsonDocument::fromJson(file.readAll()).object();
}

void writeSettings(QJsonObject object) {
    writeAtomic(settingsPath(), QJsonDocument(object).toJson(QJsonDocument::Compact));
}

QJsonArray readHistory() {
    QFile file(historyPath());
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QJsonDocument::fromJson(file.readAll()).object().value("items").toArray();
}

void writeHistory(const QJsonArray &items) {
    QJsonObject object;
    object.insert("items", items);
    writeAtomic(historyPath(), QJsonDocument(object).toJson(QJsonDocument::Compact));
}

YueClip clipFrom(const QJsonObject &object) {
    YueClip clip;
    clip.text = object.value("text").toString();
    clip.audio = object.value("audio").toString();
    clip.bytes = object.value("bytes").toInteger();
    clip.ms = object.value("ms").toInteger();
    return clip;
}

qint64 limitBytes() {
    return static_cast<qint64>(YueLibrary::cacheLimitMb()) * 1024 * 1024;
}

} // namespace

bool YueLibrary::hotkeyAllowed(int code) {
    if (code == 64 || code == 37 || code == 105 || code == 66)
        return true;
    if (code >= 67 && code <= 76)
        return true;
    return code == 95 || code == 96;
}

int YueLibrary::hotkeyFromQt(int qtKey) {
    if (qtKey >= 0x01000030 && qtKey <= 0x01000039)
        return 67 + (qtKey - 0x01000030);
    if (qtKey == 0x0100003a)
        return 95;
    if (qtKey == 0x0100003b)
        return 96;
    return 0;
}

QString YueLibrary::hotkeyName(int code) {
    if (code < 0)
        code = hotkey();
    switch (code) {
    case 64:
        return QStringLiteral("Left Alt");
    case 37:
        return QStringLiteral("Left Ctrl");
    case 105:
        return QStringLiteral("Right Ctrl");
    case 66:
        return QStringLiteral("Caps Lock");
    case 95:
        return QStringLiteral("F11");
    case 96:
        return QStringLiteral("F12");
    default:
        break;
    }
    if (code >= 67 && code <= 76)
        return QStringLiteral("F%1").arg(code - 66);
    return QStringLiteral("Left Alt");
}

QString YueLibrary::iconStyle() {
    const QString style = readSettings().value("iconStyle").toString();
    if (style == QLatin1String("white") || style == QLatin1String("black") || style == QLatin1String("auto"))
        return style;
    return QStringLiteral("auto");
}

bool YueLibrary::setIconStyle(const QString &style) {
    if (style != QLatin1String("white") && style != QLatin1String("black") && style != QLatin1String("auto"))
        return false;
    QJsonObject object = readSettings();
    object.insert("iconStyle", style);
    writeSettings(object);
    return true;
}

int YueLibrary::hotkey() {
    const int fromSettings = readSettings().value("hotkey").toInt();
    if (hotkeyAllowed(fromSettings))
        return fromSettings;
    QFile file(hotkeyPath());
    if (file.open(QIODevice::ReadOnly)) {
        const int fromFile = file.readAll().trimmed().toInt();
        if (hotkeyAllowed(fromFile))
            return fromFile;
    }
    return 64;
}

bool YueLibrary::setHotkey(int code) {
    if (!hotkeyAllowed(code))
        return false;
    QJsonObject object = readSettings();
    object.insert("hotkey", code);
    writeSettings(object);
    syncHotkeyFile();
    return true;
}

void YueLibrary::syncHotkeyFile() {
    writeAtomic(hotkeyPath(), QByteArray::number(hotkey()) + '\n');
}

int YueLibrary::cacheLimitMb() {
    const int value = readSettings().value("cacheLimitMb").toInt(100);
    if (value < 20)
        return 100;
    return qMin(value, 2000);
}

void YueLibrary::setCacheLimitMb(int mb) {
    mb = qBound(20, mb, 2000);
    QJsonObject object = readSettings();
    object.insert("cacheLimitMb", mb);
    writeSettings(object);
    pruneTo(static_cast<qint64>(mb) * 1024 * 1024);
}

qint64 YueLibrary::cacheBytes() {
    qint64 total = 0;
    const auto files = QDir(YuePaths::cacheDir()).entryInfoList(QStringList{QStringLiteral("*.wav")}, QDir::Files);
    for (const auto &file : files)
        total += file.size();
    return total;
}

void YueLibrary::pruneTo(qint64 bytes) {
    if (bytes < 0)
        bytes = 0;
    auto files = QDir(YuePaths::cacheDir()).entryInfoList(QStringList{QStringLiteral("*.wav")}, QDir::Files);
    std::sort(files.begin(), files.end(), [](const QFileInfo &left, const QFileInfo &right) {
        if (left.lastModified() != right.lastModified())
            return left.lastModified() < right.lastModified();
        return left.fileName() < right.fileName();
    });
    qint64 total = 0;
    for (const auto &file : files)
        total += file.size();
    while (total > bytes && !files.isEmpty()) {
        const QFileInfo oldest = files.takeFirst();
        total -= oldest.size();
        QFile::remove(oldest.absoluteFilePath());
    }
}

void YueLibrary::clearAudio() {
    const auto files = QDir(YuePaths::cacheDir()).entryInfoList(QStringList{QStringLiteral("*.wav")}, QDir::Files);
    for (const auto &file : files)
        QFile::remove(file.absoluteFilePath());
    QJsonArray cleared;
    for (const auto &value : readHistory()) {
        QJsonObject object = value.toObject();
        object.insert("audio", QString());
        object.insert("bytes", 0);
        cleared.append(object);
    }
    writeHistory(cleared);
}

QVector<YueClip> YueLibrary::recent() {
    QVector<YueClip> clips;
    const QJsonArray items = readHistory();
    for (const auto &value : items) {
        const YueClip clip = clipFrom(value.toObject());
        if (!clip.text.isEmpty())
            clips.append(clip);
        if (clips.size() == 3)
            break;
    }
    return clips;
}

QVariantList YueLibrary::recentVariant() {
    QVariantList list;
    for (const auto &clip : recent()) {
        list.append(QVariantMap{{QStringLiteral("text"), clip.text},
                                {QStringLiteral("ms"), clip.ms},
                                {QStringLiteral("hasAudio"), QFile::exists(clip.audio)}});
    }
    return list;
}

void YueLibrary::remember(const QString &text, const QString &wavPath) {
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty())
        return;
    const qint64 ms = QDateTime::currentMSecsSinceEpoch();
    QString audio;
    qint64 bytes = 0;
    if (QFile::exists(wavPath) && QFileInfo(wavPath).size() > 0) {
        QDir().mkpath(YuePaths::cacheDir());
        // Several transcripts in the same millisecond still need distinct files.
        static int sequence = 0;
        audio = YuePaths::cacheDir() + "/" + QString::number(ms) + "-" + QString::number(++sequence) + ".wav";
        if (QFile::copy(wavPath, audio))
            bytes = QFileInfo(audio).size();
        else
            audio.clear();
    }
    QJsonArray items = readHistory();
    QJsonObject clip;
    clip.insert("text", trimmed);
    clip.insert("audio", audio);
    clip.insert("bytes", bytes);
    clip.insert("ms", ms);
    items.prepend(clip);
    while (items.size() > 3)
        items.removeLast();
    writeHistory(items);
    pruneTo(limitBytes());
}
