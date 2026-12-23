VERSION = 1.1.0
DEFINES += APP_VERSION=\\\"$$VERSION\\\"
CONFIG += c++17 warn_on
QT += widgets svg network
INCLUDEPATH += $$PWD/src
SOURCES += $$PWD/src/timecode.cpp $$PWD/src/suntheme.cpp $$PWD/src/options.cpp $$PWD/src/slate.cpp $$PWD/src/settingsdialog.cpp
HEADERS += $$PWD/src/timecode.h $$PWD/src/suntheme.h $$PWD/src/options.h $$PWD/src/slate.h $$PWD/src/settingsdialog.h
RESOURCES += $$PWD/resources.qrc
win32 {
    # Qt와 실행 라이브러리를 모두 포함한 파일 하나로 만든다. 쓰지 않는 플러그인은 뺀다
    CONFIG += static
    QMAKE_LFLAGS += -static
    QTPLUGIN.imageformats = -
    QTPLUGIN.iconengines = -
    QTPLUGIN.tls = qschannelbackend
    # MSYS2의 정적 Qt가 빠뜨린 간접 라이브러리
    QMAKE_LIBS += -lgraphite2 -lbz2 -lrpcrt4
}
