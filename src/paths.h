#pragma once

#include <QString>

// Where Yue keeps the model and the momentary recording. An existing Koelony
// download is reused so the weights are not fetched a second time.
class YuePaths {
public:
    static QString stateDir();
    static QString configDir();
    static QString cacheDir();
    static QString libraryDir();
    static QString dataDir();
    static QString model();
    static QString mmproj();
    static QString llamaServer();
    static QString indicator();
    static QString healthUrl();
    static int port();
};
