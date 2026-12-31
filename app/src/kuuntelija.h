#ifndef KUUNTELIJA_H
#define KUUNTELIJA_H
#include <QByteArray>
#include <QTcpServer>
#include <QTcpSocket>
#ifndef NOKIDON_TEST
#include <QWidget>
#endif

// Receives the login code from the browser. Listens only on 127.0.0.1 inside the phone.
class Kuuntelija : public QObject
{
    Q_OBJECT
public:
    explicit Kuuntelija(QObject *parent = 0);
    Q_INVOKABLE QString aloita(const QString &tila); // returns the redirect address or an empty string
    Q_INVOKABLE void lopeta();
#ifndef NOKIDON_TEST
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
#ifndef NOKIDON_TEST
    QWidget *m_ikkuna;
#endif
};
#endif
