#include "paths.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
namespace {

QString home() {
    const QString fromEnv = qEnvironmentVariable("HOME");
    return fromEnv.isEmpty() ? QDir::homePath() : fromEnv;
}

QString xdg(const char *env, const QString &fallback) {
    const QString value = qEnvironmentVariable(env);
    return value.isEmpty() ? home() + fallback : value;
}

const QString kModelName = QStringLiteral("Qwen3-ASR-1.7B-Cantonese-HK.Q4_K_M.gguf");

}

QString YuePaths::stateDir() {
    const QString override = qEnvironmentVariable("YUE_STATE");
    if (!override.isEmpty())
        return override;
    // The hold-to-talk listener writes its hold file in the Koelony state
    // directory. Follow that file when it is the one the key is using.
    const QString legacy = xdg("XDG_STATE_HOME", "/.local/state") + "/koelony";
    if (QFile::exists(legacy + "/hold") || QFile::exists(legacy + "/ptt.lock"))
        return legacy;
    return xdg("XDG_STATE_HOME", "/.local/state") + "/yue";
}

QString YuePaths::configDir() {
    const QString override = qEnvironmentVariable("YUE_CONFIG");
    if (!override.isEmpty())
        return override;
    return xdg("XDG_CONFIG_HOME", "/.config") + "/yue";
}

QString YuePaths::cacheDir() {
    const QString override = qEnvironmentVariable("YUE_CACHE");
    if (!override.isEmpty())
        return override;
    return xdg("XDG_CACHE_HOME", "/.cache") + "/yue/clips";
}

QString YuePaths::libraryDir() {
    const QString override = qEnvironmentVariable("YUE_LIBRARY");
    if (!override.isEmpty())
        return override;
    return xdg("XDG_STATE_HOME", "/.local/state") + "/yue";
}

QString YuePaths::dataDir() {
    const QString override = qEnvironmentVariable("YUE_ROOT");
    if (!override.isEmpty())
        return override;
    const QString koelony = qEnvironmentVariable("KOELONY_ROOT");
    if (!koelony.isEmpty())
        return koelony;
    const QString legacy = xdg("XDG_DATA_HOME", "/.local/share") + "/koelony";
    if (QFile::exists(legacy + "/models/" + kModelName))
        return legacy;
    return xdg("XDG_DATA_HOME", "/.local/share") + "/yue";
}

QString YuePaths::model() {
    return dataDir() + "/models/" + kModelName;
}

QString YuePaths::mmproj() {
    return dataDir() + "/models/Qwen3-ASR-1.7B-Cantonese-HK.mmproj-Q8_0.gguf";
}

QString YuePaths::llamaServer() {
    return dataDir() + "/llama.cpp/llama-server";
}

QString YuePaths::indicator() {
    const QString override = qEnvironmentVariable("YUE_INDICATOR");
    if (!override.isEmpty())
        return override;
    const QString appDir = QCoreApplication::applicationDirPath();
    const QStringList candidates{appDir + "/../share/indicator", appDir + "/../lib/yue/indicator",
                                 "/usr/lib/yue/indicator", home() + "/.local/lib/yue/indicator"};
    for (const auto &candidate : candidates)
        if (QFile::exists(candidate))
            return QFileInfo(candidate).absoluteFilePath();
    return QFileInfo(candidates.constFirst()).absoluteFilePath();
}

int YuePaths::port() {
    bool ok = false;
    const int fromEnv = qEnvironmentVariable("YUE_PORT", qEnvironmentVariable("KOELONY_PORT")).toInt(&ok);
    return ok && fromEnv > 0 ? fromEnv : 8180;
}

QString YuePaths::healthUrl() {
    return QStringLiteral("http://127.0.0.1:%1/health").arg(port());
}
