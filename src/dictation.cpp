#include "dictation.h"

#include "asrtext.h"
#include "library.h"
#include "paths.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QLockFile>
#include <QProcess>
#include <QThread>
#include <QtEndian>

#include <signal.h>
#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>

namespace {

QString stateFile(const QString &name) {
    return YuePaths::stateDir() + "/" + name;
}

bool alive(qint64 pid) {
    return pid > 0 && kill(static_cast<pid_t>(pid), 0) == 0;
}

qint64 readPid(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return 0;
    return file.readAll().trimmed().toLongLong();
}

void writeText(const QString &path, const QByteArray &bytes) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        file.write(bytes);
}

class PidGuard {
public:
    explicit PidGuard(const QString &path) : m_path(path) {
        writeText(path, QByteArray::number(static_cast<qlonglong>(getpid())) + "\n");
    }
    ~PidGuard() { QFile::remove(m_path); }
    QString m_path;
};

QByteArray readFile(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return file.readAll();
}

QByteArray run(const QString &program, const QStringList &args, int timeoutMs = 3000, int *code = nullptr) {
    QProcess process;
    process.start(program, args);
    if (!process.waitForFinished(timeoutMs)) {
        process.kill();
        process.waitForFinished(500);
        if (code)
            *code = -1;
        return {};
    }
    if (code)
        *code = process.exitCode();
    return process.readAllStandardOutput();
}

QString activeAddress() {
    const auto json = QJsonDocument::fromJson(run("hyprctl", {"activewindow", "-j"}));
    return json.object().value("address").toString();
}

QString activeClass() {
    const auto json = QJsonDocument::fromJson(run("hyprctl", {"activewindow", "-j"}));
    return json.object().value("class").toString().toLower();
}

bool terminalClass(const QString &name) {
    for (const char *needle : {"ghostty", "kitty", "alacritty", "wezterm", "foot", "warp", "terminal"})
        if (name.contains(QLatin1String(needle)))
            return true;
    return false;
}

void note(const QString &text) {
    QProcess::startDetached("omarchy-notification-send",
                            {"--app-name", "yue", "-u", "low", "-t", "2200", "-r", "918273",
                             QStringLiteral("粵語"), text});
}

bool recorderAlive() {
    return alive(readPid(stateFile("rec.pid")));
}

void waitInflight() {
    const QString path = stateFile("start.pid");
    for (int i = 0; i < 20; ++i) {
        if (QFile::exists(path) || recorderAlive())
            break;
        QThread::msleep(50);
    }
    for (int i = 0; i < 40; ++i) {
        const qint64 pid = readPid(path);
        if (!QFile::exists(path) || (pid > 0 && !alive(pid))) {
            if (pid > 0 && !alive(pid))
                QFile::remove(path);
            break;
        }
        QThread::msleep(50);
    }
}

void killRecorder() {
    const QString path = stateFile("rec.pid");
    const qint64 pid = readPid(path);
    QFile::remove(path);
    if (!alive(pid))
        return;
    kill(static_cast<pid_t>(pid), SIGINT);
    for (int i = 0; i < 12 && alive(pid); ++i)
        QThread::msleep(50);
    if (alive(pid))
        kill(static_cast<pid_t>(pid), SIGTERM);
}

double wavSeconds(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return 0;
    const QByteArray bytes = file.readAll();
    if (bytes.size() < 44 || !bytes.startsWith("RIFF"))
        return 0;
    const auto *data = reinterpret_cast<const uchar *>(bytes.constData());
    const quint32 rate = qFromLittleEndian<quint32>(data + 24);
    const quint16 channels = qFromLittleEndian<quint16>(data + 22);
    if (rate == 0 || channels == 0)
        return 0;
    return double(bytes.size() - 44) / (double(rate) * channels * 2.0);
}

void showIndicator(const QString &mode) {
    QDir().mkpath(YuePaths::stateDir());
    writeText(stateFile("phase"), mode.toUtf8() + "\n");
    if (alive(readPid(stateFile("indicator.pid"))))
        return;
    qint64 pid = 0;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("YUE_STATE", YuePaths::stateDir());
    QProcess process;
    process.setProcessEnvironment(env);
    process.setProgram(YuePaths::indicator());
    process.setWorkingDirectory(YuePaths::stateDir());
    process.setStandardOutputFile(stateFile("indicator.log"), QIODevice::Append);
    process.setStandardErrorFile(stateFile("indicator.log"), QIODevice::Append);
    if (process.startDetached(&pid))
        writeText(stateFile("indicator.pid"), QByteArray::number(static_cast<qlonglong>(pid)) + "\n");
}

void hideIndicator() {
    QFile::remove(stateFile("phase"));
    const qint64 pid = readPid(stateFile("indicator.pid"));
    QFile::remove(stateFile("indicator.pid"));
    if (alive(pid))
        kill(static_cast<pid_t>(pid), SIGTERM);
}

class HoldLock {
public:
    HoldLock() : m_file(stateFile("ptt.lock")) {
        QDir().mkpath(YuePaths::stateDir());
        m_file.setStaleLockTime(10000);
        m_ok = m_file.tryLock(8000);
    }
    bool ok() const { return m_ok; }

private:
    QLockFile m_file;
    bool m_ok = false;
};

void pasteText(const QString &text) {
    const QString address = QString::fromUtf8(readFile(stateFile("focus"))).trimmed();
    if (!address.isEmpty())
        run("hyprctl", {"dispatch", "focuswindow", "address:" + address});

    const QString saved = stateFile("clip.txt");
    bool had = run("wl-paste", {"-l"}).contains("text/plain");
    if (had) {
        QProcess dump;
        dump.setStandardOutputFile(saved);
        dump.start("wl-paste", {"-n"});
        dump.waitForFinished(1000);
    }

    QProcess copy;
    copy.start("wl-copy", {"--type", "text/plain"});
    copy.write(text.toUtf8());
    copy.closeWriteChannel();
    copy.waitForFinished(1000);
    QThread::msleep(80);

    const bool terminal = terminalClass(activeClass());
    QStringList keys = terminal ? QStringList{"-M", "ctrl", "-M", "shift", "-P", "v", "-p", "v", "-m", "shift", "-m", "ctrl"}
                                : QStringList{"-M", "ctrl", "-P", "v", "-p", "v", "-m", "ctrl"};
    QProcess::startDetached("wtype", keys);
    if (had)
        QProcess::startDetached("/bin/sh", {"-c", "sleep 0.7; wl-copy < \"$1\"", "sh", saved});
}

QString transcribeFile(const QString &wav, QString *error) {
    const QByteArray audio = readFile(wav);
    if (audio.isEmpty()) {
        if (error)
            *error = QStringLiteral("empty audio");
        return {};
    }
    QJsonObject clip;
    clip.insert(QStringLiteral("data"), QString::fromLatin1(audio.toBase64()));
    clip.insert(QStringLiteral("format"), QStringLiteral("wav"));
    QJsonObject part;
    part.insert(QStringLiteral("type"), QStringLiteral("input_audio"));
    part.insert(QStringLiteral("input_audio"), clip);
    QJsonObject message;
    message.insert(QStringLiteral("role"), QStringLiteral("user"));
    message.insert(QStringLiteral("content"), QJsonArray{part});
    QJsonObject body;
    body.insert(QStringLiteral("messages"), QJsonArray{message});
    body.insert(QStringLiteral("temperature"), 0);
    body.insert(QStringLiteral("max_tokens"), 512);
    const QString bodyPath = stateFile("request.json");
    writeText(bodyPath, QJsonDocument(body).toJson(QJsonDocument::Compact));
    const QString url = QStringLiteral("http://127.0.0.1:%1/v1/chat/completions").arg(YuePaths::port());
    int code = -1;
    const QByteArray reply = run("curl", {"-sf", "--max-time", "300", url, "-H", "Content-Type: application/json",
                                          "--data-binary", "@" + bodyPath},
                                 300000, &code);
    if (code != 0) {
        if (error)
            *error = QStringLiteral("transcription failed");
        return {};
    }
    const auto content = QJsonDocument::fromJson(reply).object().value("choices").toArray().at(0).toObject()
                             .value("message").toObject().value("content").toString();
    return YueText::parseAsr(content);
}

} // namespace

bool YueDictation::modelsPresent() {
    return QFile::exists(YuePaths::model()) && QFile::exists(YuePaths::mmproj()) && QFile::exists(YuePaths::llamaServer());
}

bool YueDictation::serverProcessAlive() {
    return alive(readPid(YuePaths::dataDir() + "/llama-server.pid"));
}

bool YueDictation::serverRunning() {
    if (!alive(readPid(YuePaths::dataDir() + "/llama-server.pid")))
        return false;
    int code = -1;
    run("curl", {"-sf", "--max-time", "1", YuePaths::healthUrl()}, 2000, &code);
    return code == 0;
}

int YueDictation::serverLaunch() {
    // A live pid is either serving or still loading. Starting another copy
    // would fight it for the GPU.
    if (alive(readPid(YuePaths::dataDir() + "/llama-server.pid")))
        return 0;
    if (!modelsPresent())
        return 1;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    const QString lib = YuePaths::dataDir() + "/llama.cpp";
    const QString existing = env.value("LD_LIBRARY_PATH");
    env.insert("LD_LIBRARY_PATH", existing.isEmpty() ? lib : lib + ":" + existing);
    QProcess process;
    process.setProcessEnvironment(env);
    process.setProgram(YuePaths::llamaServer());
    process.setArguments({"-m", YuePaths::model(), "--mmproj", YuePaths::mmproj(), "--host", "127.0.0.1",
                          "--port", QString::number(YuePaths::port()), "-c", "4096", "-np", "1", "-ngl", "99"});
    process.setStandardOutputFile(YuePaths::dataDir() + "/llama-server.log", QIODevice::Append);
    process.setStandardErrorFile(YuePaths::dataDir() + "/llama-server.log", QIODevice::Append);
    qint64 pid = 0;
    if (!process.startDetached(&pid))
        return 1;
    writeText(YuePaths::dataDir() + "/llama-server.pid", QByteArray::number(static_cast<qlonglong>(pid)) + "\n");
    return 0;
}

int YueDictation::serverStart(QString *message) {
    if (serverLaunch() != 0) {
        if (message)
            *message = QStringLiteral("Model files are missing.");
        return 1;
    }
    for (int i = 0; i < 120; ++i) {
        if (serverRunning()) {
            if (message)
                *message = QStringLiteral("ready");
            return 0;
        }
        if (!alive(readPid(YuePaths::dataDir() + "/llama-server.pid"))) {
            if (message)
                *message = QStringLiteral("The model stopped while loading.");
            return 1;
        }
        QThread::sleep(1);
    }
    if (message)
        *message = QStringLiteral("The model is still loading.");
    return 1;
}

int YueDictation::serverStop() {
    const QString path = YuePaths::dataDir() + "/llama-server.pid";
    const qint64 pid = readPid(path);
    QFile::remove(path);
    if (alive(pid))
        kill(static_cast<pid_t>(pid), SIGTERM);
    return 0;
}

QString YueDictation::lastTranscript() {
    return QString::fromUtf8(readFile(stateFile("last.txt"))).trimmed();
}

int YueDictation::press(bool armedOnly) {
    PidGuard guard(stateFile("start.pid"));
    HoldLock lock;
    if (!lock.ok())
        return 1;
    const QString hold = stateFile("hold");
    if (!QFile::exists(hold)) {
        if (armedOnly)
            return 0;
        writeText(hold, "1\n");
    }
    if (recorderAlive())
        return 0;
    QFile::remove(stateFile("rec.wav"));
    writeText(stateFile("focus"), activeAddress().toUtf8());
    qint64 pid = 0;
    QProcess recorder;
    recorder.setProgram("pw-record");
    recorder.setArguments({"--rate", "16000", "--channels", "1", "--format", "s16", stateFile("rec.wav")});
    recorder.setStandardOutputFile(stateFile("ptt.log"), QIODevice::Append);
    recorder.setStandardErrorFile(stateFile("ptt.log"), QIODevice::Append);
    if (!recorder.startDetached(&pid))
        return 1;
    writeText(stateFile("rec.pid"), QByteArray::number(static_cast<qlonglong>(pid)) + "\n");
    if (!QFile::exists(hold)) {
        killRecorder();
        QFile::remove(stateFile("rec.wav"));
        return 0;
    }
    showIndicator(QStringLiteral("recording"));
    return 0;
}

int YueDictation::cancel() {
    waitInflight();
    HoldLock lock;
    if (!lock.ok())
        return 1;
    QFile::remove(stateFile("hold"));
    killRecorder();
    QFile::remove(stateFile("rec.wav"));
    hideIndicator();
    return 0;
}

int YueDictation::release(bool paste, QString *transcript) {
    waitInflight();
    HoldLock lock;
    if (!lock.ok())
        return 1;
    QFile::remove(stateFile("hold"));
    killRecorder();
    const QString wav = stateFile("rec.wav");
    if (!QFile::exists(wav) || QFileInfo(wav).size() == 0) {
        hideIndicator();
        note(QStringLiteral("冇錄到聲"));
        return 0;
    }
    if (!YueText::longEnough(wavSeconds(wav))) {
        hideIndicator();
        note(QStringLiteral("太短，取消"));
        return 0;
    }
    showIndicator(QStringLiteral("transcribing"));
    QString message;
    if (serverStart(&message) != 0) {
        hideIndicator();
        note(message);
        return 1;
    }
    QString error;
    const QString text = transcribeFile(wav, &error);
    hideIndicator();
    if (text.isEmpty()) {
        note(QStringLiteral("聽唔到字"));
        return 0;
    }
    writeText(stateFile("last.txt"), text.toUtf8());
    YueLibrary::remember(text, wav);
    if (transcript)
        *transcript = text;
    if (!paste) {
        fprintf(stdout, "%s\n", text.toUtf8().constData());
        return 0;
    }
    pasteText(text);
    note(text);
    return 0;
}
