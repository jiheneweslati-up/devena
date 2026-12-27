
#include "arduinorfid.h"

#include <QDebug>

ArduinoRfid::ArduinoRfid()
{
    serial = INVALID_HANDLE_VALUE;
}

ArduinoRfid::~ArduinoRfid()
{
    close_arduino();
}

int ArduinoRfid::connect_arduino()
{
    // Recherche d'un port COM disponible
    for (int i = 1; i <= 32; ++i)
    {
        QString port = QString("COM%1").arg(i);

        QString chemin = (i >= 10)
                             ? QString("\\\\.\\%1").arg(port)
                             : port;

        HANDLE h = CreateFileW(
            reinterpret_cast<LPCWSTR>(chemin.utf16()),
            GENERIC_READ | GENERIC_WRITE,
            0,
            nullptr,
            OPEN_EXISTING,
            0,
            nullptr
            );

        if (h == INVALID_HANDLE_VALUE)
            continue;

        // Configuration de la communication série
        DCB dcb = {};
        dcb.DCBlength = sizeof(DCB);

        if (!GetCommState(h, &dcb))
        {
            CloseHandle(h);
            continue;
        }

        dcb.BaudRate = CBR_9600;
        dcb.ByteSize = 8;
        dcb.Parity = NOPARITY;
        dcb.StopBits = ONESTOPBIT;

        if (!SetCommState(h, &dcb))
        {
            CloseHandle(h);
            continue;
        }

        // Définition des délais de lecture
        COMMTIMEOUTS timeouts = {};
        timeouts.ReadIntervalTimeout = MAXDWORD;
        timeouts.ReadTotalTimeoutConstant = 0;
        timeouts.ReadTotalTimeoutMultiplier = 0;
        timeouts.WriteTotalTimeoutConstant = 50;
        timeouts.WriteTotalTimeoutMultiplier = 10;

        SetCommTimeouts(h, &timeouts);

        serial = h;
        arduino_port_name = port;

        PurgeComm(serial, PURGE_RXCLEAR | PURGE_TXCLEAR);

        qDebug() << "Arduino connecté sur" << arduino_port_name;
        return 0;
    }

    qDebug() << "Aucun port COM disponible";
    return 1;
}

int ArduinoRfid::close_arduino()
{
    if (serial != INVALID_HANDLE_VALUE)
    {
        CloseHandle(serial);
        serial = INVALID_HANDLE_VALUE;
        return 0;
    }

    return 1;
}

QByteArray ArduinoRfid::read_from_arduino()
{
    if (serial == INVALID_HANDLE_VALUE)
        return QByteArray();

    char buffer[256];
    DWORD bytesRead = 0;

    if (ReadFile(serial, buffer, sizeof(buffer), &bytesRead, nullptr)
        && bytesRead > 0)
    {
        data = QByteArray(buffer, static_cast<int>(bytesRead));
        return data;
    }

    return QByteArray();
}

void ArduinoRfid::write_to_arduino(QByteArray d)
{
    if (serial == INVALID_HANDLE_VALUE)
        return;

    DWORD bytesWritten = 0;

    WriteFile(
        serial,
        d.constData(),
        static_cast<DWORD>(d.size()),
        &bytesWritten,
        nullptr
        );
}

QString ArduinoRfid::getarduino_port_name()
{
    return arduino_port_name;
}

bool ArduinoRfid::isConnected() const
{
    return serial != INVALID_HANDLE_VALUE;
}
