#pragma once
#include <QWidget>
#include <QDateTime>
class QStackedWidget;
class QLineEdit;
class QLabel;
class QPushButton;
class EmployeWindow;
class EquipesWindow;        // module Equipes (Alaa)
class ProjetsWindow;        // module Projets (Jihene)
class ParticipantsWindow;   // module Participants (Nour)
class EvaluationsWindow;    // module Evaluations (Amin)

class AppShell : public QWidget {
    Q_OBJECT
public:
    explicit AppShell(QWidget *parent = nullptr);
private slots:
    void verifierConnexion();
    void afficherEmployes();
    void afficherDashboard();
    void deconnecter();
    void allerVers(const QString &module);   // navigation entre les modules
private:
    QWidget *creerLoginPage();
    QWidget *creerDashboardPage();
    void     appliquerTheme();
    void     changerModeClair(bool clair);     // mode clair : tableau de bord + Employes
    void     loadDashboardStats();   // runs Oracle queries and updates stat cards
    void     appliquerDroitsDashboard();       // active/desactive les entrees selon le role
    void     appliquerDroitsModule(QWidget *page, int module);   // lecture seule pour les roles limites
    void     partagerArduino();                // le port USB va au module affiche
    void     ouvrirMotDePasseOublie();
    void     connexionVisage();                // connexion par reconnaissance faciale
    void     gererMonVisage();                 // enregistrer / supprimer son visage
    bool     connexionBloquee();               // blocage apres trop d'echecs
    void     compterEchec(const QString &message);
    void     ouvrirSession(const QString &id, const QString &nom,
                           const QString &prenom, const QString &poste);

    QStackedWidget *pages        = nullptr;
    QWidget        *m_dashboardPage = nullptr;
    QPushButton    *m_btnTheme      = nullptr;
    bool            m_modeClair     = false;
    QLineEdit      *emailEdit    = nullptr;   // used for ID_EMPLOYE input
    QLineEdit      *passwordEdit = nullptr;
    QLabel         *loginError   = nullptr;
    QLabel         *welcomeLabel = nullptr;
    EmployeWindow  *employePage  = nullptr;
    // Modules crees au premier clic, supprimes a la deconnexion
    EquipesWindow      *equipesPage      = nullptr;
    ProjetsWindow      *projetsPage      = nullptr;
    ParticipantsWindow *participantsPage = nullptr;
    EvaluationsWindow  *evaluationsPage  = nullptr;

    // Droits d'acces / securite du login
    QPushButton    *m_navEmployes  = nullptr;
    QPushButton    *m_openEmployes = nullptr;
    int             m_echecs       = 0;
    QDateTime       m_bloqueJusqua;

    // Dashboard stat-card value labels (updated after login)
    QLabel         *m_statTotal  = nullptr;   // COUNT(*) EMPLOYES
    QLabel         *m_statEV01   = nullptr;   // Jury IA
    QLabel         *m_statEV02   = nullptr;   // Jury Web
    QLabel         *m_statEquipe = nullptr;   // COUNT(*) EQUIPES
};
