#ifndef ARDUINOJURY_H
#define ARDUINOJURY_H

#include <QByteArray>
#include <QString>
#include <QSerialPort>
#include <QSerialPortInfo>

// ---------------------------------------------------------------------------
//  Classe Arduino (atelier Qt / Arduino) : liaison série USB avec la carte.
//  Utilisée par le scénario « clavier du jury » du module Évaluation.
//
//  connect_arduino()   : cherche la carte, ouvre le port (9600 bauds)
//  close_arduino()     : ferme le port
//  write_to_arduino()  : envoie des octets à la carte  (Qt -> Arduino)
//  read_from_arduino() : lit les octets reçus          (Arduino -> Qt)
// ---------------------------------------------------------------------------
class ArduinoJury
{
public:
    ArduinoJury();
    ~ArduinoJury();

    int connect_arduino();                  //  0 : connectée | 1 : port occupé | -1 : carte non trouvée
    int close_arduino();                    //  0 : fermée    | 1 : déjà fermée
    int write_to_arduino(const QByteArray &d);   // 0 : envoyé | 1 : erreur
    QByteArray read_from_arduino();

    QSerialPort *getserial();
    QString getarduino_port_name();

private:
    QSerialPort *serial;                                   // port série (COM5...)
    static const quint16 arduino_uno_vendor_id  = 9025;    // 0x2341 : Arduino
    static const quint16 arduino_uno_producy_id = 67;      // 0x0043 : Uno
    QString    arduino_port_name;
    bool       arduino_is_available;
    QByteArray data;                                       // dernières données lues
};

#endif // ARDUINO_H
