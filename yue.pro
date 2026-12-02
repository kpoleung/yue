QT += core gui qml quick quickcontrols2 dbus

CONFIG += c++17 release
TARGET = yue
TEMPLATE = app

HEADERS += \
    src/asrtext.h \
    src/backend.h \
    src/dictation.h \
    src/paths.h \
    src/theme.h \
    src/translator.h

SOURCES += \
    src/main.cpp \
    src/asrtext.cpp \
    src/backend.cpp \
    src/dictation.cpp \
    src/paths.cpp \
    src/theme.cpp \
    src/translator.cpp

RESOURCES += src/resources.qrc
