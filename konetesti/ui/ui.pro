QT = core gui network quick
CONFIG += console
TARGET = uitesti
INCLUDEPATH += ../../sovellus/src
HEADERS += ../../sovellus/src/apu.h ../../sovellus/src/kuuntelija.h ../../sovellus/src/kuvahaku.h ../../sovellus/src/tlshaku.h ../../sovellus/src/kuvavalitsin.h
SOURCES += main.cpp ../../sovellus/src/apu.cpp ../../sovellus/src/kuuntelija.cpp ../../sovellus/src/kuvahaku.cpp ../../sovellus/src/tlshaku.cpp ../../sovellus/src/kuvavalitsin.cpp
DEFINES += E7DON_KONETESTI
RESOURCES += ../../sovellus/emojit.qrc
include(../../sovellus/mbedtls/mbedtls.pri)
include(../../sovellus/webp/webp.pri)
