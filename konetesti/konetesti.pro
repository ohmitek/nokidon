QT = core gui network
CONFIG += console
TARGET = konetesti
INCLUDEPATH += ../sovellus/src
HEADERS += ../sovellus/src/tlshaku.h ../sovellus/src/kuvavalitsin.h
SOURCES += main.cpp ../sovellus/src/tlshaku.cpp ../sovellus/src/kuvavalitsin.cpp
include(../sovellus/mbedtls/mbedtls.pri)
