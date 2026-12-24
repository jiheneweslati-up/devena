#include "quizarduino.h"
#include "arduino.h"

#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QRandomGenerator>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>

static const char *STYLE =
    "QDialog{background:#071421;}"
    "QLabel{color:#e2e8f0;font-size:14px;background:transparent;border:none;}"
    "QLabel#titre{color:#18D9EF;font-size:22px;font-weight:800;}"
    "QLabel#muted{color:#8EA0B7;font-size:12px;}"
    "QLabel#question{font-size:20px;font-weight:700;color:#ffffff;}"
    "QComboBox{background:#102538;color:#e2e8f0;border:1px solid #29445A;border-radius:8px;padding:7px 10px;}"
    "QPushButton{background:#102538;color:#e2e8f0;border:1px solid #29445A;border-radius:10px;"
    "padding:10px 14px;font-size:14px;}"
    "QPushButton:hover{border-color:#18D9EF;}"
    "QPushButton#principal{background:#18D9EF;color:#04111f;font-weight:800;border:none;}"
    "QPushButton#choix{text-align:left;padding:16px 18px;font-size:15px;min-height:30px;}"
    "QPushButton#choix:disabled{color:#e2e8f0;}"
    "QProgressBar{background:#102538;border:none;border-radius:4px;height:8px;}"
    "QProgressBar::chunk{background:#18D9EF;border-radius:4px;}";

QuizArduinoDialog::QuizArduinoDialog(QWidget *parent, const QList<QPair<QString, QString>> &joueurs)
    : QDialog(parent)
{
    setWindowTitle("Quiz Devena — Arduino");
    setMinimumSize(720, 560);
    setStyleSheet(STYLE);

    // Questions du hackathon (bonne reponse : 1 a 4 = bouton de la carte)
    m_questions = {
        {"Quelle carte pilote les boutons de ce quiz ?", {"Raspberry Pi", "Arduino", "ESP32", "STM32"}, 2},
        {"Quel langage utilise Qt ?", {"Java", "Python", "C++", "C#"}, 3},
        {"Que signifie IoT ?", {"Internet of Things", "Input Output Test", "Internal Operating Tool", "Index of Tables"}, 1},
        {"Quelle commande SQL ajoute une ligne ?", {"UPDATE", "SELECT", "DELETE", "INSERT"}, 4},
        {"À quoi sert la résistance placée devant une LED ?", {"Augmenter la luminosité", "Limiter le courant", "Changer la couleur", "Stocker l'énergie"}, 2},
        {"Quel protocole relie Devena à la carte Arduino ?", {"Bluetooth", "Wi-Fi", "Port série (USB)", "HDMI"}, 3},
        {"Combien de temps dure un hackathon classique ?", {"24 à 48 heures", "Une semaine", "Un mois", "Une heure"}, 1},
        {"Quel outil sert à partager le code de l'équipe ?", {"Excel", "Paint", "Word", "Git / GitHub"}, 4},
    };
    std::shuffle(m_questions.begin(), m_questions.end(), *QRandomGenerator::global());

    auto *v = new QVBoxLayout(this);
    v->setContentsMargins(28, 22, 28, 22);
    v->setSpacing(12);

    auto *titre = new QLabel("◆ Quiz Devena");
    titre->setObjectName("titre");
    v->addWidget(titre);

    // Connexion a la carte
    auto *ligneCarte = new QHBoxLayout;
    m_ports = new QComboBox;
    m_ports->setMinimumWidth(200);
    auto *actualiser = new QPushButton("↻");
    actualiser->setToolTip("Actualiser la liste des ports");
    m_btnConnexion = new QPushButton("Connecter la carte");
    m_etatCarte = new QLabel;
    m_etatCarte->setObjectName("muted");
    m_etatCarte->setWordWrap(true);
    ligneCarte->addWidget(new QLabel("Port :"));
    ligneCarte->addWidget(m_ports);
    ligneCarte->addWidget(actualiser);
    ligneCarte->addWidget(m_btnConnexion);
    ligneCarte->addWidget(m_etatCarte, 1);
    v->addLayout(ligneCarte);

    // Participant qui joue (quiz lance depuis le module Participants)
    if (!joueurs.isEmpty()) {
        auto *ligneJoueur = new QHBoxLayout;
        m_joueur = new QComboBox;
        m_joueur->setMinimumWidth(260);
        for (const auto &j : joueurs) m_joueur->addItem(j.second + "  (" + j.first + ")", j.first);
        ligneJoueur->addWidget(new QLabel("Participant :"));
        ligneJoueur->addWidget(m_joueur);
        ligneJoueur->addStretch();
        v->addLayout(ligneJoueur);
    }

    m_progression = new QProgressBar;
    m_progression->setRange(0, m_questions.size());
    m_progression->setTextVisible(false);
    m_progression->setFixedHeight(8);
    v->addWidget(m_progression);

    auto *ligneInfo = new QHBoxLayout;
    m_numero = new QLabel;
    m_numero->setObjectName("muted");
    m_score_lbl = new QLabel;
    m_score_lbl->setObjectName("muted");
    ligneInfo->addWidget(m_numero);
    ligneInfo->addStretch();
    ligneInfo->addWidget(m_score_lbl);
    v->addLayout(ligneInfo);

#if defined(QUIZ_ENTREE) && defined(QUIZ_SORTIE)
    m_question = new QLabel("Connectez la carte, puis appuyez sur « Démarrer le quiz » : "
                            "les boutons 1 à 4 de la carte choisissent la réponse, la LED verte ou rouge "
                            "indique le résultat et le buzzer sonne au début et à la fin.");
#elif defined(QUIZ_ENTREE)
    m_question = new QLabel("Connectez la carte, puis appuyez sur « Démarrer le quiz » : "
                            "les boutons 1 à 4 de la carte choisissent la réponse.");
#else
    m_question = new QLabel("Connectez la carte, puis appuyez sur « Démarrer le quiz » et répondez à la souris : "
                            "la carte allume la LED verte ou rouge et le buzzer sonne au début et à la fin.");
#endif
    m_question->setObjectName("question");
    m_question->setWordWrap(true);
    m_question->setMinimumHeight(70);
    v->addWidget(m_question);

    auto *grille = new QGridLayout;
    grille->setSpacing(10);
    for (int i = 0; i < 4; ++i) {
        m_choix[i] = new QPushButton;
        m_choix[i]->setObjectName("choix");
        m_choix[i]->setCursor(Qt::PointingHandCursor);
        m_choix[i]->setEnabled(false);
        grille->addWidget(m_choix[i], i / 2, i % 2);
        connect(m_choix[i], &QPushButton::clicked, this, [this, i] { repondre(i + 1); });
    }
    v->addLayout(grille);

    m_retour = new QLabel;
    m_retour->setAlignment(Qt::AlignCenter);
    m_retour->setMinimumHeight(34);
    v->addWidget(m_retour);

    m_btnDemarrer = new QPushButton("▶  Démarrer le quiz");
    m_btnDemarrer->setObjectName("principal");
    m_btnDemarrer->setCursor(Qt::PointingHandCursor);
    v->addWidget(m_btnDemarrer);

    connect(actualiser, &QPushButton::clicked, this, &QuizArduinoDialog::actualiserPorts);
    connect(m_btnConnexion, &QPushButton::clicked, this, &QuizArduinoDialog::connecterCarte);
    connect(m_btnDemarrer, &QPushButton::clicked, this, &QuizArduinoDialog::demarrer);

    m_arduino = new Arduino(this);
    connect(m_arduino, &Arduino::ligneRecue, this, &QuizArduinoDialog::lireSerie);
    connect(m_arduino, &Arduino::deconnectee, this, [this] {
        m_etatCarte->setText("Carte déconnectée.");
        m_btnConnexion->setText("Connecter la carte");
    });
    actualiserPorts();
}

QuizArduinoDialog::~QuizArduinoDialog()
{
    m_arduino->close_arduino();
}

void QuizArduinoDialog::actualiserPorts()
{
    m_ports->clear();
    if (!Arduino::serieDisponible()) {
        m_ports->setEnabled(false);
        m_btnConnexion->setEnabled(false);
        m_etatCarte->setText("Module Qt SerialPort absent : mode simulation (souris).");
        return;
    }
    for (const auto &p : Arduino::portsDisponibles()) {
        QString nom = p.first;
        if (!p.second.isEmpty()) nom += "  —  " + p.second;
        m_ports->addItem(nom, p.first);
        // Une carte Arduino est selectionnee automatiquement
        if (p.second.contains("Arduino", Qt::CaseInsensitive) || p.second.contains("CH340", Qt::CaseInsensitive))
            m_ports->setCurrentIndex(m_ports->count() - 1);
    }
    if (m_ports->count() == 0) m_etatCarte->setText("Aucun port détecté : branchez la carte (ou jouez à la souris).");
    else m_etatCarte->setText("Choisissez le port de la carte.");
}

void QuizArduinoDialog::connecterCarte()
{
    if (m_arduino->isConnected()) {
        m_arduino->close_arduino();
        m_btnConnexion->setText("Connecter la carte");
        m_etatCarte->setText("Carte déconnectée.");
        return;
    }
    const QString port = m_ports->currentData().toString();
    if (port.isEmpty()) { m_etatCarte->setText("Aucun port sélectionné."); return; }
    if (m_arduino->connect_arduino(port) != 0) {
        m_etatCarte->setText("Impossible d'ouvrir " + port + " : " + m_arduino->lastError()
                             + " (fermez le moniteur série de l'IDE Arduino).");
        return;
    }
    m_btnConnexion->setText("Déconnecter");
    m_etatCarte->setText("Carte connectée sur " + port + ".");
    // L'Arduino redemarre a l'ouverture du port : on attend avant le test
    QTimer::singleShot(2000, this, [this] { m_arduino->write_to_arduino("PING"); });
}

// Sortie : LEDs et buzzer (START, OK, KO, END)
void QuizArduinoDialog::envoyer(const QByteArray &commande)
{
#ifdef QUIZ_SORTIE
    m_arduino->write_to_arduino(commande);
#else
    Q_UNUSED(commande)
#endif
}

// Entree : les boutons de la carte (BTN:1 .. BTN:4)
void QuizArduinoDialog::lireSerie(const QByteArray &ligne)
{
    if (ligne == "PONG" || ligne == "READY") {
        m_etatCarte->setText("Carte prête ✔  (" + m_arduino->getarduino_port_name() + ")");
        return;
    }
#ifdef QUIZ_ENTREE
    if (ligne.startsWith("BTN:")) {
        const int n = ligne.mid(4).toInt();
        if (n >= 1 && n <= 4) {
            if (m_index < 0 || m_index >= m_questions.size()) demarrer();   // un bouton lance le quiz
            else repondre(n);
        }
    }
#endif
}

void QuizArduinoDialog::demarrer()
{
    std::shuffle(m_questions.begin(), m_questions.end(), *QRandomGenerator::global());
    m_index = 0;
    m_score = 0;
    m_attente = false;
    m_btnDemarrer->setVisible(false);
    if (m_joueur) m_joueur->setEnabled(false);      // le joueur ne change pas pendant la partie
    envoyer("START");                       // buzzer : debut du quiz
    afficherQuestion();
}

void QuizArduinoDialog::afficherQuestion()
{
    const Question &q = m_questions[m_index];
    m_progression->setValue(m_index);
    m_numero->setText(QString("Question %1 / %2").arg(m_index + 1).arg(m_questions.size()));
    m_score_lbl->setText(QString("Score : %1").arg(m_score));
    m_question->setText(q.texte);
    m_retour->clear();
    for (int i = 0; i < 4; ++i) {
        m_choix[i]->setText(QString("  %1   %2").arg(i + 1).arg(q.choix[i]));
        m_choix[i]->setStyleSheet(QString());
        m_choix[i]->setEnabled(true);
    }
}

void QuizArduinoDialog::repondre(int numero)
{
    if (m_attente || m_index < 0 || m_index >= m_questions.size()) return;
    m_attente = true;
    const Question &q = m_questions[m_index];
    const bool juste = (numero == q.bonne);
    if (juste) ++m_score;
    envoyer(juste ? "OK" : "KO");            // LED verte ou rouge

    for (int i = 0; i < 4; ++i) {
        m_choix[i]->setEnabled(false);
        if (i + 1 == q.bonne)
            m_choix[i]->setStyleSheet("background:#064e3b;border:2px solid #34d399;color:#ffffff;");
        else if (i + 1 == numero)
            m_choix[i]->setStyleSheet("background:#4c0519;border:2px solid #fb7185;color:#ffffff;");
    }
    m_retour->setStyleSheet(juste ? "color:#34d399;font-size:16px;font-weight:700;"
                                  : "color:#fb7185;font-size:16px;font-weight:700;");
    m_retour->setText(juste ? "✔  Bonne réponse !"
                            : QString("✘  Mauvaise réponse — c'était la réponse %1").arg(q.bonne));
    m_score_lbl->setText(QString("Score : %1").arg(m_score));

    QTimer::singleShot(1600, this, [this] {
        m_attente = false;
        ++m_index;
        if (m_index >= m_questions.size()) terminer();
        else afficherQuestion();
    });
}

void QuizArduinoDialog::terminer()
{
    envoyer("END");                          // buzzer : fin du quiz
    m_progression->setValue(m_questions.size());
    m_numero->setText("Quiz terminé");
    const int total = m_questions.size();
    const QString joueur = m_joueur ? m_joueur->currentText().section("  (", 0, 0) + " — " : QString();
    if (m_joueur) m_joueur->setEnabled(true);
    m_question->setText(joueur + QString("Score final : %1 / %2  —  %3")
                        .arg(m_score).arg(total)
                        .arg(m_score == total ? "parfait !" : m_score * 2 >= total ? "bien joué !" : "à retenter !"));
    for (auto *b : m_choix) { b->setText(QString()); b->setEnabled(false); b->setStyleSheet(QString()); }
    m_retour->clear();
    m_btnDemarrer->setText("↻  Rejouer");
    m_btnDemarrer->setVisible(true);
    m_index = -1;
}
