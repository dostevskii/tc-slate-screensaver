TARGET = tests
include(../common.pri)
QT += testlib
SOURCES += tests.cpp
DEFINES += SRC_DIR=\\\"$$PWD\\\"
