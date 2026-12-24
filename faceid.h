#pragma once
#include <QString>
#include <QVector>

class QWidget;

/**
 * Reconnaissance faciale (connexion par visage).
 *
 *  - La camera et le calcul de la signature sont faits par faceid/face_service.py
 *    (Python + OpenCV : detection YuNet, verification de vivacite, signature SFace).
 *  - Qt garde la base : table VISAGE_EMPLOYE (ID_EMPLOYE, EMBEDDING, DATE_ENREGISTREMENT),
 *    une signature par employe, jamais de photo.
 *  - La comparaison (similarite cosinus) est faite ici, en C++.
 */
namespace FaceId {

// Seuil de similarite cosinus pour accepter un visage (SFace : 0.363 recommande par OpenCV,
// on est un peu plus strict pour eviter les fausses acceptations).
constexpr double SEUIL = 0.45;

// Ouvre la camera (fenetre Python) et renvoie la signature du visage capture.
// Renvoie false si annule ou en erreur (message dans erreur).
bool capturer(QWidget *parent, QVector<float> &signature, QString &erreur);

// Enregistre / remplace la signature d'un employe.
bool enregistrer(const QString &idEmploye, const QVector<float> &signature, QString &erreur);

// Supprime la signature d'un employe (droit a l'effacement).
bool supprimer(const QString &idEmploye, QString &erreur);

// L'employe a-t-il deja une signature enregistree ?
bool estEnregistre(const QString &idEmploye);

// Cherche l'employe le plus ressemblant. Renvoie son ID si la similarite depasse SEUIL,
// sinon une chaine vide. score recoit la meilleure similarite trouvee.
QString identifier(const QVector<float> &signature, double *score, QString &erreur);

} // namespace FaceId
