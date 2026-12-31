#include <QApplication>
#include <QDeclarativeContext>
#include <QDeclarativeEngine>
#include <QDeclarativeView>
#include <QUrl>
#include "apu.h"
#include "kuuntelija.h"
#include "tlshaku.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    Apu apu(Apu::oletustiedosto());
    TlsHaku tls;
    QDeclarativeView nakyma;
    Kuuntelija kuuntelija;
    kuuntelija.asetaIkkuna(&nakyma);
    nakyma.rootContext()->setContextProperty(QString::fromLatin1("kuuntelija"), &kuuntelija);
    nakyma.rootContext()->setContextProperty(QString::fromLatin1("apu"), &apu);
    nakyma.rootContext()->setContextProperty(QString::fromLatin1("tls"), &tls);
    QObject::connect(nakyma.engine(), SIGNAL(quit()), &app, SLOT(quit()));
    nakyma.setResizeMode(QDeclarativeView::SizeRootObjectToView);
    nakyma.setSource(QUrl(QString::fromLatin1("qrc:/qml/main.qml")));
    nakyma.showFullScreen();
    return app.exec();
}
