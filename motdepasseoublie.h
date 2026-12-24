#pragma once
#include <QDialog>
#include <QDateTime>

class QStackedWidget;
class QLineEdit;
class QLabel;
class QPushButton;

/**
 * Mot de passe oublie : reinitialisation en 3 etapes.
 *  1. Verification d'identite : ID employe + email (doivent correspondre en base)
 *  2. Code de verification a 6 chiffres envoye par email (Mailer / smtp_config.ini),
 *     valable 5 minutes, 3 essais. Sans configuration SMTP : code affiche (mode demonstration)
 *  3. Choix du nouveau mot de passe (8 caracteres minimum, lettres et chiffres)
 * Aucune modification de la structure de la base : seule la colonne MOT_DE_PASSE est mise a jour.
 */
class MotDePasseOublieDialog : public QDialog {
    Q_OBJECT
public:
    explicit MotDePasseOublieDialog(QWidget *parent = nullptr);

private slots:
    void verifierIdentite();
    bool envoyerCode();
    void verifierCode();
    void changerMotDePasse();

private:
    QWidget *creerEtapeIdentite();
    QWidget *creerEtapeCode();
    QWidget *creerEtapeNouveau();
    QLabel  *messageLabel();
    void     erreur(QLabel *l, const QString &t);

    QStackedWidget *m_etapes   = nullptr;
    QLineEdit *m_id = nullptr, *m_email = nullptr;
    QPushButton *m_renvoyer = nullptr;
    QLineEdit *m_code = nullptr;
    QLineEdit *m_nouveau = nullptr, *m_confirmation = nullptr;
    QLabel    *m_msg1 = nullptr, *m_msg2 = nullptr, *m_msg3 = nullptr, *m_infoCode = nullptr;

    QString   m_idVerifie;
    QString   m_emailVerifie;
    QString   m_nomComplet;
    QDateTime m_dernierEnvoi;
    QString   m_codeAttendu;
    QDateTime m_expiration;
    int       m_echecsIdentite = 0;
    int       m_echecsCode     = 0;
};
