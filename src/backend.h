#pragma once

#include <QObject>
#include <QTimer>
#include <QVariant>

// The window's view of the model: missing, stopped, loading, or running.
class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString modelState READ modelState NOTIFY changed)
    Q_PROPERTY(QString detail READ detail NOTIFY changed)
    Q_PROPERTY(QString lastTranscript READ lastTranscript NOTIFY changed)
    Q_PROPERTY(QVariantList history READ history NOTIFY changed)
    Q_PROPERTY(int hotkeyCode READ hotkeyCode NOTIFY changed)
    Q_PROPERTY(QString hotkeyName READ hotkeyName NOTIFY changed)
    Q_PROPERTY(QString cacheDir READ cacheDir NOTIFY changed)
    Q_PROPERTY(double cacheUsedMb READ cacheUsedMb NOTIFY changed)
    Q_PROPERTY(int cacheLimitMb READ cacheLimitMb NOTIFY changed)
    Q_PROPERTY(bool stayResident READ stayResident NOTIFY changed)
    Q_PROPERTY(QString iconStyle READ iconStyle NOTIFY changed)
    Q_PROPERTY(bool iconWhite READ iconWhite NOTIFY changed)

public:
    explicit Backend(QObject *parent = nullptr);

    QString modelState() const { return m_state; }
    QString detail() const { return m_detail; }
    QString lastTranscript() const { return m_last; }
    QVariantList history() const { return m_history; }
    int hotkeyCode() const { return m_hotkey; }
    QString hotkeyName() const { return m_hotkeyName; }
    QString cacheDir() const { return m_cacheDir; }
    double cacheUsedMb() const { return m_cacheUsedMb; }
    int cacheLimitMb() const { return m_cacheLimitMb; }
    bool stayResident() const { return m_stayResident; }
    QString iconStyle() const { return m_iconStyle; }
    bool iconWhite() const { return m_iconWhite; }

    void setDarkDesktop(bool dark);

    Q_INVOKABLE void primaryAction();
    Q_INVOKABLE void refresh();
    Q_INVOKABLE bool setHotkey(int code);
    Q_INVOKABLE int hotkeyFromQt(int qtKey);
    Q_INVOKABLE void setCacheLimitMb(int mb);
    Q_INVOKABLE void copyHistory(int index);
    Q_INVOKABLE void clearRecordings();
    Q_INVOKABLE void requestQuit();
    Q_INVOKABLE bool setIconStyle(const QString &style);

signals:
    void changed();
    void quit();

private:
    QString m_state = QStringLiteral("stopped");
    QString m_detail;
    QString m_last;
    QVariantList m_history;
    int m_hotkey = 64;
    QString m_hotkeyName;
    QString m_cacheDir;
    double m_cacheUsedMb = 0;
    int m_cacheLimitMb = 100;
    bool m_stayResident = true;
    bool m_darkDesktop = true;
    QString m_iconStyle = QStringLiteral("auto");
    bool m_iconWhite = true;
    QTimer m_timer;
};
