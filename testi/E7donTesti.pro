TEMPLATE = app
TARGET = E7donTesti
VERSION = 0.1.0
QT += core gui network declarative
HEADERS += src/yhteystesti.h
SOURCES += src/main.cpp src/yhteystesti.cpp
RESOURCES += resurssit.qrc
symbian {
    TARGET.UID3 = 0xE7D0A001
    TARGET.CAPABILITY += NetworkServices
    TARGET.EPOCHEAPSIZE = 0x20000 0x2000000
    TARGET.EPOCSTACKSIZE = 0x14000
}
