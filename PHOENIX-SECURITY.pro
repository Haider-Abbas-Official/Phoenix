QT += core gui widgets network concurrent sql
CONFIG += c++17
TARGET = PHOENIX-SECURITY
RC_FILE = $$PWD/app.rc
INCLUDEPATH += $$PWD $$PWD/include
LIBS += -lshell32 -lcrypt32
QMAKE_CXXFLAGS += -maes -msse4.1
SOURCES += $$PWD/main.cpp $$PWD/mainwindow.cpp $$PWD/scanner.cpp $$PWD/quarantine.cpp \
           $$PWD/HeuristicScanner.cpp $$PWD/MalwareHashComparison.cpp $$PWD/storage.cpp \
           $$PWD/vault.cpp $$PWD/dns.cpp $$PWD/profile.cpp
HEADERS += $$PWD/mainwindow.h $$PWD/scanner.h $$PWD/quarantine.h $$PWD/storage.h \
           $$PWD/vault.h $$PWD/dns.h $$PWD/profile.h
FORMS += $$PWD/mainwindow.ui
RESOURCES += $$PWD/resources.qrc
CONFIG(debug, debug|release): dataOutput = debug
else: dataOutput = release
scanData.files = $$PWD/DataFiles/HashData.sqlite $$PWD/DataFiles/JunkPaths.sqlite
scanData.path = $$OUT_PWD/$$dataOutput/ProgramFiles/DataFiles
COPIES += scanData
SOURCES += $$PWD/PathProvider.cpp
SOURCES += $$PWD/appearance.cpp
HEADERS += $$PWD/appearance.h
LIBS += -ladvapi32
SOURCES += $$PWD/illustrations.cpp
HEADERS += $$PWD/illustrations.h
HEADERS += $$PWD/reference_layout.h
LIBS += -ldwmapi
