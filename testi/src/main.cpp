#include <QApplication>
#include <QDeclarativeContext>
#include <QDeclarativeEngine>
#include <QDeclarativeView>
#include <QUrl>
#include "yhteystesti.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    Yhteystesti testi;
    QDeclarativeView nakyma;
    nakyma.rootContext()->setContextProperty(QString::fromLatin1("testi"), &testi);
    QObject::connect(nakyma.engine(), SIGNAL(quit()), &app, SLOT(quit()));
    nakyma.setResizeMode(QDeclarativeView::SizeRootObjectToView);
    nakyma.setSource(QUrl(QString::fromLatin1("qrc:/qml/main.qml")));
    nakyma.showFullScreen();
    return app.exec();
}
