include(../PHOENIX-SECURITY.pro)
TARGET = phoenix-ui-test
QT += testlib
CONFIG += testcase console
SOURCES -= $$PWD/../main.cpp
SOURCES -= $$clean_path($$PWD/../main.cpp)
SOURCES += $$PWD/interface.cpp
