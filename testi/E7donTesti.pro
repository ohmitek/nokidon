TEMPLATE = app
TARGET = E7donTesti
VERSION = 0.2.0
QT += core gui network declarative
HEADERS += src/tlshaku.h src/juurivarmenteet.h
SOURCES += src/main.cpp src/tlshaku.cpp
RESOURCES += resurssit.qrc
include(mbedtls/mbedtls.pri)
symbian {
    TARGET.UID3 = 0xE7D0A001
    TARGET.CAPABILITY += NetworkServices
    TARGET.EPOCHEAPSIZE = 0x20000 0x2000000
    TARGET.EPOCSTACKSIZE = 0x14000
    LIBS += -lrandom
    MMP_RULES += "OPTION GCCE -std=gnu99"
}
