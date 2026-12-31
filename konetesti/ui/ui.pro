QT = core gui network quick
CONFIG += console
TARGET = uitesti
INCLUDEPATH += ../../sovellus/src
HEADERS += ../../sovellus/src/apu.h ../../sovellus/src/kuuntelija.h
SOURCES += main.cpp ../../sovellus/src/apu.cpp ../../sovellus/src/kuuntelija.cpp
DEFINES += E7DON_KONETESTI
RESOURCES += ../../sovellus/emojit.qrc
