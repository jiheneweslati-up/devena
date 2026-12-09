
#ifndef ARDUINO_H
#define ARDUINO_H

#include <QObject>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QByteArray>
#include <QString>

class Arduino : public QObject
{
    Q_OBJECT

public:
    explicit Arduino(QObject *parent = nullptr);

    int connect_arduino();
    int close_arduino();

    QByteArray read_from_arduino();
    void write_to_arduino(QByteArray data);

    QString getarduino_port_name();

    QSerialPort *getSerial();

private:
    QSerialPort *serial;
    QString arduino_port_name;
};

#endif // ARDUINO_H
