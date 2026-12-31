#ifndef KUUNTELIJA_H
#define KUUNTELIJA_H
#include <QByteArray>
#include <QTcpServer>
#include <QTcpSocket>
#ifndef E7DON_KONETESTI
#include <QWidget>
#endif

// Ottaa selaimelta kirjautumiskoodin. Kuuntelee vain puhelimen sisaista osoitetta 127.0.0.1.
class Kuuntelija : public QObject
{
    Q_OBJECT
public:
    explicit Kuuntelija(QObject *parent = 0);
    Q_INVOKABLE QString aloita(const QString &tila); // palauttaa paluuosoitteen tai tyhjan
    Q_INVOKABLE void lopeta();
#ifndef E7DON_KONETESTI
    void asetaIkkuna(QWidget *w) { m_ikkuna = w; }
#endif
signals:
    void koodi(const QString &koodi);
private slots:
    void yhteys();
    void data();
private:
    QTcpServer m_palvelin;
    QByteArray m_tila;
#ifndef E7DON_KONETESTI
    QWidget *m_ikkuna;
#endif
};
#endif
