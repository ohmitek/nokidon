TEMPLATE = app
TARGET = Nokidon
VERSION = 0.11.3
QT += core gui network declarative
HEADERS += src/tlshaku.h src/apu.h src/kuuntelija.h src/kuvahaku.h src/kuvavalitsin.h
SOURCES += src/main.cpp src/tlshaku.cpp src/apu.cpp src/kuuntelija.cpp src/kuvahaku.cpp src/kuvavalitsin.cpp
RESOURCES += resurssit.qrc emojit.qrc certificates.qrc images.qrc
include(mbedtls/mbedtls.pri)
include(webp/webp.pri)
symbian {
    # The phone caches icons by file name: change the name whenever the icon changes.
    ICONFILE = nokidon_icon1.mif
    BLD_INF_RULES.prj_extensions += "START EXTENSION s60/mifconv" "OPTION SOURCES -c32 nokidon" "OPTION SOURCEDIR ." \
        "OPTION TARGETFILE $$ICONFILE" "OPTION SVGENCODINGVERSION 3" "END"
    RSS_RULES.number_of_icons = 1
    RSS_RULES.icon_file = /resource/apps/$$ICONFILE
    icon.sources = $${EPOCROOT}epoc32/data/z/resource/apps/$$ICONFILE
    icon.path = /resource/apps
    DEPLOYMENT += icon
    TARGET.UID3 = 0xE7D0A002
    TARGET.CAPABILITY += NetworkServices
    TARGET.EPOCHEAPSIZE = 0x20000 0x4000000
    TARGET.EPOCSTACKSIZE = 0x14000
    LIBS += -lrandom
    MMP_RULES += "OPTION GCCE -std=gnu99"
}
