VERSION = 1.0.0
DEFINES += APP_VERSION=\\\"$$VERSION\\\"
CONFIG += c++17 warn_on
QT += widgets svg network
INCLUDEPATH += $$PWD/src
SOURCES += $$PWD/src/timecode.cpp $$PWD/src/suntheme.cpp $$PWD/src/options.cpp $$PWD/src/slate.cpp $$PWD/src/settingsdialog.cpp
HEADERS += $$PWD/src/timecode.h $$PWD/src/suntheme.h $$PWD/src/options.h $$PWD/src/slate.h $$PWD/src/settingsdialog.h
RESOURCES += $$PWD/resources.qrc
