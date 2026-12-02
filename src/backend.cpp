#include "backend.h"

#include "dictation.h"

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
    if (state == m_state && detail == m_detail && last == m_last)
        return;
    m_state = state;
    m_detail = detail;
    m_last = last;
    emit changed();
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
