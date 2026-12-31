QT = core gui network quick
CONFIG += console
TARGET = uitest
INCLUDEPATH += ../../app/src
HEADERS += ../../app/src/apu.h ../../app/src/kuuntelija.h ../../app/src/kuvahaku.h ../../app/src/tlshaku.h ../../app/src/kuvavalitsin.h
SOURCES += main.cpp ../../app/src/apu.cpp ../../app/src/kuuntelija.cpp ../../app/src/kuvahaku.cpp ../../app/src/tlshaku.cpp ../../app/src/kuvavalitsin.cpp
DEFINES += NOKIDON_TEST
RESOURCES += ../../app/emojit.qrc
include(../../app/mbedtls/mbedtls.pri)
include(../../app/webp/webp.pri)
RESOURCES += ../../app/certificates.qrc
RESOURCES += ../../app/images.qrc
