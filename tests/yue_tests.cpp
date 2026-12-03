#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include "asrtext.h"
#include "backend.h"
#include "dictation.h"
#include "library.h"
#include "theme.h"
#include "translator.h"

class YueTests : public QObject {
    Q_OBJECT

private slots:
    void asrTextFollowsTheTag()
    {
        QCOMPARE(YueText::parseAsr("language Cantonese<asr_text>係呀"), QString("係呀"));
        QCOMPARE(YueText::parseAsr("  plain  "), QString("plain"));
        QVERIFY(YueText::longEnough(0.4));
        QVERIFY(!YueText::longEnough(0.39));
    }

    void armedPressWithoutHoldDoesNotRecord()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        qputenv("YUE_STATE", dir.path().toUtf8());
        QCOMPARE(YueDictation::press(true), 0);
        QVERIFY(!QFile::exists(dir.path() + "/rec.pid"));
    }

    void missingModelDoesNotStart()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        qputenv("YUE_ROOT", dir.path().toUtf8());
        Backend backend;
        backend.primaryAction();
        QCOMPARE(backend.modelState(), QString("missing"));
    }

    void historyKeepsThreeAndPrunesAudio()
    {
        QTemporaryDir config;
        QTemporaryDir cache;
        QTemporaryDir library;
        QVERIFY(config.isValid());
        QVERIFY(cache.isValid());
        QVERIFY(library.isValid());
        qputenv("YUE_CONFIG", config.path().toUtf8());
        qputenv("YUE_CACHE", cache.path().toUtf8());
        qputenv("YUE_LIBRARY", library.path().toUtf8());

        const QString wav = library.path() + "/src.wav";
        QFile source(wav);
        QVERIFY(source.open(QIODevice::WriteOnly));
        QCOMPARE(source.write(QByteArray(1000, 'a')), 1000);
        source.close();

        YueLibrary::remember("one", wav);
        YueLibrary::remember("two", wav);
        YueLibrary::remember("three", wav);
        YueLibrary::remember("four", wav);
        const auto clips = YueLibrary::recent();
        QCOMPARE(clips.size(), 3);
        QCOMPARE(clips.at(0).text, QString("four"));
        QCOMPARE(clips.at(2).text, QString("two"));

        YueLibrary::pruneTo(1500);
        QVERIFY(YueLibrary::cacheBytes() <= 1500);
        QVERIFY(QFile::exists(YueLibrary::recent().at(0).audio));

        YueLibrary::clearAudio();
        QCOMPARE(YueLibrary::cacheBytes(), static_cast<qint64>(0));
        QCOMPARE(YueLibrary::recent().at(0).text, QString("four"));
        QVERIFY(YueLibrary::recent().at(0).audio.isEmpty());

        QVERIFY(!YueLibrary::setHotkey(108));
        QVERIFY(!YueLibrary::setHotkey(50));
        QCOMPARE(YueLibrary::hotkey(), 64);
        QVERIFY(YueLibrary::setHotkey(105));
        QCOMPARE(YueLibrary::hotkey(), 105);
        QCOMPARE(YueLibrary::hotkeyName(), QString("Right Ctrl"));
        QCOMPARE(YueLibrary::hotkeyFromQt(0x01000030), 67);
        QCOMPARE(YueLibrary::hotkeyFromQt(0x0100003b), 96);
        QFile hotkey(config.path() + "/hotkey");
        QVERIFY(hotkey.open(QIODevice::ReadOnly));
        QCOMPARE(hotkey.readAll().trimmed(), QByteArray("105"));
        QVERIFY(!YueLibrary::setIconStyle("red"));
        QCOMPARE(YueLibrary::iconStyle(), QString("auto"));
        QVERIFY(YueLibrary::setIconStyle("black"));
        QCOMPARE(YueLibrary::iconStyle(), QString("black"));

        qunsetenv("YUE_CONFIG");
        qunsetenv("YUE_CACHE");
        qunsetenv("YUE_LIBRARY");
    }

    void themeFallsBack()
    {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#FFD60A"));
        QCOMPARE(theme.accentForeground(), QString("black"));
        QVERIFY(theme.dark());
    }

    void themeReadsAccent()
    {
        QTemporaryDir dir;
        QDir(dir.path()).mkpath("theme");
        QFile colors(dir.path() + "/theme/colors.toml");
        QVERIFY(colors.open(QIODevice::WriteOnly));
        colors.write("accent = \"#112233\"\n");
        colors.close();

        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#112233"));
        QCOMPARE(theme.accentForeground(), QString("white"));
        QVERIFY(theme.dark());

        QVERIFY(colors.open(QIODevice::WriteOnly | QIODevice::Append));
        colors.write("mode = \"light\"\n");
        colors.close();
        Theme light(dir.path());
        QVERIFY(!light.dark());
    }

    void themeFollowsHyprlandRounding()
    {
        QTemporaryDir dir;
        const QString response = dir.filePath("response.json"), command = dir.filePath("hyprctl");
        auto write = [](const QString &path, const QByteArray &data) {
            QFile file(path);
            return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
        };
        QVERIFY(write(command, "#!/bin/sh\ncat '" + response.toUtf8() + "'\n"));
        QVERIFY(QFile::setPermissions(command, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        QVERIFY(write(response, "{\"int\":0}"));

        Theme theme(dir.path(), nullptr, command);
        QCOMPARE(theme.radius(), 0);
        QVERIFY(write(response, "{\"int\":6}"));
        QTRY_COMPARE(theme.radius(), 6);
    }

    void translatorFallsBackToEnglish()
    {
        QTemporaryDir dir;
        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("en"));
        QVERIFY(translator.translate("Main", "Save").isNull());
    }

    void translatorFollowsTheLanguageFile()
    {
        QTemporaryDir dir;
        write(dir.path() + "/language", "pt-BR\n");
        write(dir.path() + "/pt.json", R"({"Save": "Guardar", "Open": "Abrir"})");
        write(dir.path() + "/pt-BR.json", R"({"Save": "Salvar"})");

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("pt-BR"));
        QCOMPARE(translator.translate("Main", "Save"), QString("Salvar"));
        QCOMPARE(translator.translate("Main", "Open"), QString("Abrir"));
        QVERIFY(translator.translate("Main", "Quit").isNull());
    }

    void translatorPicksPluralForms()
    {
        QTemporaryDir dir;
        write(dir.path() + "/language", "ru\n");
        write(dir.path() + "/en.json", R"({"%n clips": {"one": "%n clip", "other": "%n clips"}})");
        write(dir.path() + "/ru.json", R"({"%n clips": {"one": "%n клип", "few": "%n клипа", "many": "%n клипов", "other": "%n клипа"}})");

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 21), QString("%n клип"));
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 22), QString("%n клипа"));
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 25), QString("%n клипов"));
        QCOMPARE(Translator::pluralCategory("ar", 11), QString("many"));
        QCOMPARE(Translator::pluralCategory("ja", 1), QString("other"));
    }

private:
    static void write(const QString &path, const QByteArray &contents)
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(contents);
    }
};

QTEST_MAIN(YueTests)
#include "yue_tests.moc"
