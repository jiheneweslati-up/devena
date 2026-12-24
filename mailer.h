#pragma once
#include <QString>

/**
 * Envoi d'emails par SMTP (Gmail ou autre), sans bibliotheque externe : QSslSocket (module network).
 *
 * Configuration : fichier smtp_config.ini, cherche a cote de l'executable puis dans les dossiers
 * parents (comme le dossier faceid). Modele : smtp_config.ini.exemple.
 * Ce fichier contient un mot de passe : il ne doit JAMAIS etre pousse sur GitHub.
 *
 *   [smtp]
 *   serveur=smtp.gmail.com
 *   port=465                 ; 465 = SSL direct, 587 = STARTTLS
 *   utilisateur=devena.hackathon@gmail.com
 *   mot_de_passe=xxxx xxxx xxxx xxxx   ; mot de passe d'application Google
 *   nom_expediteur=Devena
 *   secours_demo=true        ; si l'envoi echoue, afficher le code a l'ecran (mode demonstration)
 */
namespace Mailer {

bool estConfigure();                 // fichier present et complet
bool secoursDemo();                  // secours_demo=true dans la configuration
QString cheminConfiguration();       // chemin du fichier trouve (vide sinon)

// Envoie un email HTML. Renvoie false et remplit erreur en cas d'echec.
bool envoyer(const QString &destinataire, const QString &sujet,
             const QString &html, QString &erreur);

// "rayen.trabelsi@gmail.com" -> "ra***@gmail.com"
QString masquerEmail(const QString &email);

} // namespace Mailer
