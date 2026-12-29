#include "arduinojury.h"

#include <QDebug>

ArduinoJury::ArduinoJury()
{
    data = "";
    arduino_port_name = "";
    arduino_is_available = false;
    serial = new QSerialPort;
}

ArduinoJury::~ArduinoJury()
{
    close_arduino();
    delete serial;
}

QString ArduinoJury::getarduino_port_name()
{
    return arduino_port_name;
}

QSerialPort *ArduinoJury::getserial()
{
    return serial;
}

// Cherche la carte puis ouvre le port série
int ArduinoJury::connect_arduino()
{
    if (serial->isOpen())
        serial->close();

    arduino_is_available = false;
    arduino_port_name.clear();

    const QList<QSerialPortInfo> ports = QSerialPortInfo::availablePorts();

    // 1) Carte Arduino Uno : on la reconnaît à ses identifiants USB
    for (const QSerialPortInfo &info : ports) {
        if (info.hasVendorIdentifier() && info.hasProductIdentifier()
            && info.vendorIdentifier() == arduino_uno_vendor_id
            && info.productIdentifier() == arduino_uno_producy_id) {
            arduino_is_available = true;
            arduino_port_name = info.portName();
            break;
        }
    }

    // 2) Carte compatible (clone) : on la reconnaît à la description du port
    if (!arduino_is_available) {
        for (const QSerialPortInfo &info : ports) {
            const QString description = (info.description() + " " + info.manufacturer()).toLower();
            if (description.contains("arduino") || description.contains("ch340")
                || description.contains("usb-serial") || description.contains("usb serial")) {
                arduino_is_available = true;
                arduino_port_name = info.portName();
                break;
            }
        }
    }

    if (!arduino_is_available)
        return -1;                              // carte non branchée

    serial->setPortName(arduino_port_name);
    if (!serial->open(QSerialPort::ReadWrite)) {
        qDebug() << "Arduino : ouverture impossible" << serial->errorString();
        return 1;                               // port occupé (Moniteur série ouvert ?)
    }

    // Mêmes réglages que Serial.begin(9600) côté Arduino
    serial->setBaudRate(QSerialPort::Baud9600);
    serial->setDataBits(QSerialPort::Data8);
    serial->setParity(QSerialPort::NoParity);
    serial->setStopBits(QSerialPort::OneStop);
    serial->setFlowControl(QSerialPort::NoFlowControl);

    // Signal DTR actif : sous Windows, sans lui, la carte peut ne rien renvoyer à Qt.
    // (la carte Uno redémarre à ce moment et envoie « PRET »)
    serial->setDataTerminalReady(true);
    serial->clear();                            // vider les anciens octets
    return 0;
}

int ArduinoJury::close_arduino()
{
    if (serial->isOpen()) {
        serial->close();
        return 0;
    }
    return 1;
}

QByteArray ArduinoJury::read_from_arduino()
{
    data.clear();
    if (serial->isReadable())
        data = serial->readAll();               // tout ce qui est arrivé depuis la dernière lecture
    return data;
}

int ArduinoJury::write_to_arduino(const QByteArray &d)
{
    if (!serial->isWritable()) {
        qDebug() << "Arduino : écriture impossible (port fermé)";
        return 1;
    }
    serial->write(d);
    return 0;
}
