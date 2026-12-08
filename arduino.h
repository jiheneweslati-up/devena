#ifndef ARDUINO_H
#define ARDUINO_H

#include <QObject>
#include <QByteArray>
#include <QString>
#include <QList>
#include <QPair>

class QSerialPort;

/**
 * Classe Arduino : liaison serie (USB) entre Devena et la carte Arduino.
 * Meme interface que la classe Arduino du module Equipes (Alaa) :
 *   connect_arduino / close_arduino / write_to_arduino / read_from_arduino
 * mais basee sur Qt SerialPort et avec un signal par ligne recue.
 *
 * Protocole du quiz (9600 bauds, une commande par ligne) :
 *   carte -> app (ENTREE)  : READY, PONG, BTN:1 .. BTN:4  (les 4 boutons)
 *   app -> carte (SORTIE)  : START / END (buzzer debut / fin), OK (LED verte), KO (LED rouge), PING
 */
class Arduino : public QObject
{
    Q_OBJECT
public:
    explicit Arduino(QObject *parent = nullptr);
    ~Arduino() override;

    // port vide : premiere carte Arduino detectee. Retourne 0 si OK, 1 sinon.
    int connect_arduino(const QString &port = QString());
    int close_arduino();

    void write_to_arduino(const QByteArray &d);      // ajoute le '\n'
    QByteArray read_from_arduino();                   // derniere ligne recue

    QString getarduino_port_name() const;
    bool isConnected() const;
    QString lastError() const;

    // (nom du port, description) des ports serie presents
    static QList<QPair<QString, QString>> portsDisponibles();
    static bool serieDisponible();                    // module Qt SerialPort present ?

signals:
    void ligneRecue(const QByteArray &ligne);
    void deconnectee();

private:
    void lire();

    QSerialPort *serial = nullptr;
    QString arduino_port_name;
    QString erreur;
    QByteArray tampon;
    QByteArray data;
};

#endif // ARDUINO_H
