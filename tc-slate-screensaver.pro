TARGET = tc-slate-screensaver
include(common.pri)
win32 {
    TARGET_EXT = .scr
    QMAKE_TARGET_PRODUCT = TC SLATE Screensaver
    QMAKE_TARGET_DESCRIPTION = TC SLATE Screensaver
    SOURCES += src/main_windows.cpp
    RESOURCES += clap.wav
    LIBS += -lwinmm
} else {
    SOURCES += src/main_linux.cpp
    LIBS += -lX11
}
