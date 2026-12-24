#include "motdepasseoublie.h"
#include "mailer.h"

#include <QStackedWidget>
#include <QVBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QMessageBox>
#include <QRandomGenerator>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QTimer>

static const char *STYLE =
    "QDialog{background:#0b1220;}"
    "QLabel{color:#e2e8f0;font-size:13px;}"
    "QLabel#titre{color:#22d3ee;font-size:18px;font-weight:700;}"
    "QLabel#muted{color:#94a3b8;}"
    "QLineEdit{background:#111b2e;color:#e2e8f0;border:1px solid #1e3a5f;border-radius:8px;"
    "padding:9px 10px;font-size:14px;}"
    "QLineEdit:focus{border:1px solid #22d3ee;}"
    "QPushButton{background:#22d3ee;color:#04111f;border:none;border-radius:8px;padding:10px 16px;"
    "font-weight:700;}"
    "QPushButton:hover{background:#67e8f9;}"
    "QPushButton:disabled{background:#1e293b;color:#64748b;}"
    "QPushButton#secondaire{background:transparent;color:#94a3b8;border:1px solid #1e3a5f;}";

MotDePasseOublieDialog::MotDePasseOublieDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle("Mot de passe oublié");
    setModal(true);
    setMinimumWidth(420);
    setStyleSheet(STYLE);

    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(24, 22, 24, 22);
    m_etapes = new QStackedWidget;
    m_etapes->addWidget(creerEtapeIdentite());
    m_etapes->addWidget(creerEtapeCode());
    m_etapes->addWidget(creerEtapeNouveau());
    lay->addWidget(m_etapes);
}

QLabel *MotDePasseOublieDialog::messageLabel()
{
    auto *l = new QLabel;
    l->setWordWrap(true);
    l->setStyleSheet("color:#fb7185;");
    return l;
}

void MotDePasseOublieDialog::erreur(QLabel *l, const QString &t)
{
    l->setStyleSheet("color:#fb7185;");
    l->setText(t);
}

// ── Etape 1 : identite ───────────────────────────────────────────────────────
QWidget *MotDePasseOublieDialog::creerEtapeIdentite()
{
    auto *w = new QWidget;
    auto *v = new QVBoxLayout(w);
    v->setSpacing(8);
    auto *t = new QLabel("Réinitialiser le mot de passe");
    t->setObjectName("titre");
    v->addWidget(t);
    auto *d = new QLabel("Étape 1/3 — Saisissez votre ID et l'email enregistré dans votre profil : "
                         "un code de vérification vous sera envoyé.");
    d->setObjectName("muted");
    d->setWordWrap(true);
    v->addWidget(d);
    v->addWidget(new QLabel("ID employé"));
    m_id = new QLineEdit;
    v->addWidget(m_id);
    v->addWidget(new QLabel("Email"));
    m_email = new QLineEdit;
    m_email->setPlaceholderText("prenom.nom@esprit.tn");
    v->addWidget(m_email);
    m_msg1 = messageLabel();
    v->addWidget(m_msg1);
    auto *ok = new QPushButton("Envoyer le code  →");
    auto *annuler = new QPushButton("Annuler");
    annuler->setObjectName("secondaire");
    v->addWidget(ok);
    v->addWidget(annuler);
    connect(ok, &QPushButton::clicked, this, &MotDePasseOublieDialog::verifierIdentite);
    connect(m_email, &QLineEdit::returnPressed, this, &MotDePasseOublieDialog::verifierIdentite);
    connect(annuler, &QPushButton::clicked, this, &QDialog::reject);
    return w;
}

void MotDePasseOublieDialog::verifierIdentite()
{
    const QString id = m_id->text().trimmed(), email = m_email->text().trimmed();
    if (id.isEmpty() || email.isEmpty()) {
        erreur(m_msg1, "Veuillez saisir votre ID et votre email.");
        return;
    }
    QSqlDatabase db = QSqlDatabase::database("devena_conn");
    if (!db.isOpen()) {
        erreur(m_msg1, "Base de données non disponible. Vérifiez la connexion ODBC.");
        return;
    }
    QSqlQuery q(db);
    q.prepare("SELECT NOM, PRENOM, TRIM(EMAIL) FROM EMPLOYES WHERE TRIM(ID_EMPLOYE) = TRIM(:id) "
              "AND EMAIL IS NOT NULL AND LOWER(TRIM(EMAIL)) = LOWER(TRIM(:email))");
    q.bindValue(":id", id);
    q.bindValue(":email", email);
    if (!q.exec()) {
        erreur(m_msg1, "Erreur SQL : " + q.lastError().text());
        return;
    }
    if (!q.next()) {
        // message volontairement generique : ne revele pas quel champ est faux
        if (++m_echecsIdentite >= 3) {
            QMessageBox::warning(this, "Mot de passe oublié", "Trop de tentatives. Réessayez plus tard.");
            reject();
            return;
        }
        erreur(m_msg1, QString("ID ou email incorrect (%1/3). Si aucun email n'est enregistré "
                               "dans votre profil, contactez un administrateur.").arg(m_echecsIdentite));
        return;
    }

    m_idVerifie    = id;
    m_nomComplet   = q.value(1).toString().trimmed() + " " + q.value(0).toString().trimmed();
    m_emailVerifie = q.value(2).toString();
    if (!envoyerCode()) return;
    m_msg2->clear();
    m_code->clear();
    m_etapes->setCurrentIndex(1);
    m_code->setFocus();
}

// Genere un nouveau code et l'envoie par email (ou l'affiche en mode demonstration)
bool MotDePasseOublieDialog::envoyerCode()
{
    m_codeAttendu  = QString::number(QRandomGenerator::securelySeeded().bounded(100000, 1000000));
    m_expiration   = QDateTime::currentDateTime().addSecs(300);
    m_echecsCode   = 0;
    m_dernierEnvoi = QDateTime::currentDateTime();

    const QString demo = "<br><span style='color:#fbbf24'>Mode démonstration</span> — code : "
                         "<b style='color:#22d3ee;font-size:16px'>" + m_codeAttendu + "</b>";
    if (!Mailer::estConfigure()) {
        // Le code n'est jamais affiche : sans envoi d'email, pas de reinitialisation
        erreur(m_etapes->currentIndex() == 0 ? m_msg1 : m_msg2,
               "L'envoi d'email n'est pas configuré (smtp_config.ini). Contactez un administrateur.");
        return false;
    }

    const QString html =
        "<div style='font-family:Segoe UI,Arial,sans-serif;background:#071421;color:#e2e8f0;"
        "padding:28px;border-radius:12px;max-width:520px'>"
        "<div style='color:#18D9EF;font-size:24px;font-weight:bold'>◆ DEVENA</div>"
        "<div style='color:#8EA0B7;font-size:11px;margin-bottom:18px'>SMART HACKATHON MANAGEMENT</div>"
        "<p>Bonjour " + m_nomComplet.toHtmlEscaped() + ",</p>"
        "<p>Voici votre code pour réinitialiser votre mot de passe Devena :</p>"
        "<div style='font-size:32px;font-weight:bold;letter-spacing:8px;color:#18D9EF;"
        "background:#102538;padding:14px;text-align:center;border-radius:8px'>" + m_codeAttendu + "</div>"
        "<p style='color:#8EA0B7;font-size:12px'>Ce code est valable 5 minutes. Si vous n'avez pas "
        "demandé de réinitialisation, ignorez cet email : votre mot de passe reste inchangé.</p>"
        "</div>";
    QString erreurEnvoi;
    if (Mailer::envoyer(m_emailVerifie, "Devena — votre code de réinitialisation", html, erreurEnvoi)) {
        m_infoCode->setText("Un code à 6 chiffres a été envoyé à <b>" +
                            Mailer::masquerEmail(m_emailVerifie).toHtmlEscaped() +
                            "</b>.<br>Il est valable 5 minutes. Pensez à vérifier les spams.");
        return true;
    }
    if (Mailer::secoursDemo()) {
        m_infoCode->setText("L'email n'a pas pu être envoyé : " + erreurEnvoi.toHtmlEscaped() + demo);
        return true;
    }
    erreur(m_etapes->currentIndex() == 0 ? m_msg1 : m_msg2, "Envoi de l'email impossible : " + erreurEnvoi);
    return false;
}

// ── Etape 2 : code ───────────────────────────────────────────────────────────
QWidget *MotDePasseOublieDialog::creerEtapeCode()
{
    auto *w = new QWidget;
    auto *v = new QVBoxLayout(w);
    v->setSpacing(8);
    auto *t = new QLabel("Code de vérification");
    t->setObjectName("titre");
    v->addWidget(t);
    auto *d = new QLabel("Étape 2/3");
    d->setObjectName("muted");
    v->addWidget(d);
    m_infoCode = new QLabel;
    m_infoCode->setWordWrap(true);
    m_infoCode->setTextFormat(Qt::RichText);
    v->addWidget(m_infoCode);
    m_code = new QLineEdit;
    m_code->setMaxLength(6);
    m_code->setPlaceholderText("Code à 6 chiffres");
    v->addWidget(m_code);
    m_msg2 = messageLabel();
    v->addWidget(m_msg2);
    auto *ok = new QPushButton("Vérifier le code  →");
    m_renvoyer = new QPushButton("Renvoyer le code");
    m_renvoyer->setObjectName("secondaire");
    auto *annuler = new QPushButton("Annuler");
    annuler->setObjectName("secondaire");
    v->addWidget(ok);
    v->addWidget(m_renvoyer);
    v->addWidget(annuler);
    connect(ok, &QPushButton::clicked, this, &MotDePasseOublieDialog::verifierCode);
    connect(m_renvoyer, &QPushButton::clicked, this, [this] {
        const qint64 attente = 30 - m_dernierEnvoi.secsTo(QDateTime::currentDateTime());
        if (attente > 0) {
            erreur(m_msg2, QString("Patientez %1 s avant de renvoyer un code.").arg(attente));
            return;
        }
        if (envoyerCode()) {
            m_code->clear();
            m_msg2->setStyleSheet("color:#34d399;");
            m_msg2->setText("Nouveau code envoyé. L'ancien n'est plus valable.");
        }
    });
    connect(m_code, &QLineEdit::returnPressed, this, &MotDePasseOublieDialog::verifierCode);
    connect(annuler, &QPushButton::clicked, this, &QDialog::reject);
    return w;
}

void MotDePasseOublieDialog::verifierCode()
{
    if (QDateTime::currentDateTime() > m_expiration) {
        QMessageBox::warning(this, "Code expiré", "Le code a expiré. Recommencez la procédure.");
        reject();
        return;
    }
    if (m_code->text().trimmed() != m_codeAttendu) {
        if (++m_echecsCode >= 3) {
            QMessageBox::warning(this, "Code incorrect", "Trop d'essais. Recommencez la procédure.");
            reject();
            return;
        }
        erreur(m_msg2, QString("Code incorrect (%1/3).").arg(m_echecsCode));
        return;
    }
    m_msg3->clear();
    m_nouveau->clear();
    m_confirmation->clear();
    m_etapes->setCurrentIndex(2);
    m_nouveau->setFocus();
}

// ── Etape 3 : nouveau mot de passe ───────────────────────────────────────────
QWidget *MotDePasseOublieDialog::creerEtapeNouveau()
{
    auto *w = new QWidget;
    auto *v = new QVBoxLayout(w);
    v->setSpacing(8);
    auto *t = new QLabel("Nouveau mot de passe");
    t->setObjectName("titre");
    v->addWidget(t);
    auto *d = new QLabel("Étape 3/3 — 8 caractères minimum, avec au moins une lettre et un chiffre.");
    d->setObjectName("muted");
    d->setWordWrap(true);
    v->addWidget(d);
    m_nouveau = new QLineEdit;
    m_nouveau->setEchoMode(QLineEdit::Password);
    m_nouveau->setPlaceholderText("Nouveau mot de passe");
    v->addWidget(m_nouveau);
    m_confirmation = new QLineEdit;
    m_confirmation->setEchoMode(QLineEdit::Password);
    m_confirmation->setPlaceholderText("Confirmer le mot de passe");
    v->addWidget(m_confirmation);
    m_msg3 = messageLabel();
    v->addWidget(m_msg3);
    auto *ok = new QPushButton("Enregistrer");
    auto *annuler = new QPushButton("Annuler");
    annuler->setObjectName("secondaire");
    v->addWidget(ok);
    v->addWidget(annuler);
    connect(ok, &QPushButton::clicked, this, &MotDePasseOublieDialog::changerMotDePasse);
    connect(m_confirmation, &QLineEdit::returnPressed, this, &MotDePasseOublieDialog::changerMotDePasse);
    connect(annuler, &QPushButton::clicked, this, &QDialog::reject);
    return w;
}

void MotDePasseOublieDialog::changerMotDePasse()
{
    const QString p = m_nouveau->text();
    if (p.size() < 8) { erreur(m_msg3, "Au moins 8 caractères."); return; }
    bool lettre = false, chiffre = false;
    for (const QChar &c : p) { if (c.isLetter()) lettre = true; if (c.isDigit()) chiffre = true; }
    if (!lettre || !chiffre) { erreur(m_msg3, "Le mot de passe doit contenir des lettres et des chiffres."); return; }
    if (p != m_confirmation->text()) { erreur(m_msg3, "Les deux mots de passe ne sont pas identiques."); return; }

    QSqlDatabase db = QSqlDatabase::database("devena_conn");
    if (!db.isOpen()) { erreur(m_msg3, "Base de données non disponible."); return; }
    QSqlQuery q(db);
    q.prepare("UPDATE EMPLOYES SET MOT_DE_PASSE = :pwd WHERE TRIM(ID_EMPLOYE) = TRIM(:id)");
    q.bindValue(":pwd", p);
    q.bindValue(":id", m_idVerifie);
    if (!q.exec()) { erreur(m_msg3, "Erreur SQL : " + q.lastError().text()); return; }
    if (q.numRowsAffected() != 1) { erreur(m_msg3, "Mise à jour impossible."); return; }

    QMessageBox::information(this, "Mot de passe modifié",
                             "Votre mot de passe a été modifié. Vous pouvez vous connecter.");
    accept();
}
