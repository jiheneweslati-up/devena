#include "mailer.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QSslSocket>
#include <QUuid>

#include <initializer_list>

namespace {

struct Config {
    QString serveur, utilisateur, motDePasse, nomExpediteur;
    int  port = 465;
    bool secours = false;
    bool valide = false;
};

QString trouverConfiguration()
{
    QDir d(QCoreApplication::applicationDirPath());
    for (int niveau = 0; niveau < 5; ++niveau) {
        const QString f = d.filePath("smtp_config.ini");
        if (QFileInfo::exists(f)) return f;
        if (!d.cdUp()) break;
    }
    return QString();
}

Config lireConfiguration()
{
    Config c;
    const QString chemin = trouverConfiguration();
    if (chemin.isEmpty()) return c;
    QSettings s(chemin, QSettings::IniFormat);
    s.beginGroup("smtp");
    c.serveur       = s.value("serveur", "smtp.gmail.com").toString().trimmed();
    c.port          = s.value("port", 465).toInt();
    c.utilisateur   = s.value("utilisateur").toString().trimmed();
    c.motDePasse    = s.value("mot_de_passe").toString().remove(' ');   // Google l'affiche par blocs de 4
    c.nomExpediteur = s.value("nom_expediteur", "Devena").toString().trimmed();
    c.secours       = s.value("secours_demo", false).toBool();
    s.endGroup();
    c.valide = !c.serveur.isEmpty() && !c.utilisateur.isEmpty() && !c.motDePasse.isEmpty()
               && !c.utilisateur.startsWith("votre") && c.port > 0;
    return c;
}

// En-tete encode en UTF-8 (accents dans le sujet / le nom)
QByteArray enteteUtf8(const QString &texte)
{
    return "=?UTF-8?B?" + texte.toUtf8().toBase64() + "?=";
}

class Session {
public:
    explicit Session(QSslSocket &s) : m_s(s) {}

    // Lit une reponse SMTP complete (eventuellement sur plusieurs lignes "250-...")
    int lire(QString &texte, int delai = 15000)
    {
        texte.clear();
        while (true) {
            while (!m_s.canReadLine()) {
                if (!m_s.waitForReadyRead(delai)) return -1;
            }
            const QString ligne = QString::fromUtf8(m_s.readLine()).trimmed();
            texte += ligne + "\n";
            if (ligne.size() >= 3 && (ligne.size() == 3 || ligne.at(3) == ' '))
                return ligne.left(3).toInt();
        }
    }

    int commande(const QByteArray &ligne, QString &texte)
    {
        m_s.write(ligne + "\r\n");
        if (!m_s.waitForBytesWritten(15000)) return -1;
        return lire(texte);
    }

private:
    QSslSocket &m_s;
};

bool attendu(int code, std::initializer_list<int> ok, const QString &etape,
             const QString &texte, QString &erreur)
{
    for (int c : ok) if (code == c) return true;
    erreur = code < 0 ? "Pas de réponse du serveur mail (" + etape + ")."
                      : "Le serveur mail a refusé l'étape « " + etape + " » :\n" + texte.trimmed();
    return false;
}

} // namespace

namespace Mailer {

QString cheminConfiguration() { return trouverConfiguration(); }
bool estConfigure()           { return lireConfiguration().valide; }
bool secoursDemo()            { return lireConfiguration().secours; }

QString masquerEmail(const QString &email)
{
    const int at = email.indexOf('@');
    if (at <= 0) return email;
    return email.left(qMin(2, at)) + "***" + email.mid(at);
}

bool envoyer(const QString &destinataire, const QString &sujet,
             const QString &html, QString &erreur)
{
    const Config c = lireConfiguration();
    if (!c.valide) { erreur = "Envoi d'email non configuré (smtp_config.ini)."; return false; }
    if (!QSslSocket::supportsSsl()) { erreur = "SSL/TLS indisponible dans cette installation de Qt."; return false; }

    QApplication::setOverrideCursor(Qt::WaitCursor);
    struct Curseur { ~Curseur() { QApplication::restoreOverrideCursor(); } } restaurer;

    QSslSocket socket;
    Session smtp(socket);
    QString texte;
    int code = 0;

    if (c.port == 465) {                                   // SSL direct
        socket.connectToHostEncrypted(c.serveur, quint16(c.port));
        if (!socket.waitForEncrypted(15000)) {
            erreur = "Connexion sécurisée impossible à " + c.serveur + " : " + socket.errorString();
            return false;
        }
        if (!attendu(smtp.lire(texte), {220}, "connexion", texte, erreur)) return false;
        if (!attendu(smtp.commande("EHLO devena", texte), {250}, "EHLO", texte, erreur)) return false;
    } else {                                               // 587 : STARTTLS
        socket.connectToHost(c.serveur, quint16(c.port));
        if (!socket.waitForConnected(15000)) {
            erreur = "Connexion impossible à " + c.serveur + " : " + socket.errorString();
            return false;
        }
        if (!attendu(smtp.lire(texte), {220}, "connexion", texte, erreur)) return false;
        if (!attendu(smtp.commande("EHLO devena", texte), {250}, "EHLO", texte, erreur)) return false;
        if (!attendu(smtp.commande("STARTTLS", texte), {220}, "STARTTLS", texte, erreur)) return false;
        socket.startClientEncryption();
        if (!socket.waitForEncrypted(15000)) {
            erreur = "Chiffrement TLS impossible : " + socket.errorString();
            return false;
        }
        if (!attendu(smtp.commande("EHLO devena", texte), {250}, "EHLO", texte, erreur)) return false;
    }

    if (!attendu(smtp.commande("AUTH LOGIN", texte), {334}, "authentification", texte, erreur)) return false;
    if (!attendu(smtp.commande(c.utilisateur.toUtf8().toBase64(), texte), {334}, "identifiant", texte, erreur)) return false;
    code = smtp.commande(c.motDePasse.toUtf8().toBase64(), texte);
    if (code != 235) {
        erreur = code < 0 ? "Pas de réponse du serveur mail (authentification)."
                          : "Authentification refusée : vérifiez l'adresse et le mot de passe "
                            "d'application dans smtp_config.ini.\n" + texte.trimmed();
        return false;
    }
    if (!attendu(smtp.commande("MAIL FROM:<" + c.utilisateur.toUtf8() + ">", texte), {250}, "expéditeur", texte, erreur)) return false;
    if (!attendu(smtp.commande("RCPT TO:<" + destinataire.trimmed().toUtf8() + ">", texte), {250, 251}, "destinataire", texte, erreur)) return false;
    if (!attendu(smtp.commande("DATA", texte), {354}, "DATA", texte, erreur)) return false;

    // Message MIME (HTML, UTF-8, corps en base64 par lignes de 76 caracteres)
    QByteArray message;
    message += "From: " + enteteUtf8(c.nomExpediteur) + " <" + c.utilisateur.toUtf8() + ">\r\n";
    message += "To: <" + destinataire.trimmed().toUtf8() + ">\r\n";
    message += "Subject: " + enteteUtf8(sujet) + "\r\n";
    message += "Date: " + QDateTime::currentDateTime().toString(Qt::RFC2822Date).toUtf8() + "\r\n";
    message += "Message-ID: <" + QUuid::createUuid().toString(QUuid::WithoutBraces).toUtf8()
               + "@devena.local>\r\n";
    message += "MIME-Version: 1.0\r\n";
    message += "Content-Type: text/html; charset=UTF-8\r\n";
    message += "Content-Transfer-Encoding: base64\r\n\r\n";
    const QByteArray corps = html.toUtf8().toBase64();
    for (int i = 0; i < corps.size(); i += 76) message += corps.mid(i, 76) + "\r\n";

    socket.write(message);
    if (!attendu(smtp.commande(".", texte), {250}, "envoi du message", texte, erreur)) return false;
    smtp.commande("QUIT", texte);
    socket.disconnectFromHost();
    return true;
}

} // namespace Mailer
