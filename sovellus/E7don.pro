TEMPLATE = app
TARGET = E7don
VERSION = 0.5.0
QT += core gui network declarative
HEADERS += src/tlshaku.h src/apu.h src/kuuntelija.h src/kuvahaku.h src/juurivarmenteet.h
SOURCES += src/main.cpp src/tlshaku.cpp src/apu.cpp src/kuuntelija.cpp src/kuvahaku.cpp
RESOURCES += resurssit.qrc emojit.qrc
include(mbedtls/mbedtls.pri)
include(webp/webp.pri)
symbian {
    TARGET.UID3 = 0xE7D0A002
    TARGET.CAPABILITY += NetworkServices
    TARGET.EPOCHEAPSIZE = 0x20000 0x4000000
    TARGET.EPOCSTACKSIZE = 0x14000
    LIBS += -lrandom
    MMP_RULES += "OPTION GCCE -std=gnu99"
}
