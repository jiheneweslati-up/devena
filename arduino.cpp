#include "arduino.h"

#include <QDebug>
#ifdef HAS_SERIAL
#include <QSerialPort>
#include <QSerialPortInfo>
#endif

Arduino::Arduino(QObject *parent) : QObject(parent)
{
#ifdef HAS_SERIAL
    serial = new QSerialPort(this);
    connect(serial, &QSerialPort::readyRead, this, &Arduino::lire);
    connect(serial, &QSerialPort::errorOccurred, this, [this](QSerialPort::SerialPortError e) {
        if (e == QSerialPort::ResourceError && serial->isOpen()) {   // carte debranchee
            serial->close();
            emit deconnectee();
        }
    });
#endif
}

Arduino::~Arduino()
{
    close_arduino();
}

bool Arduino::serieDisponible()
{
#ifdef HAS_SERIAL
    return true;
#else
    return false;
#endif
}

QList<QPair<QString, QString>> Arduino::portsDisponibles()
{
    QList<QPair<QString, QString>> ports;
#ifdef HAS_SERIAL
    for (const QSerialPortInfo &p : QSerialPortInfo::availablePorts())
        ports.append({p.portName(), p.description()});
#endif
    return ports;
}

int Arduino::connect_arduino(const QString &port)
{
#ifdef HAS_SERIAL
    close_arduino();
    QString nom = port;
    if (nom.isEmpty()) {                                  // recherche automatique de la carte
        for (const auto &p : portsDisponibles())
            if (p.second.contains("Arduino", Qt::CaseInsensitive)
                || p.second.contains("CH340", Qt::CaseInsensitive)) { nom = p.first; break; }
    }
    if (nom.isEmpty()) { erreur = "Aucune carte Arduino détectée."; return 1; }

    serial->setPortName(nom);
    serial->setBaudRate(QSerialPort::Baud9600);
    serial->setDataBits(QSerialPort::Data8);
    serial->setParity(QSerialPort::NoParity);
    serial->setStopBits(QSerialPort::OneStop);
    serial->setFlowControl(QSerialPort::NoFlowControl);
    if (!serial->open(QIODevice::ReadWrite)) {
        erreur = serial->errorString();
        qDebug() << "Arduino : impossible d'ouvrir" << nom << erreur;
        return 1;
    }
    arduino_port_name = nom;
    tampon.clear();
    qDebug() << "Arduino connecté sur" << arduino_port_name;
    return 0;
#else
    Q_UNUSED(port)
    erreur = "Module Qt SerialPort absent.";
    return 1;
#endif
}

int Arduino::close_arduino()
{
#ifdef HAS_SERIAL
    if (serial && serial->isOpen()) { serial->close(); return 0; }
#endif
    return 1;
}

void Arduino::write_to_arduino(const QByteArray &d)
{
#ifdef HAS_SERIAL
    if (isConnected()) serial->write(d + "\n");
#else
    Q_UNUSED(d)
#endif
}

QByteArray Arduino::read_from_arduino()
{
    return data;
}

QString Arduino::getarduino_port_name() const { return arduino_port_name; }
QString Arduino::lastError() const { return erreur; }

bool Arduino::isConnected() const
{
#ifdef HAS_SERIAL
    return serial && serial->isOpen();
#else
    return false;
#endif
}

void Arduino::lire()
{
#ifdef HAS_SERIAL
    tampon += serial->readAll();
    int fin;
    while ((fin = tampon.indexOf('\n')) >= 0) {
        data = tampon.left(fin).trimmed();
        tampon.remove(0, fin + 1);
        if (!data.isEmpty()) emit ligneRecue(data);
    }
#endif
}
