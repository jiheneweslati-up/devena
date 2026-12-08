#pragma once
#include <QDialog>
#include <QStringList>
#include <QVector>

class QComboBox;
class QLabel;
class QPushButton;
class QProgressBar;
#ifdef HAS_SERIAL
class QSerialPort;
#endif

/**
 * Quiz Devena pilote par une carte Arduino (devena_quiz.ino) :
 *  - les 4 boutons de la carte envoient "BTN:1".."BTN:4" sur le port serie (9600 bauds)
 *  - l'application repond "OK" (LED verte) ou "KO" (LED rouge)
 *  - "START" et "END" font sonner le buzzer au debut et a la fin du quiz.
 * Sans carte (ou sans le module Qt SerialPort), on peut repondre a la souris : mode simulation.
 */
class QuizArduinoDialog : public QDialog {
    Q_OBJECT
public:
    explicit QuizArduinoDialog(QWidget *parent = nullptr);
    ~QuizArduinoDialog() override;

private:
    struct Question { QString texte; QStringList choix; int bonne; };   // bonne : 1..4

    void actualiserPorts();
    void connecterCarte();
    void envoyer(const QByteArray &commande);
    void lireSerie();
    void demarrer();
    void afficherQuestion();
    void repondre(int numero);
    void terminer();

    QVector<Question> m_questions;
    int  m_index = -1;
    int  m_score = 0;
    bool m_attente = false;          // vrai entre une reponse et la question suivante

    QComboBox    *m_ports = nullptr;
    QPushButton  *m_btnConnexion = nullptr;
    QLabel       *m_etatCarte = nullptr;
    QLabel       *m_numero = nullptr;
    QLabel       *m_question = nullptr;
    QLabel       *m_retour = nullptr;
    QLabel       *m_score_lbl = nullptr;
    QProgressBar *m_progression = nullptr;
    QPushButton  *m_choix[4] = {};
    QPushButton  *m_btnDemarrer = nullptr;
#ifdef HAS_SERIAL
    QSerialPort  *m_serie = nullptr;
    QByteArray    m_tampon;
#endif
};
