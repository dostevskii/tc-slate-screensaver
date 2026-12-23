TARGET = tests
include(../common.pri)
QT += testlib
SOURCES += tests.cpp
DEFINES += SRC_DIR=\\\"$$PWD\\\"
win32: QTPLUGIN.platforms = qwindows qoffscreen # 시험 창을 화면에 띄우지 않는다
