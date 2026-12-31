QT = core network
CONFIG += console
TARGET = konetesti
INCLUDEPATH += ../sovellus/src
HEADERS += ../sovellus/src/tlshaku.h
SOURCES += main.cpp ../sovellus/src/tlshaku.cpp
include(../sovellus/mbedtls/mbedtls.pri)
