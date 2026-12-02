#pragma once

#include <QString>

// Push-to-talk. `press` is armed by the key handler, which creates the hold
// file first so a chord can cancel before the recorder exists. `release`
// transcribes and pastes. `press(false)` is the manual form and creates the
// hold file itself.
class YueDictation {
public:
    static int press(bool armedOnly);
    static int cancel();
    static int release(bool paste, QString *transcript);

    static bool modelsPresent();
    static bool serverRunning();
    static bool serverProcessAlive();
    static int serverLaunch();
    static int serverStart(QString *message);
    static int serverStop();
    static QString lastTranscript();
};
