
#include "arduino.h"
#include <QDebug>

Arduino::Arduino(QObject *parent) : QObject(parent)
{
    serial = new QSerialPort(this);
}

QString Arduino::getarduino_port_name()
{
    return arduino_port_name;
}

QSerialPort *Arduino::getSerial()
{
    return serial;
}

int Arduino::connect_arduino()
{
    bool arduino_is_available = false;

    foreach (const QSerialPortInfo &info,
             QSerialPortInfo::availablePorts())
    {
        if (info.hasVendorIdentifier() &&
            info.hasProductIdentifier())
        {
            if (info.vendorIdentifier() == 9025 &&
                info.productIdentifier() == 67)
            {
                arduino_is_available = true;
                arduino_port_name = info.portName();
                break;
            }
        }
    }

    if (arduino_is_available)
    {
        serial->setPortName(arduino_port_name);

        if (serial->open(QSerialPort::ReadWrite))
        {
            serial->setBaudRate(QSerialPort::Baud9600);
            serial->setDataBits(QSerialPort::Data8);
            serial->setParity(QSerialPort::NoParity);
            serial->setStopBits(QSerialPort::OneStop);
            serial->setFlowControl(QSerialPort::NoFlowControl);

            return 0;
        }
    }

    return 1;
}

int Arduino::close_arduino()
{
    if (serial->isOpen())
    {
        serial->close();
        return 0;
    }

    return 1;
}

QByteArray Arduino::read_from_arduino()
{
    if (serial->isReadable())
    {
        return serial->readAll();
    }

    return QByteArray();
}

void Arduino::write_to_arduino(QByteArray data)
{
    if (serial->isWritable())
    {
        serial->write(data);
    }
    else
    {
        qDebug() << "Impossible d'envoyer les données";
    }
}
