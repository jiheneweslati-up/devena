#pragma once
#include <QDialog>
#include <QStringList>
#include <QVector>
#include <QPair>
#include <QList>

class QComboBox;
class QLabel;
class QPushButton;
class QProgressBar;
class Arduino;

// Partie de la carte utilisee par ce quiz :
//  QUIZ_SORTIE : l'app commande la carte  -> LED verte / rouge + buzzer debut / fin (branche Rayan)
//  QUIZ_ENTREE : la carte commande l'app  -> les 4 boutons choisissent la reponse (branche Nour2)
// Sans aucune des deux (application integree) : entree + sortie.
#if !defined(QUIZ_SORTIE) && !defined(QUIZ_ENTREE)
#define QUIZ_SORTIE
#define QUIZ_ENTREE
#endif

/**
 * Quiz Devena relie a une carte Arduino (devena_quiz.ino) via la classe Arduino :
 *  - les 4 boutons de la carte envoient "BTN:1".."BTN:4" sur le port serie (9600 bauds)
 *  - l'application repond "OK" (LED verte) ou "KO" (LED rouge)
 *  - "START" et "END" font sonner le buzzer au debut et a la fin du quiz.
 * Sans carte (ou sans le module Qt SerialPort), on peut repondre a la souris : mode simulation.
 */
class QuizArduinoDialog : public QDialog {
    Q_OBJECT
public:
    // joueurs : (ID, "Prenom Nom") des participants, pour choisir qui joue (module Participants)
    explicit QuizArduinoDialog(QWidget *parent = nullptr,
                               const QList<QPair<QString, QString>> &joueurs = {});
    ~QuizArduinoDialog() override;

private:
    struct Question { QString texte; QStringList choix; int bonne; };   // bonne : 1..4

    void actualiserPorts();
    void connecterCarte();
    void envoyer(const QByteArray &commande);
    void lireSerie(const QByteArray &ligne);
    void demarrer();
    void afficherQuestion();
    void repondre(int numero);
    void terminer();

    QVector<Question> m_questions;
    int  m_index = -1;
    int  m_score = 0;
    bool m_attente = false;          // vrai entre une reponse et la question suivante

    QComboBox    *m_ports = nullptr;
    QComboBox    *m_joueur = nullptr;
    QPushButton  *m_btnConnexion = nullptr;
    QLabel       *m_etatCarte = nullptr;
    QLabel       *m_numero = nullptr;
    QLabel       *m_question = nullptr;
    QLabel       *m_retour = nullptr;
    QLabel       *m_score_lbl = nullptr;
    QProgressBar *m_progression = nullptr;
    QPushButton  *m_choix[4] = {};
    QPushButton  *m_btnDemarrer = nullptr;
    Arduino      *m_arduino = nullptr;
};
