QT += core gui quick quickcontrols2 testlib dbus
CONFIG += c++17 testcase
TARGET = yue_tests
TEMPLATE = app

INCLUDEPATH += ../src

HEADERS += ../src/asrtext.h ../src/backend.h ../src/dictation.h ../src/library.h ../src/paths.h ../src/theme.h ../src/translator.h
SOURCES += yue_tests.cpp ../src/asrtext.cpp ../src/backend.cpp ../src/dictation.cpp ../src/library.cpp ../src/paths.cpp ../src/theme.cpp ../src/translator.cpp
