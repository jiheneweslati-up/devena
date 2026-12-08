
#ifndef ARDUINO_H
#define ARDUINO_H

#include <QByteArray>
#include <QString>
#include <windows.h>

class Arduino
{
public:
    Arduino();
    ~Arduino();

    int connect_arduino();
    int close_arduino();

    void write_to_arduino(QByteArray d);
    QByteArray read_from_arduino();

    QString getarduino_port_name();
    bool isConnected() const;

private:
    HANDLE serial;
    QString arduino_port_name;
    QByteArray data;
};

#endif // ARDUINO_H
