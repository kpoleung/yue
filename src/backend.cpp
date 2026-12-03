#include "backend.h"

#include "dictation.h"
#include "library.h"
#include "paths.h"

#include <QProcess>
#include <QtGlobal>

Backend::Backend(QObject *parent) : QObject(parent) {
    connect(&m_timer, &QTimer::timeout, this, &Backend::refresh);
    m_timer.start(1000);
    refresh();
}

void Backend::refresh() {
    const QString last = YueDictation::lastTranscript();
    QString state = QStringLiteral("stopped");
    QString detail;
    if (!YueDictation::modelsPresent()) {
        state = QStringLiteral("missing");
        detail = QStringLiteral("Model files are missing.");
    } else if (YueDictation::serverRunning()) {
        state = QStringLiteral("running");
    } else if (m_state == QStringLiteral("loading") && YueDictation::serverProcessAlive()) {
        state = QStringLiteral("loading");
    }
    const QVariantList history = YueLibrary::recentVariant();
    const int hotkey = YueLibrary::hotkey();
    const QString hotkeyName = YueLibrary::hotkeyName(hotkey);
    const QString cacheDir = YuePaths::cacheDir();
    const double used = static_cast<double>(YueLibrary::cacheBytes()) / (1024.0 * 1024.0);
    const int limit = YueLibrary::cacheLimitMb();
    const QString iconStyle = YueLibrary::iconStyle();
    const bool iconWhite = iconStyle == QLatin1String("white") || (iconStyle == QLatin1String("auto") && m_darkDesktop);
    if (state == m_state && detail == m_detail && last == m_last && history == m_history && hotkey == m_hotkey
        && cacheDir == m_cacheDir && qAbs(used - m_cacheUsedMb) < 0.05 && limit == m_cacheLimitMb
        && iconStyle == m_iconStyle && iconWhite == m_iconWhite)
        return;
    m_state = state;
    m_detail = detail;
    m_last = last;
    m_history = history;
    m_hotkey = hotkey;
    m_hotkeyName = hotkeyName;
    m_cacheDir = cacheDir;
    m_cacheUsedMb = used;
    m_cacheLimitMb = limit;
    m_iconStyle = iconStyle;
    m_iconWhite = iconWhite;
    emit changed();
}

void Backend::setDarkDesktop(bool dark) {
    if (m_darkDesktop == dark)
        return;
    m_darkDesktop = dark;
    refresh();
}

bool Backend::setIconStyle(const QString &style) {
    if (!YueLibrary::setIconStyle(style))
        return false;
    refresh();
    return true;
}

void Backend::primaryAction() {
    if (!YueDictation::modelsPresent()) {
        m_state = QStringLiteral("missing");
        m_detail = QStringLiteral("Model files are missing.");
        emit changed();
        return;
    }
    if (YueDictation::serverRunning() || m_state == QStringLiteral("loading")) {
        YueDictation::serverStop();
        m_state = QStringLiteral("stopped");
        m_detail.clear();
        emit changed();
        return;
    }
    if (YueDictation::serverLaunch() != 0) {
        m_detail = QStringLiteral("The model did not start.");
        emit changed();
        return;
    }
    m_state = QStringLiteral("loading");
    m_detail.clear();
    emit changed();
}

bool Backend::setHotkey(int code) {
    if (!YueLibrary::setHotkey(code))
        return false;
    refresh();
    return true;
}

int Backend::hotkeyFromQt(int qtKey) {
    return YueLibrary::hotkeyFromQt(qtKey);
}

void Backend::setCacheLimitMb(int mb) {
    YueLibrary::setCacheLimitMb(mb);
    refresh();
}

void Backend::copyHistory(int index) {
    const auto clips = YueLibrary::recent();
    if (index < 0 || index >= clips.size())
        return;
    QProcess copy;
    copy.start(QStringLiteral("wl-copy"), {});
    if (!copy.waitForStarted(1000))
        return;
    copy.write(clips.at(index).text.toUtf8());
    copy.closeWriteChannel();
    copy.waitForFinished(1000);
}

void Backend::clearRecordings() {
    YueLibrary::clearAudio();
    refresh();
}

void Backend::requestQuit() {
    m_stayResident = false;
    emit changed();
    emit quit();
}
