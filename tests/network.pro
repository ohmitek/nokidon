QT = core gui network
CONFIG += console
TARGET = nettest
INCLUDEPATH += ../app/src
HEADERS += ../app/src/tlshaku.h ../app/src/kuvavalitsin.h
SOURCES += main.cpp ../app/src/tlshaku.cpp ../app/src/kuvavalitsin.cpp
include(../app/mbedtls/mbedtls.pri)
RESOURCES += ../app/certificates.qrc
