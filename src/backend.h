#pragma once

#include <QObject>
#include <QTimer>

// The window's view of the model: missing, stopped, loading, or running.
class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString modelState READ modelState NOTIFY changed)
    Q_PROPERTY(QString detail READ detail NOTIFY changed)
    Q_PROPERTY(QString lastTranscript READ lastTranscript NOTIFY changed)

public:
    explicit Backend(QObject *parent = nullptr);

    QString modelState() const { return m_state; }
    QString detail() const { return m_detail; }
    QString lastTranscript() const { return m_last; }

    Q_INVOKABLE void primaryAction();
    Q_INVOKABLE void refresh();

signals:
    void changed();

private:
    QString m_state = QStringLiteral("stopped");
    QString m_detail;
    QString m_last;
    QTimer m_timer;
};
