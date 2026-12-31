QT = core network
CONFIG += console
TARGET = konetesti
INCLUDEPATH += ../testi/src
HEADERS += ../testi/src/tlshaku.h
SOURCES += main.cpp ../testi/src/tlshaku.cpp
include(../testi/mbedtls/mbedtls.pri)
