#include "evaluationswindow.h"
#include "SessionManager.h"
#include "ui_evaluationswindow.h"
#include <QSqlDatabase>
#include "evaluation.h"
#include <QApplication>
#include <QStyleFactory>
#include <QMessageBox>
#include <QButtonGroup>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QLineEdit>
#include <QTableView>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QStandardPaths>
#include <QDesktopServices>
#include <QUrl>
#include <QDir>
#include <QPdfWriter>
#include <QPageSize>
#include <QPageLayout>
#include <QDateTime>
#include <QRegularExpression>
#include <QStyle>
#include <QDialog>
#include <QMenu>
#include <QAction>
#include <QPainter>
#include <QPixmap>
#include <QFontMetrics>
#include <QProgressBar>
#include <QGridLayout>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <algorithm>
#include <QtCharts/QChart>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
#include <QtCharts/QPolarChart>
#include <QtCharts/QLineSeries>
#include <QtCharts/QAreaSeries>
#include <QtCharts/QValueAxis>
#include <QtCharts/QCategoryAxis>
#include <QSlider>
#include <QSpinBox>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QListWidget>
#include <QFrame>
#include <QTime>
#include <QDebug>


// Application integree : base SQLite de test au lieu d'Oracle ?
static bool estModeDemo()
{
    return QSqlDatabase::database(QSqlDatabase::defaultConnection, false).driverName() == "QSQLITE";
}

// ===========================================================================
// Implémentation de la fenêtre principale (MainWindow)
// ===========================================================================
// =============================================================================
// === CONSTRUCTEUR & DESTRUCTEUR ==============================================
// =============================================================================
EvaluationsWindow::EvaluationsWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::EvaluationsWindow)
{
    ui->setupUi(this);
    setStyleSheet(EvalTheme::feuilleDeStyle());   // seulement ce module, pas toute l'application
    const SessionManager &session = SessionManager::getInstance();
    ui->lblNomUtilisateur->setText(session.getPrenom() + " " + session.getNom());
    ui->lblRoleUtilisateur->setText(session.roleName());
    ui->lblAvatar->setText(session.getPrenom().left(1).toUpper());
    resize(1400, 900);

    // ----- Navigation : un bouton = une page du stackedWidget (même ordre) -----
    const QList<QPushButton*> boutons = {
        ui->btnNavTableau, ui->btnNavEmployes, ui->btnNavParticipants, ui->btnNavEquipes,
        ui->btnNavProjets, ui->btnNavEvaluation, ui->btnNavParametres
    };
    m_navigation = new QButtonGroup(this);
    m_navigation->setExclusive(true);
    for (int i = 0; i < boutons.size(); ++i) {
        m_navigation->addButton(boutons[i], i);
        connect(boutons[i], &QPushButton::clicked, this, [this, i] { allerVersPage(i); });
    }

    // Pastille rouge sur la cloche de notifications
    auto *pastille = new QLabel(ui->btnNotifications);
    pastille->setFixedSize(8, 8);
    pastille->setStyleSheet("background:#e2574c; border-radius:4px;");
    pastille->move(25, 6);

    // ----- Initialisation des modules (chaque étudiant appelle la sienne) -----
    initModuleEvaluation();

    allerVersPage(ui->stackedPages->indexOf(ui->pageEvaluation));
}

EvaluationsWindow::~EvaluationsWindow()
{
    delete ui;
}

// =============================================================================
// === SLOTS GÉNÉRAUX (NAVIGATION ENTRE PAGES) =================================
// =============================================================================
void EvaluationsWindow::actualiser()
{
    actualiserEvaluations();
}

void EvaluationsWindow::allerVersPage(int index)
{
    // Application integree : seules les pages Evaluation et Parametres sont ici,
    // AppShell ouvre les autres modules.
    QWidget *page = ui->stackedPages->widget(index);
    if (page != ui->pageEvaluation && m_navigation->button(index) != ui->btnNavParametres) {
        ui->btnNavEvaluation->setChecked(true);
        ui->stackedPages->setCurrentWidget(ui->pageEvaluation);
        emit naviguer(m_navigation->button(index)->text());
        return;
    }
    ui->stackedPages->setCurrentIndex(index);
    if (QAbstractButton *b = m_navigation->button(index))
        b->setChecked(true);
}

// =============================================================================
// === MODULE TABLEAU DE BORD ==================================================
// =============================================================================
// 💡 Étudiant responsable du module Tableau de bord écrit ici

// =============================================================================
// === MODULE EMPLOYÉS ==========================================================
// =============================================================================
// 💡 Étudiant responsable du module Employés écrit ici

// =============================================================================
// === MODULE PARTICIPANTS ======================================================
// =============================================================================
// 💡 Étudiant responsable du module Participants écrit ici

// =============================================================================
// === MODULE ÉQUIPES ==========================================================
// =============================================================================
// 💡 Étudiant responsable du module Équipes écrit ici

// =============================================================================
// === MODULE PROJETS ==========================================================
// =============================================================================
// 💡 Étudiant responsable du module Projets écrit ici

// =============================================================================
// === MODULE EVALUATION =======================================================
// =============================================================================
// 💡 Étudiant responsable du module Évaluation travaille ici uniquement
//    Classe métier : evaluation.h / evaluation.cpp (aucune requête SQL ici)


// ===========================================================================
//  Outils internes (affichage uniquement, aucune requête)
// ===========================================================================
namespace {

// Style écrit dans le code : version claire si le mode clair est actif
QString evalStyle(const QString &styleSombre)
{
    return EvaluationModel::modeClair ? EvalTheme::versClair(styleSombre) : styleSombre;
}

QLabel *evalIconeCarree(const QString &icone, const QString &couleur, int taille)
{
    auto *l = new QLabel(icone);
    l->setFixedSize(taille, taille);
    l->setAlignment(Qt::AlignCenter);
    l->setStyleSheet(evalStyle(QString("background:%1; border-radius:10px; font-size:%2px;")
                               .arg(couleur).arg(taille / 2)));
    return l;
}

// Petit bouton icône de la colonne « Actions » (style du thème : role = action / actionDelete)
QPushButton *evalBoutonAction(const QString &icone, const char *role, const QString &aide)
{
    auto *b = new QPushButton(icone);
    b->setProperty("role", role);
    b->setToolTip(aide);
    b->setFixedSize(30, 26);
    b->setStyleSheet("font-size:13px; padding:0px;");
    b->setCursor(Qt::PointingHandCursor);
    b->setFocusPolicy(Qt::NoFocus);
    return b;
}

QChart *evalNouveauGraphique()
{
    auto *chart = new QChart;
    chart->legend()->hide();
    chart->setBackgroundVisible(false);
    chart->setMargins(QMargins(0, 0, 0, 0));
    chart->setAnimationOptions(QChart::SeriesAnimations);
    return chart;
}

QString evalOuTiret(const QString &t)  { return t.trimmed().isEmpty() ? QString::fromUtf8("—") : t; }
QString evalDate(const QDate &d)       { return d.isValid() ? d.toString("dd/MM/yyyy") : QString::fromUtf8("—"); }

} // namespace

// ===========================================================================
//  Initialisation du module (appelée par le constructeur)
// ===========================================================================
void EvaluationsWindow::initModuleEvaluation()
{
    // ----- Onglets (QStackedWidget, pas de fenêtres de dialogue) -----
    m_ongletsEvaluation = {ui->btnOngletListe, ui->btnOngletFormulaire, ui->btnOngletClassement};
    for (int i = 0; i < m_ongletsEvaluation.size(); ++i)
        connect(m_ongletsEvaluation[i], &QPushButton::clicked, this, [this, i] { changerOngletEvaluation(i); });

    preparerTableEvaluation(ui->tableEvaluations);
    preparerTableEvaluation(ui->tableClassement);
    preparerTableEvaluation(ui->tableAlertes);

    // ----- Indicateur Oracle / démonstration (couleur appliquée dans appliquerStylesFixesEvaluation) -----
    if (estModeDemo()) {
        ui->lblMode->setText(QString::fromUtf8("● Base de démonstration"));
        ui->lblMode->setToolTip("Oracle indisponible : les données ne sont pas enregistrées dans Oracle.");
    } else {
        ui->lblMode->setText(QString::fromUtf8("● Oracle connecté"));
    }

    // ----- Formulaire : mêmes limites que les colonnes de la base -----
    ui->leNom->setMaxLength(Evaluation::LONGUEUR_NOM);
    ui->cbType->setEditable(true);
    ui->cbType->lineEdit()->setMaxLength(Evaluation::LONGUEUR_TYPE);
    ui->dsbNote->setRange(0.0, Evaluation::NOTE_MAX);
    ui->dsbNote->setSingleStep(0.5);
    ui->deDate->setMaximumDate(QDate::currentDate());
    ui->deDate->setMinimumDate(QDate(2000, 1, 1));
    ui->deDate->setDate(QDate::currentDate());

    // ----- Signaux / slots -----
    connect(ui->leRecherche, &QLineEdit::textChanged, this, &EvaluationsWindow::actualiserEvaluations);
    connect(ui->cbTri,     QOverload<int>::of(&QComboBox::currentIndexChanged), this, &EvaluationsWindow::actualiserEvaluations);
    connect(ui->cbPeriode, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &EvaluationsWindow::actualiserEvaluations);

    connect(ui->btnNouvelle,   &QPushButton::clicked, this, &EvaluationsWindow::nouvelleEvaluation);
    connect(ui->btnPdf,        &QPushButton::clicked, this, &EvaluationsWindow::exporterEvaluationsPdf);
    connect(ui->btnPdfAlertes, &QPushButton::clicked, this, &EvaluationsWindow::exporterAlertesPdf);
    connect(ui->btnEnregistrer,&QPushButton::clicked, this, &EvaluationsWindow::enregistrerEvaluation);
    connect(ui->btnAnnuler,    &QPushButton::clicked, this, &EvaluationsWindow::annulerFormulaireEvaluation);
    connect(ui->tableEvaluations, &QTableView::doubleClicked, this, &EvaluationsWindow::modifierEvaluationSelectionnee);

    connect(ui->dsbNote, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &EvaluationsWindow::majEtoilesEvaluation);
    connect(ui->teRemarque, &QPlainTextEdit::textChanged, this, &EvaluationsWindow::majCompteurEvaluation);
    connect(ui->leNom, &QLineEdit::textChanged, this, [this] { marquerErreurEvaluation(ui->leNom, false); });
    connect(ui->cbType, &QComboBox::currentTextChanged, this, [this] { marquerErreurEvaluation(ui->cbType, false); });

    // ----- Bouton « ☀ Mode clair » (en haut, à côté du choix de la période) -----
    m_btnModeClair = new QPushButton(QString::fromUtf8("☀ Mode clair"));
    m_btnModeClair->setProperty("role", "secondary");
    m_btnModeClair->setCursor(Qt::PointingHandCursor);
    m_btnModeClair->setToolTip(QString::fromUtf8("Passer du thème sombre au thème clair"));
    ui->layoutEntete->insertWidget(ui->layoutEntete->indexOf(ui->cbPeriode), m_btnModeClair, 0, Qt::AlignTop);
    connect(m_btnModeClair, &QPushButton::clicked, this, &EvaluationsWindow::basculerModeClairEvaluation);

    // ----- Cartes statistiques : elles se partagent la largeur sans élargir la page -----
    for (QWidget *carte : {static_cast<QWidget*>(ui->carteStatEvaluations), static_cast<QWidget*>(ui->carteStatTop5),
                           static_cast<QWidget*>(ui->carteStatRepartition), static_cast<QWidget*>(ui->carteStatRecentes)})
    {
        carte->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        carte->setMinimumHeight(260);
    }

    // ----- Métier Flyer : un bouton avec un petit menu (QMenu + 2 QAction) -----
    auto *menuFlyer = new QMenu(this);
    m_menuFlyer = menuFlyer;
    m_actionFlyerEvaluation = menuFlyer->addAction(QString::fromUtf8("Flyer de l'évaluation sélectionnée"));
    QAction *actionGagnants = menuFlyer->addAction(QString::fromUtf8("Flyer des gagnants (podium)"));
    ui->btnFlyer->setMenu(menuFlyer);
    connect(m_actionFlyerEvaluation, &QAction::triggered, this, &EvaluationsWindow::ouvrirFlyerEvaluation);
    connect(actionGagnants,          &QAction::triggered, this, &EvaluationsWindow::ouvrirFlyerGagnants);

    // ----- Métier « Affectation intelligente » : bouton sous le classement des équipes -----
    auto *btnAffectation = new QPushButton(QString::fromUtf8("🧠  Affectation intelligente des équipes"));
    btnAffectation->setProperty("role", "primary");
    btnAffectation->setCursor(Qt::PointingHandCursor);
    btnAffectation->setToolTip(QString::fromUtf8("Proposer le meilleur jury pour chaque équipe selon ses compétences"));
    ui->layoutClassement->addWidget(btnAffectation);
    connect(btnAffectation, &QPushButton::clicked, this, &EvaluationsWindow::ouvrirAffectationEquipes);

    // ----- Métier « Grille de notation » : bouton à côté du champ Note -----
    auto *btnGrille = new QPushButton(QString::fromUtf8("🎯 Grille de notation"));
    btnGrille->setProperty("role", "secondary");
    btnGrille->setCursor(Qt::PointingHandCursor);
    btnGrille->setToolTip(QString::fromUtf8("Calculer la note à partir de plusieurs critères"));
    ui->layoutNote->insertWidget(2, btnGrille);
    connect(btnGrille, &QPushButton::clicked, this, &EvaluationsWindow::ouvrirGrilleNotation);

    // ----- Scénario Arduino « clavier du jury » : bouton en haut de la page -----
    auto *btnClavierJury = new QPushButton(QString::fromUtf8("⌨ Clavier jury"));
    btnClavierJury->setProperty("role", "secondary");
    btnClavierJury->setCursor(Qt::PointingHandCursor);
    btnClavierJury->setToolTip(QString::fromUtf8("Le jury saisit la note sur le clavier de l'Arduino"));
    ui->layoutEntete->insertWidget(ui->layoutEntete->indexOf(m_btnModeClair), btnClavierJury, 0, Qt::AlignTop);
    connect(btnClavierJury, &QPushButton::clicked, this, &EvaluationsWindow::ouvrirClavierJury);
    // Données reçues de l'Arduino : le port série émet readyRead()
    connect(m_arduino.getserial(), &QSerialPort::readyRead, this, &EvaluationsWindow::lectureArduinoJury);

    // ----- Métier Chrono : le QTimer appelle tickChronoEvaluation() chaque seconde -----
    connect(&m_chronoEvaluation, &QTimer::timeout, this, &EvaluationsWindow::tickChronoEvaluation);
    ui->lblChrono->setMinimumHeight(64);
    ui->lblAlerteChrono->hide();
    // Si on quitte la page Évaluation (menu de gauche), le chrono s'arrête ; il repart au retour
    connect(ui->stackedPages, &QStackedWidget::currentChanged, this, [this](int index) {
        if (ui->stackedPages->widget(index) != ui->pageEvaluation)
            arreterChronoEvaluation();
        else if (ui->stackPages->currentIndex() == 1 && !m_chronoEvaluation.isActive())
            demarrerChronoEvaluation();
    });

    appliquerStylesFixesEvaluation();      // indicateur Oracle, cadres des statistiques, menu Flyer

    // ----- Affichage initial (appel de afficher(), comme dans l'atelier) -----
    viderFormulaireEvaluation();
    actualiserEvaluations();
    changerOngletEvaluation(0);
}

// ===========================================================================
//  Outils de la vue
// ===========================================================================
void EvaluationsWindow::preparerTableEvaluation(QTableView *t)
{
    t->verticalHeader()->hide();
    t->verticalHeader()->setDefaultSectionSize(46);
    t->setAlternatingRowColors(true);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setFocusPolicy(Qt::NoFocus);
    t->setShowGrid(false);
    t->setWordWrap(false);
    t->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    t->horizontalHeader()->setHighlightSections(false);
}

// Remplace le modèle d'une QTableView en libérant l'ancien (évite les fuites mémoire)
void EvaluationsWindow::remplacerModeleEvaluation(QTableView *table, QAbstractItemModel *modele)
{
    QAbstractItemModel  *ancienModele      = table->model();
    QItemSelectionModel *ancienneSelection = table->selectionModel();

    table->setModel(modele);
    delete ancienneSelection;
    delete ancienModele;

    QHeaderView *hh = table->horizontalHeader();
    hh->setSectionResizeMode(QHeaderView::ResizeToContents);
    hh->setStretchLastSection(false);
    if (table == ui->tableClassement && modele->columnCount() > 1)
        hh->setSectionResizeMode(1, QHeaderView::Stretch);                    // nom de l'équipe
    else if (modele->columnCount() > Evaluation::COL_REMARQUE)
        hh->setSectionResizeMode(Evaluation::COL_REMARQUE, QHeaderView::Stretch);

    if (table == ui->tableEvaluations) {
        connect(table->selectionModel(), &QItemSelectionModel::selectionChanged,
                this, &EvaluationsWindow::majSelectionEvaluation);
    }
}

void EvaluationsWindow::viderLayoutEvaluation(QLayout *layout)
{
    if (!layout)
        return;
    while (QLayoutItem *item = layout->takeAt(0)) {
        if (QWidget *w = item->widget())
            delete w;
        if (QLayout *sous = item->layout())
            viderLayoutEvaluation(sous);   // vider d'abord le sous-layout
        delete item;                       // pour un sous-layout, item EST le layout : un seul delete
    }
}

QString EvaluationsWindow::ilYAEvaluation(const QDate &date)
{
    if (!date.isValid())
        return QString::fromUtf8("Sans date");
    const qint64 jours = date.daysTo(QDate::currentDate());
    if (jours <= 0) return "Aujourd'hui";
    if (jours == 1) return "Il y a 1 jour";
    if (jours < 30) return QString("Il y a %1 jours").arg(jours);
    return date.toString("dd/MM/yyyy");
}

QString EvaluationsWindow::idEvaluationSelectionnee() const
{
    QItemSelectionModel *sel = ui->tableEvaluations->selectionModel();
    if (!sel || sel->selectedRows().isEmpty())
        return QString();
    const int ligne = sel->selectedRows().first().row();
    return ui->tableEvaluations->model()->index(ligne, Evaluation::COL_ID).data(Qt::UserRole).toString();
}

QDate EvaluationsWindow::debutPeriodeEvaluation() const
{
    const QDate auj = QDate::currentDate();
    switch (ui->cbPeriode->currentIndex()) {
    case 1:  return QDate(auj.year(), auj.month(), 1);                          // ce mois-ci
    case 2:  return QDate(auj.year(), ((auj.month() - 1) / 3) * 3 + 1, 1);     // ce trimestre
    case 3:  return QDate(auj.year(), 1, 1);                                    // cette année
    default: return QDate();                                                    // toutes
    }
}

void EvaluationsWindow::changerOngletEvaluation(int index)
{
    if (index < 0 || index >= m_ongletsEvaluation.size())
        index = 0;
    for (int i = 0; i < m_ongletsEvaluation.size(); ++i)
        m_ongletsEvaluation[i]->setChecked(i == index);
    ui->stackPages->setCurrentIndex(index);

    // Métier Chrono : le temps court seulement quand le formulaire est affiché
    if (index == 1) {
        if (!m_chronoEvaluation.isActive())
            demarrerChronoEvaluation();
    } else {
        arreterChronoEvaluation();
    }
}

// ===========================================================================
//  READ : actualisation de l'affichage (après chaque requête qui modifie la table)
// ===========================================================================
void EvaluationsWindow::actualiserEvaluations()
{
    remplacerModeleEvaluation(ui->tableEvaluations,
                    Evtmp.afficher(ui->leRecherche->text(), ui->cbTri->currentIndex(), debutPeriodeEvaluation()));
    ajouterColonneActionsEvaluation();     // ✎ Modifier · 🗑 Supprimer · 📄 PDF sur chaque ligne
    remplacerModeleEvaluation(ui->tableClassement, Evtmp.classementEquipes());

    QSqlQueryModel *modeleAlertes = Evtmp.alertes();
    remplacerModeleEvaluation(ui->tableAlertes, modeleAlertes);

    const int nbLignes  = ui->tableEvaluations->model()->rowCount();
    const int nbAlertes = modeleAlertes->rowCount();
    ui->lblTitreListe->setText(QString::fromUtf8("Tableau des évaluations (%1)").arg(nbLignes));
    ui->btnOngletClassement->setText(QString::fromUtf8("🏆   Classement && alertes (%1)").arg(nbAlertes));
    ui->lblSousAlertes->setText(nbAlertes == 0
        ? QString::fromUtf8("Aucune alerte : toutes les notes sont supérieures ou égales à 10/20. 🎉")
        : QString::fromUtf8("%1 évaluation(s) ont une note inférieure à 10/20 : un accompagnement est recommandé.")
              .arg(nbAlertes));
    ui->btnPdfAlertes->setEnabled(nbAlertes > 0);

    rafraichirStatistiquesEvaluation();
    majSelectionEvaluation();
}

// Colonne « Actions » : 3 boutons icônes dans chaque ligne du tableau
void EvaluationsWindow::ajouterColonneActionsEvaluation()
{
    QAbstractItemModel *modele = ui->tableEvaluations->model();
    const int colonne = modele->columnCount();
    modele->insertColumn(colonne);                                  // colonne vide ajoutée au modèle
    modele->setHeaderData(colonne, Qt::Horizontal, QObject::tr("Actions"));
    if (auto *m = qobject_cast<EvaluationModel *>(modele))
        m->setColonneActions(colonne);                              // pas de « — » dans cette colonne
    ui->tableEvaluations->horizontalHeader()->setSectionResizeMode(colonne, QHeaderView::Fixed);
    ui->tableEvaluations->setColumnWidth(colonne, 120);

    for (int ligne = 0; ligne < modele->rowCount(); ++ligne) {
        auto *zone = new QWidget;
        auto *h = new QHBoxLayout(zone);
        h->setContentsMargins(4, 0, 4, 0);
        h->setSpacing(6);

        QPushButton *btnModifier  = evalBoutonAction(QString::fromUtf8("✎"),  "action",       "Modifier");
        QPushButton *btnSupprimer = evalBoutonAction(QString::fromUtf8("🗑"), "actionDelete", "Supprimer");
        QPushButton *btnPdf       = evalBoutonAction(QString::fromUtf8("📄"), "action",       "Exporter la fiche en PDF");

        // Chaque bouton sélectionne sa ligne puis appelle le slot existant
        connect(btnModifier, &QPushButton::clicked, this, [this, ligne] {
            ui->tableEvaluations->selectRow(ligne);
            modifierEvaluationSelectionnee();
        });
        connect(btnSupprimer, &QPushButton::clicked, this, [this, ligne] {
            ui->tableEvaluations->selectRow(ligne);
            supprimerEvaluationSelectionnee();
        });
        connect(btnPdf, &QPushButton::clicked, this, [this, ligne] {
            ui->tableEvaluations->selectRow(ligne);
            exporterFicheEvaluationPdf();
        });

        h->addWidget(btnModifier,  0, Qt::AlignVCenter);
        h->addWidget(btnSupprimer, 0, Qt::AlignVCenter);
        h->addWidget(btnPdf,       0, Qt::AlignVCenter);
        h->addStretch();
        ui->tableEvaluations->setIndexWidget(modele->index(ligne, colonne), zone);
    }
}

void EvaluationsWindow::majSelectionEvaluation()
{
    const QString id = idEvaluationSelectionnee();
    const bool selection = !id.isEmpty();
    if (m_actionFlyerEvaluation)
        m_actionFlyerEvaluation->setEnabled(selection);
    ui->lblSelection->setText(selection
        ? QString::fromUtf8("Évaluation %1 sélectionnée.").arg(id)
        : QString::fromUtf8("Sélectionnez une évaluation dans le tableau (double-clic pour la modifier)."));
}

// ===========================================================================
//  CREATE / UPDATE : formulaire intégré
// ===========================================================================
void EvaluationsWindow::remplirTypesEvaluation()
{
    const QString actuel = ui->cbType->currentText();
    ui->cbType->blockSignals(true);
    ui->cbType->clear();
    ui->cbType->addItems(Evaluation::listeTypes());
    ui->cbType->setCurrentText(actuel);
    ui->cbType->blockSignals(false);
}

void EvaluationsWindow::viderFormulaireEvaluation()
{
    m_idEvaluationEnEdition.clear();
    remplirTypesEvaluation();
    ui->leNom->clear();
    ui->cbType->setCurrentIndex(-1);
    ui->cbType->setCurrentText(QString());
    ui->dsbNote->setValue(14.0);
    ui->deDate->setDate(QDate::currentDate());
    ui->teRemarque->clear();
    ui->lblErreur->clear();
    ui->lblTitreFormulaire->setText(QString::fromUtf8("Nouvelle évaluation (%1)").arg(Evaluation::prochainId()));
    ui->btnEnregistrer->setText("Ajouter");
    for (QWidget *w : {static_cast<QWidget*>(ui->leNom), static_cast<QWidget*>(ui->cbType),
                       static_cast<QWidget*>(ui->deDate), static_cast<QWidget*>(ui->teRemarque)})
        marquerErreurEvaluation(w, false);
    majEtoilesEvaluation(ui->dsbNote->value());
    majCompteurEvaluation();
}

void EvaluationsWindow::nouvelleEvaluation()
{
    viderFormulaireEvaluation();
    demarrerChronoEvaluation();          // 2 min 30 pour remplir le formulaire
    changerOngletEvaluation(1);
    ui->leNom->setFocus();
}

void EvaluationsWindow::modifierEvaluationSelectionnee()
{
    const QString id = idEvaluationSelectionnee();
    if (id.isEmpty()) {
        QMessageBox::information(this, "Modifier", QString::fromUtf8("Sélectionnez d'abord une évaluation dans le tableau."));
        return;
    }

    if (!chargerFormulaireModification(id)) {
        QMessageBox::critical(this, "Erreur", QString::fromUtf8("Évaluation introuvable.\n") + Evaluation::derniereErreur());
        actualiserEvaluations();
        return;
    }
    demarrerChronoEvaluation();          // 1 min 30 pour modifier
    changerOngletEvaluation(1);
}

// Remplit le formulaire avec les valeurs de la base (utilisé aussi quand le temps est écoulé)
bool EvaluationsWindow::chargerFormulaireModification(const QString &id)
{
    Evaluation e;
    if (!e.chargerParId(id))
        return false;

    viderFormulaireEvaluation();
    m_idEvaluationEnEdition = id;
    ui->leNom->setText(e.getNom());
    ui->cbType->setCurrentText(e.getType());
    ui->dsbNote->setValue(e.getNote());
    ui->deDate->setDate(e.getDateEvaluation().isValid() ? e.getDateEvaluation() : QDate::currentDate());
    ui->teRemarque->setPlainText(e.getRemarque());
    ui->lblTitreFormulaire->setText(QString::fromUtf8("Modifier l'évaluation %1").arg(id));
    ui->btnEnregistrer->setText("Enregistrer les modifications");
    return true;
}

void EvaluationsWindow::annulerFormulaireEvaluation()
{
    viderFormulaireEvaluation();
    changerOngletEvaluation(0);
}

void EvaluationsWindow::majEtoilesEvaluation(double note)
{
    ui->lblEtoilesForm->setText(EvaluationModel::etoiles(note) + QString("   %1 / 20").arg(QString::number(note, 'f', 1)));
    ui->lblEtoilesForm->setStyleSheet(note < EvaluationModel::SEUIL_ALERTE ? evalStyle("color:#ff8a8a;") : QString());
}

void EvaluationsWindow::majCompteurEvaluation()
{
    const int n = ui->teRemarque->toPlainText().trimmed().length();
    ui->lblCompteur->setText(QString("%1 / %2").arg(n).arg(Evaluation::REMARQUE_MAX));
    marquerErreurEvaluation(ui->teRemarque, n > Evaluation::REMARQUE_MAX);
}

void EvaluationsWindow::marquerErreurEvaluation(QWidget *champ, bool enErreur)
{
    champ->setProperty("erreur", enErreur);
    champ->style()->unpolish(champ);
    champ->style()->polish(champ);
}

// Contrôle de saisie (obligatoire dans le code C++, cf. consignes de l'atelier)
bool EvaluationsWindow::controlerSaisieEvaluation()
{
    QStringList erreurs;

    const QString nom      = ui->leNom->text().trimmed();
    const QString type     = ui->cbType->currentText().trimmed();
    const double  note     = ui->dsbNote->value();
    const QDate   date     = ui->deDate->date();
    const QString remarque = ui->teRemarque->toPlainText().trimmed();

    static const QRegularExpression contientLettre("[A-Za-zÀ-ÿ]");
    static const QRegularExpression texteSimple("^[A-Za-zÀ-ÿ0-9 '\\-/&.]+$");

    const bool nomOk = !nom.isEmpty() && nom.toUtf8().size() <= Evaluation::LONGUEUR_NOM
                    && contientLettre.match(nom).hasMatch() && texteSimple.match(nom).hasMatch();
    marquerErreurEvaluation(ui->leNom, !nomOk);
    if (!nomOk)
        erreurs << QString::fromUtf8("• Le nom est obligatoire (20 octets max : une lettre accentuée compte double, au moins une lettre).");

    const bool typeOk = !type.isEmpty() && type.toUtf8().size() <= Evaluation::LONGUEUR_TYPE
                     && contientLettre.match(type).hasMatch() && texteSimple.match(type).hasMatch();
    marquerErreurEvaluation(ui->cbType, !typeOk);
    if (!typeOk)
        erreurs << QString::fromUtf8("• Le type d'évaluation est obligatoire (ex. : IA, Web, IoT), 20 octets max.");

    if (note < 0.0 || note > Evaluation::NOTE_MAX)
        erreurs << QString::fromUtf8("• La note doit être comprise entre 0 et 20.");

    const bool dateOk = date.isValid() && date <= QDate::currentDate() && date >= QDate(2000, 1, 1);
    marquerErreurEvaluation(ui->deDate, !dateOk);
    if (!dateOk)
        erreurs << QString::fromUtf8("• La date doit être valide et ne peut pas être dans le futur.");

    const bool remarqueOk = remarque.length() >= Evaluation::REMARQUE_MIN
                         && remarque.length() <= Evaluation::REMARQUE_MAX
                         && contientLettre.match(remarque).hasMatch();
    marquerErreurEvaluation(ui->teRemarque, !remarqueOk);
    if (!remarqueOk)
        erreurs << QString::fromUtf8("• La remarque doit contenir entre 3 et 200 caractères, avec au moins une lettre.");

    // Règle métier : pas deux évaluations identiques (même nom, même type, même date)
    if (erreurs.isEmpty()) {
        Evaluation test(m_idEvaluationEnEdition, note, remarque, date, nom, type);
        if (test.existeDeja())
            erreurs << QString::fromUtf8("• Une évaluation avec ce nom et ce type existe déjà à cette date.");
    }

    ui->lblErreur->setText(erreurs.join("\n"));
    return erreurs.isEmpty();
}

void EvaluationsWindow::enregistrerEvaluation()
{
    if (!controlerSaisieEvaluation())
        return;

    // Récupération des informations saisies + instanciation de l'objet Evaluation
    Evaluation E(m_idEvaluationEnEdition,
                 ui->dsbNote->value(),
                 ui->teRemarque->toPlainText().trimmed(),
                 ui->deDate->date(),
                 ui->leNom->text().trimmed(),
                 ui->cbType->currentText().trimmed());

    const bool ajout = m_idEvaluationEnEdition.isEmpty();
    const bool test  = ajout ? E.ajouter() : E.modifier();   // INSERT ou UPDATE dans la base

    if (test) {
        arreterChronoEvaluation(); // enregistré à temps : on arrête le chrono
        actualiserEvaluations();   // Refresh : ré-exécuter le SELECT
        QMessageBox::information(this, QObject::tr("OK"),
            ajout ? QObject::tr("Ajout effectué (%1).").arg(E.getId())
                  : QObject::tr("Modification effectuée."));
        viderFormulaireEvaluation();
        changerOngletEvaluation(0);
    } else {
        QMessageBox::critical(this, QObject::tr("Not OK"),
            (ajout ? QObject::tr("Ajout non effectué.\n") : QObject::tr("Modification non effectuée.\n"))
                + Evaluation::derniereErreur());
    }
}

// ===========================================================================
//  DELETE
// ===========================================================================
void EvaluationsWindow::supprimerEvaluationSelectionnee()
{
    const QString id = idEvaluationSelectionnee();
    if (id.isEmpty())
        return;

    if (QMessageBox::question(this, "Supprimer",
            QString::fromUtf8("Supprimer définitivement l'évaluation %1 ?").arg(id)) != QMessageBox::Yes)
        return;

    const bool test = Evtmp.supprimer(id);   // DELETE dans la base
    if (test) {
        actualiserEvaluations();
        QMessageBox::information(this, QObject::tr("OK"), QObject::tr("Suppression effectuée."));
    } else {
        QMessageBox::critical(this, QObject::tr("Not OK"),
                              QObject::tr("Suppression non effectuée.\n") + Evaluation::derniereErreur());
    }
}

// ===========================================================================
//  Statistiques : même style que les autres modules de l'équipe
//  (cartes avec titre cyan en majuscules, barres horizontales, donut + légende)
//  Toutes les valeurs viennent de la base (Evaluation::statistiques / dernieres)
// ===========================================================================
namespace {

// Titre d'une carte : majuscules cyan + trait en dessous
QLabel *statTitre(const QString &texte)
{
    auto *l = new QLabel(texte.toUpper());
    l->setStyleSheet(evalStyle("color:#18D9EF; font-size:14px; font-weight:bold;"
                               "padding-bottom:8px; border-bottom:1px solid #1C3045;"));
    return l;
}

// Une ligne « libellé | barre | valeur »
QWidget *statLigne(const QString &libelle, int valeur, int maximum,
                   const QString &couleur, const QString &texteValeur)
{
    auto *ligne = new QWidget;
    auto *h = new QHBoxLayout(ligne);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(10);

    auto *lib = new QLabel(libelle);
    lib->setFixedWidth(95);
    lib->setStyleSheet(evalStyle("color:#DCE7F4; font-size:12px;"));

    auto *barre = new QProgressBar;
    barre->setRange(0, qMax(1, maximum));
    barre->setValue(qBound(0, valeur, qMax(1, maximum)));
    barre->setTextVisible(false);
    barre->setFixedHeight(8);
    barre->setStyleSheet(evalStyle(QString("QProgressBar { background:#15283B; border:none; border-radius:4px; }"
                                           "QProgressBar::chunk { background:%1; border-radius:4px; }").arg(couleur)));

    auto *val = new QLabel(texteValeur);
    val->setMinimumWidth(38);
    val->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    val->setStyleSheet(evalStyle("color:#18D9EF; font-size:12px; font-weight:bold;"));

    h->addWidget(lib);
    h->addWidget(barre, 1);
    h->addWidget(val);
    return ligne;
}

QLabel *statTexte(const QString &texte, const QString &style)
{
    auto *l = new QLabel(texte);
    l->setStyleSheet(evalStyle(style));
    l->setWordWrap(true);
    return l;
}

} // namespace

void EvaluationsWindow::rafraichirStatistiquesEvaluation()
{
    const StatistiquesEvaluation s = Evtmp.statistiques();

    // ----- Carte 1 : ÉVALUATIONS -----
    QVBoxLayout *l = ui->layoutCarteEvaluations;
    viderLayoutEvaluation(l);
    l->addWidget(statTitre(QString::fromUtf8("Évaluations")));

    auto *total = new QLabel(QString::number(s.total));
    total->setAlignment(Qt::AlignCenter);
    total->setStyleSheet(evalStyle("color:#18D9EF; font-size:34px; font-weight:bold;"));
    l->addWidget(total);

    l->addWidget(statLigne("Ce mois", s.totalCeMois, s.total, "#18D9EF",
                           QString::number(s.totalCeMois)));
    l->addWidget(statLigne("Alertes (< 10)", s.tranches[3], s.total, "#e2574c",
                           QString::number(s.tranches[3])));
    l->addWidget(statLigne(QString::fromUtf8("Équipes évaluées"), s.equipesEvaluees, s.totalEquipes, "#18D9EF",
                           QString("%1 / %2").arg(s.equipesEvaluees).arg(s.totalEquipes)));
    l->addWidget(statLigne(QString::fromUtf8("Évaluateurs"), s.evaluateurs, s.totalEmployes, "#18D9EF",
                           QString("%1 / %2").arg(s.evaluateurs).arg(s.totalEmployes)));

    auto *moyenne = statTexte(QString::fromUtf8("Moyenne générale : %1 / 20   %2")
                                  .arg(QString::number(s.moyenne, 'f', 1), EvaluationModel::etoiles(s.moyenne)),
                              "color:#DCE7F4; font-size:12px; padding-top:4px;");
    moyenne->setAlignment(Qt::AlignCenter);
    l->addWidget(moyenne);
    l->addStretch();

    // ----- Cartes 2, 3 et 4 -----
    majGraphiqueBarresEvaluation(s);
    majGraphiqueDonutEvaluation(s);
    majDernieresEvaluations();
}

// Carte 2 : NOTES DES ÉQUIPES (TOP 5) — barres horizontales
void EvaluationsWindow::majGraphiqueBarresEvaluation(const StatistiquesEvaluation &s)
{
    QVBoxLayout *l = ui->layoutCarteTop5;
    viderLayoutEvaluation(l);
    l->addWidget(statTitre(QString::fromUtf8("Notes des équipes (top 5)")));

    const int nb = std::min(5, static_cast<int>(s.noteParEquipe.size()));
    if (nb == 0)
        l->addWidget(statTexte(QString::fromUtf8("Aucune équipe évaluée."), "color:#7D8BA3; font-size:12px;"));

    for (int i = 0; i < nb; ++i) {
        QString nom = s.noteParEquipe[i].first;
        if (nom.length() > 14)
            nom = nom.left(13) + QString::fromUtf8("…");
        const double note = s.noteParEquipe[i].second;
        l->addWidget(statLigne(nom, qRound(note * 10), qRound(Evaluation::NOTE_MAX * 10),
                               note < EvaluationModel::SEUIL_ALERTE ? "#e2574c" : "#18D9EF",
                               QString::number(note, 'f', 1)));
    }
    l->addStretch();
}

// Carte 3 : RÉPARTITION DES NOTES — donut + légende à droite
void EvaluationsWindow::majGraphiqueDonutEvaluation(const StatistiquesEvaluation &s)
{
    QVBoxLayout *l = ui->layoutCarteRepartition;
    viderLayoutEvaluation(l);
    l->addWidget(statTitre(QString::fromUtf8("Répartition des notes")));

    struct Tranche { QString nom; QString detail; QString couleur; int nb; };
    const QList<Tranche> tranches = {
        {QString::fromUtf8("Excellent"), QString::fromUtf8("note ≥ 16"),     "#67F0B5", s.tranches[0]},
        {QString::fromUtf8("Très bien"), QString::fromUtf8("14 ≤ note < 16"), "#18D9EF", s.tranches[1]},
        {QString::fromUtf8("Passable"),  QString::fromUtf8("10 ≤ note < 14"), "#f5c242", s.tranches[2]},
        {QString::fromUtf8("Faible"),    QString::fromUtf8("note < 10"),      "#e2574c", s.tranches[3]},
    };

    // Donut (QtCharts) avec le total au centre
    auto *donut = new QPieSeries;
    donut->setHoleSize(0.62);
    donut->setPieSize(0.95);
    for (const Tranche &tr : tranches) {
        if (tr.nb > 0) {
            QPieSlice *part = donut->append(tr.nom, tr.nb);
            part->setColor(QColor(tr.couleur));
            part->setBorderColor(QColor(m_modeClair ? "#FFFFFF" : "#091522"));
            part->setBorderWidth(2);
        }
    }
    if (s.total == 0) {
        QPieSlice *vide = donut->append(QString(), 1);
        vide->setColor(QColor("#15283B"));
        vide->setBorderColor(QColor(m_modeClair ? "#FFFFFF" : "#091522"));
    }
    QChart *chart = evalNouveauGraphique();
    chart->setAnimationOptions(QChart::NoAnimation);
    chart->addSeries(donut);

    auto *zone = new QWidget;
    zone->setFixedSize(124, 124);
    auto *grille = new QGridLayout(zone);
    grille->setContentsMargins(0, 0, 0, 0);
    auto *vue = new ChartView;
    vue->setChart(chart);
    grille->addWidget(vue, 0, 0);
    auto *centre = new QLabel(QString("<div align='center'><span style='font-size:22px; font-weight:700;'>%1</span></div>")
                                  .arg(s.total));
    centre->setAlignment(Qt::AlignCenter);
    centre->setAttribute(Qt::WA_TransparentForMouseEvents);
    grille->addWidget(centre, 0, 0, Qt::AlignCenter);

    // Légende : « ● Excellent : 3 » dans la couleur de la tranche
    auto *legende = new QVBoxLayout;
    legende->setSpacing(8);
    legende->addStretch();
    for (const Tranche &tr : tranches) {
        auto *ligne = new QLabel(QString::fromUtf8("● %1 : %2").arg(tr.nom).arg(tr.nb));
        ligne->setStyleSheet(evalStyle(QString("color:%1; font-size:12px;").arg(tr.couleur)));
        ligne->setToolTip(tr.detail);
        legende->addWidget(ligne);
    }
    legende->addStretch();

    auto *h = new QHBoxLayout;
    h->setSpacing(10);
    h->addWidget(zone);
    h->addLayout(legende, 1);
    l->addLayout(h);
    l->addStretch();
}

// Carte 4 : DERNIÈRES ÉVALUATIONS
void EvaluationsWindow::majDernieresEvaluations()
{
    QVBoxLayout *l = ui->layoutCarteRecentes;
    viderLayoutEvaluation(l);
    l->addWidget(statTitre(QString::fromUtf8("Dernières évaluations")));

    const QList<ResumeEvaluation> recentes = Evtmp.dernieres(3);
    if (recentes.isEmpty())
        l->addWidget(statTexte(QString::fromUtf8("Aucune évaluation pour le moment."), "color:#7D8BA3; font-size:12px;"));

    for (const ResumeEvaluation &r : recentes) {
        auto *ligne = new QWidget;
        auto *h = new QHBoxLayout(ligne);
        h->setContentsMargins(0, 0, 0, 0);
        h->setSpacing(10);
        h->addWidget(evalIconeCarree(QString::fromUtf8("📋"), "rgba(24,217,239,0.18)", 32));

        auto *textes = new QVBoxLayout;
        textes->setSpacing(1);
        auto *nom = new QLabel(r.id + (r.nom.isEmpty() ? QString() : QString::fromUtf8(" · ") + r.nom));
        nom->setStyleSheet("font-weight:600; font-size:12px;");
        auto *detail = new QLabel(QString::fromUtf8("%1 · %2 équipe(s) · %3")
                                      .arg(evalOuTiret(r.type)).arg(r.nbEquipes).arg(ilYAEvaluation(r.date)));
        detail->setProperty("role", "muted");
        detail->setWordWrap(true);
        textes->addWidget(nom);
        textes->addWidget(detail);

        auto *note = new QLabel(QString("<span style='color:%1;'>★</span> <b>%2</b>")
                                    .arg(r.note < EvaluationModel::SEUIL_ALERTE ? (m_modeClair ? "#C0392B" : "#ff8a8a")
                                                                                : (m_modeClair ? "#182433" : "#FFFFFF"),
                                         QString::number(r.note, 'f', 1)));

        h->addLayout(textes, 1);
        h->addWidget(note);
        l->addWidget(ligne);
    }
    l->addStretch();
}

// ===========================================================================
//  Export PDF : même thème sombre que l'interface (dessin avec QPainter)
//  fond #081522 · « DEVENA » cyan · titre centré · tableau sombre · pied cyan
// ===========================================================================
namespace {

const QColor PDF_FOND("#081522");
const QColor PDF_CARTE("#091522");
const QColor PDF_LIGNE1("#081421");
const QColor PDF_LIGNE2("#0B1828");
const QColor PDF_BORD("#1A3046");
const QColor PDF_CYAN("#18D9EF");
const QColor PDF_TEXTE("#EAF2FF");
const QColor PDF_MUET("#7D8BA3");
const QColor PDF_ROUGE("#FF8C99");
const QColor PDF_ALERTE("#3A1C24");

QFont pdfPolice(int pixels, bool gras = false)
{
    QFont f("Segoe UI");
    f.setPixelSize(pixels);
    f.setBold(gras);
    return f;
}

// Fond sombre de la page + en-tête « DEVENA » + titre centré.
// Renvoie la position Y où le contenu peut commencer.
int pdfEntete(QPainter &p, const QRect &page, const QString &titre, const QString &sousTitre)
{
    p.fillRect(page, PDF_FOND);

    p.setPen(PDF_CYAN);
    p.setFont(pdfPolice(30, true));
    p.drawText(QRect(40, 26, 400, 42), Qt::AlignLeft | Qt::AlignVCenter, "DEVENA");

    p.setPen(PDF_MUET);
    p.setFont(pdfPolice(11));
    p.drawText(QRect(40, 66, 400, 18), Qt::AlignLeft | Qt::AlignVCenter,
               QString::fromUtf8("Connecter les talents, construire l'avenir"));
    p.drawText(QRect(page.width() - 440, 66, 400, 18), Qt::AlignRight | Qt::AlignVCenter,
               QString::fromUtf8("Généré le ") + QDateTime::currentDateTime().toString("dd/MM/yyyy à HH:mm"));

    p.setPen(QPen(PDF_BORD, 1));
    p.drawLine(40, 96, page.width() - 40, 96);

    p.setPen(PDF_CYAN);
    p.setFont(pdfPolice(20, true));
    p.drawText(QRect(40, 112, page.width() - 80, 32), Qt::AlignCenter, titre.toUpper());

    if (!sousTitre.isEmpty()) {
        p.setPen(PDF_MUET);
        p.setFont(pdfPolice(12));
        p.drawText(QRect(40, 146, page.width() - 80, 20), Qt::AlignCenter, sousTitre);
    }
    return 184;
}

// Pied de page cyan centré + numéro de page
void pdfPied(QPainter &p, const QRect &page, int numero)
{
    p.setPen(QPen(PDF_BORD, 1));
    p.drawLine(40, page.height() - 48, page.width() - 40, page.height() - 48);

    p.setPen(PDF_CYAN);
    p.setFont(pdfPolice(11, true));
    p.drawText(QRect(40, page.height() - 42, page.width() - 80, 24), Qt::AlignCenter,
               QString::fromUtf8("Devena — Hack today · Build tomorrow"));

    p.setPen(PDF_MUET);
    p.setFont(pdfPolice(10));
    p.drawText(QRect(40, page.height() - 42, page.width() - 80, 24), Qt::AlignRight | Qt::AlignVCenter,
               QString("Page %1").arg(numero));
}

} // namespace

QString EvaluationsWindow::choisirCheminPdfEvaluation(const QString &nomParDefaut)
{
    const QString dossier = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    QString chemin = QFileDialog::getSaveFileName(this, "Enregistrer le PDF",
                                                  QDir(dossier).filePath(nomParDefaut),
                                                  "Fichiers PDF (*.pdf)");
    if (!chemin.isEmpty() && !chemin.endsWith(".pdf", Qt::CaseInsensitive))
        chemin += ".pdf";
    return chemin;
}

void EvaluationsWindow::proposerOuvrirPdfEvaluation(const QString &chemin)
{
    if (QMessageBox::question(this, "Export PDF",
            QString::fromUtf8("PDF enregistré :\n%1\n\nVoulez-vous l'ouvrir ?").arg(chemin)) == QMessageBox::Yes)
        QDesktopServices::openUrl(QUrl::fromLocalFile(chemin));
}

// PDF « liste » (A4 paysage) : utilisé pour la liste et pour les alertes
bool EvaluationsWindow::exporterListePdfEvaluation(const QString &titre, const QList<ResumeEvaluation> &lignes,
                                            const QString &nomParDefaut)
{
    const QString chemin = choisirCheminPdfEvaluation(nomParDefaut);
    if (chemin.isEmpty())
        return false;

    QPdfWriter writer(chemin);
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setPageOrientation(QPageLayout::Landscape);
    writer.setPageMargins(QMarginsF(0, 0, 0, 0));
    writer.setResolution(96);
    writer.setTitle("Devena - Evaluations");
    writer.setCreator("Devena");

    QPainter p(&writer);
    if (!p.isActive()) {
        QMessageBox::critical(this, "Export PDF", QString::fromUtf8("Impossible de créer le PDF."));
        return false;
    }
    p.setRenderHint(QPainter::Antialiasing);
    const QRect page(0, 0, writer.width(), writer.height());

    double somme = 0;
    for (const ResumeEvaluation &r : lignes)
        somme += r.note;
    const double moyenne = lignes.isEmpty() ? 0.0 : somme / lignes.size();

    int numero = 1;
    int y = pdfEntete(p, page, titre,
                      QString::fromUtf8("%1 évaluation(s)  ·  Note moyenne : %2 / 20")
                          .arg(lignes.size()).arg(QString::number(moyenne, 'f', 1)));

    // ----- Colonnes du tableau (la remarque prend la place restante) -----
    struct Colonne { QString titre; int largeur; };
    QList<Colonne> colonnes = {
        {"ID", 70}, {"Nom", 150}, {QString::fromUtf8("Type d'évaluation"), 140}, {"Note / 20", 100},
        {"Remarque", 0}, {QString::fromUtf8("Date d'évaluation"), 130}, {QString::fromUtf8("Équipes"), 80}
    };
    const int gauche = 40;
    const int largeurTotale = page.width() - 80;
    int fixe = 0;
    for (const Colonne &c : colonnes)
        fixe += c.largeur;
    colonnes[4].largeur = largeurTotale - fixe;

    const int hEntete = 34;
    const int hLigne  = 30;

    auto dessinerEnteteTableau = [&](int yy) {
        p.setPen(QPen(PDF_BORD, 1));
        p.setBrush(PDF_CARTE);
        p.drawRect(gauche, yy, largeurTotale, hEntete);
        p.setPen(PDF_CYAN);
        p.setFont(pdfPolice(12, true));
        int x = gauche;
        for (const Colonne &c : colonnes) {
            p.drawText(QRect(x + 10, yy, c.largeur - 20, hEntete), Qt::AlignLeft | Qt::AlignVCenter, c.titre);
            x += c.largeur;
        }
    };

    dessinerEnteteTableau(y);
    y += hEntete;

    for (int i = 0; i < lignes.size(); ++i) {
        // Nouvelle page si on arrive en bas (le fond sombre est redessiné)
        if (y + hLigne > page.height() - 70) {
            pdfPied(p, page, numero);
            writer.newPage();
            ++numero;
            p.fillRect(page, PDF_FOND);
            y = 40;
            dessinerEnteteTableau(y);
            y += hEntete;
        }

        const ResumeEvaluation &r = lignes[i];
        const bool alerte = r.note < EvaluationModel::SEUIL_ALERTE;

        p.setPen(Qt::NoPen);
        p.setBrush(alerte ? PDF_ALERTE : (i % 2 ? PDF_LIGNE2 : PDF_LIGNE1));
        p.drawRect(gauche, y, largeurTotale, hLigne);
        p.setPen(QPen(PDF_BORD, 1));
        p.drawLine(gauche, y + hLigne, gauche + largeurTotale, y + hLigne);

        const QStringList valeurs = {
            r.id, evalOuTiret(r.nom), evalOuTiret(r.type), QString::number(r.note, 'f', 1),
            r.remarque, evalDate(r.date), QString::number(r.nbEquipes)
        };
        int x = gauche;
        for (int c = 0; c < colonnes.size(); ++c) {
            const bool gras = (c == 0 || c == 3);
            p.setFont(pdfPolice(11, gras));
            p.setPen(c == 0 ? PDF_CYAN : (c == 3 && alerte ? PDF_ROUGE : PDF_TEXTE));
            const QRect cellule(x + 10, y, colonnes[c].largeur - 20, hLigne);
            p.drawText(cellule, Qt::AlignLeft | Qt::AlignVCenter,
                       QFontMetrics(p.font()).elidedText(valeurs[c], Qt::ElideRight, cellule.width()));
            x += colonnes[c].largeur;
        }
        y += hLigne;
    }

    if (y + 30 < page.height() - 60) {
        p.setPen(PDF_MUET);
        p.setFont(pdfPolice(10));
        p.drawText(QRect(gauche, y + 8, largeurTotale, 20), Qt::AlignLeft | Qt::AlignVCenter,
                   QString::fromUtf8("Lignes en rouge : note inférieure à 10/20."));
    }
    pdfPied(p, page, numero);
    p.end();

    proposerOuvrirPdfEvaluation(chemin);
    return true;
}

void EvaluationsWindow::exporterEvaluationsPdf()
{
    const QList<ResumeEvaluation> lignes =
        Evtmp.lister(ui->leRecherche->text(), ui->cbTri->currentIndex(), debutPeriodeEvaluation());
    if (lignes.isEmpty()) {
        QMessageBox::information(this, "Export PDF", QString::fromUtf8("Aucune évaluation à exporter."));
        return;
    }
    const QString titre = QString::fromUtf8("Liste des évaluations — %1").arg(ui->cbPeriode->currentText());
    exporterListePdfEvaluation(titre, lignes,
                               QString("evaluations_%1.pdf").arg(QDate::currentDate().toString("yyyyMMdd")));
}

void EvaluationsWindow::exporterAlertesPdf()
{
    QList<ResumeEvaluation> faibles;
    for (const ResumeEvaluation &r : Evtmp.lister(QString(), 2, QDate()))   // tri par note croissante
        if (r.note < EvaluationModel::SEUIL_ALERTE)
            faibles.append(r);
    if (faibles.isEmpty())
        return;
    exporterListePdfEvaluation(QString::fromUtf8("Évaluations à surveiller (note < 10/20)"), faibles,
                               QString("alertes_%1.pdf").arg(QDate::currentDate().toString("yyyyMMdd")));
}

// PDF « fiche » (A4 portrait) d'une seule évaluation
void EvaluationsWindow::exporterFicheEvaluationPdf()
{
    const QString id = idEvaluationSelectionnee();
    if (id.isEmpty())
        return;

    ResumeEvaluation r;
    bool trouve = false;
    for (const ResumeEvaluation &x : Evtmp.lister(QString(), 0, QDate()))
        if (x.id == id) { r = x; trouve = true; break; }
    if (!trouve)
        return;

    const QString chemin = choisirCheminPdfEvaluation(QString("fiche_evaluation_%1.pdf").arg(r.id));
    if (chemin.isEmpty())
        return;

    QPdfWriter writer(chemin);
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setPageOrientation(QPageLayout::Portrait);
    writer.setPageMargins(QMarginsF(0, 0, 0, 0));
    writer.setResolution(96);
    writer.setTitle("Devena - Fiche d'evaluation");
    writer.setCreator("Devena");

    QPainter p(&writer);
    if (!p.isActive()) {
        QMessageBox::critical(this, "Export PDF", QString::fromUtf8("Impossible de créer le PDF."));
        return;
    }
    p.setRenderHint(QPainter::Antialiasing);
    const QRect page(0, 0, writer.width(), writer.height());
    const bool alerte = r.note < EvaluationModel::SEUIL_ALERTE;

    int y = pdfEntete(p, page, QString::fromUtf8("Fiche d'évaluation"), QString());

    // Grand titre : « EV05 — Jury Web »
    p.setPen(PDF_TEXTE);
    p.setFont(pdfPolice(28, true));
    p.drawText(QRect(40, y - 20, page.width() - 80, 48), Qt::AlignCenter,
               r.id + QString::fromUtf8(" — ") + evalOuTiret(r.nom));
    y += 50;

    // Tableau à deux colonnes : libellé (cyan) | valeur
    struct Ligne { QString libelle; QString valeur; QColor couleur; bool gras; };
    const QList<Ligne> infos = {
        {"Identifiant",                              r.id,                 PDF_CYAN,  true},
        {QString::fromUtf8("Type d'évaluation"),     evalOuTiret(r.type),  PDF_TEXTE, false},
        {QString::fromUtf8("Date d'évaluation"),     evalDate(r.date),     PDF_TEXTE, false},
        {"Note",
         QString("%1 / 20   %2").arg(QString::number(r.note, 'f', 1), EvaluationModel::etoiles(r.note)),
         alerte ? PDF_ROUGE : PDF_TEXTE, true},
        {QString::fromUtf8("Équipes évaluées"),      QString::number(r.nbEquipes), PDF_TEXTE, false},
        {"Remarque",                                 r.remarque,           PDF_TEXTE, false},
    };

    const int gauche  = 60;
    const int largeur = page.width() - 120;
    const int colLib  = 200;
    for (const Ligne &ligne : infos) {
        const QFont policeValeur = pdfPolice(13, ligne.gras);
        const QRect zoneValeur(gauche + colLib + 14, 0, largeur - colLib - 28, 2000);
        const int h = qMax(42, QFontMetrics(policeValeur).boundingRect(zoneValeur, Qt::TextWordWrap,
                                                                        ligne.valeur).height() + 20);

        p.setPen(QPen(PDF_BORD, 1));
        p.setBrush(PDF_CARTE);
        p.drawRect(gauche, y, colLib, h);
        p.setBrush(PDF_LIGNE1);
        p.drawRect(gauche + colLib, y, largeur - colLib, h);

        p.setPen(PDF_CYAN);
        p.setFont(pdfPolice(13, true));
        p.drawText(QRect(gauche + 14, y, colLib - 28, h), Qt::AlignLeft | Qt::AlignVCenter, ligne.libelle);

        p.setPen(ligne.couleur);
        p.setFont(policeValeur);
        p.drawText(QRect(gauche + colLib + 14, y, largeur - colLib - 28, h),
                   Qt::AlignLeft | Qt::AlignVCenter | Qt::TextWordWrap, ligne.valeur);
        y += h;
    }

    if (alerte) {
        y += 24;
        const QRect boite(gauche, y, largeur, 56);
        p.setPen(QPen(QColor("#C44858"), 1));
        p.setBrush(QColor("#421F28"));
        p.drawRoundedRect(boite, 8, 8);
        p.setPen(PDF_ROUGE);
        p.setFont(pdfPolice(13, true));
        p.drawText(boite.adjusted(16, 0, -16, 0), Qt::AlignLeft | Qt::AlignVCenter | Qt::TextWordWrap,
                   QString::fromUtf8("⚠  Alerte : note inférieure à 10/20, un accompagnement est recommandé."));
    }

    pdfPied(p, page, 1);
    p.end();
    proposerOuvrirPdfEvaluation(chemin);
}

// ===========================================================================
//  MÉTIER FLYER : affiche PNG d'une évaluation ou du podium des gagnants
//  - les données viennent de la classe Evaluation (chargerParId, podium)
//  - le dessin est fait avec QPainter sur une QImage (même style que le badge
//    du module Équipes : fond #081522, cadre cyan, logo « ◆ Devena »)
//  - aucune modification de la base (lecture seule)
// ===========================================================================
namespace {

const int    FLYER_LARGEUR = 800;
const int    FLYER_HAUTEUR = 1000;
const QColor FLYER_FOND("#081522");
const QColor FLYER_CARTE("#091522");
const QColor FLYER_BORD("#1C3045");
const QColor FLYER_CYAN("#18D9EF");
const QColor FLYER_BLANC("#FFFFFF");
const QColor FLYER_MUET("#7D8BA3");
const QColor FLYER_ROUGE("#FF8C99");

// Police « Segoe UI » avec une taille en pixels (même rendu sur tous les écrans)
QFont flyerPolice(int pixels, bool gras = false)
{
    QFont f("Segoe UI");
    f.setPixelSize(pixels);
    f.setBold(gras);
    return f;
}

// Badge selon la note : mêmes tranches que le graphique « Répartition des notes »
struct BadgeNote { QString texte; QColor fond; QColor bord; QColor encre; };

BadgeNote flyerBadge(double note)
{
    if (note >= 16) return {QString::fromUtf8("Excellent"),   QColor("#0A3A30"), QColor("#1BAA7A"), QColor("#67F0B5")};
    if (note >= 14) return {QString::fromUtf8("Très bien"),   QColor("#092A3D"), QColor("#18D9EF"), QColor("#18D9EF")};
    if (note >= 10) return {QString::fromUtf8("Passable"),    QColor("#2E2A12"), QColor("#6B5A1E"), QColor("#f5c242")};
    return                 {QString::fromUtf8("À améliorer"), QColor("#421F28"), QColor("#C44858"), QColor("#FF8C99")};
}

// Pastille arrondie avec un texte centré
void flyerPastille(QPainter &p, const QRect &zone, const QString &texte,
                   const QColor &fond, const QColor &bord, const QColor &encre)
{
    p.setPen(QPen(bord, 2));
    p.setBrush(fond);
    p.drawRoundedRect(zone, zone.height() / 2, zone.height() / 2);
    p.setPen(encre);
    p.drawText(zone, Qt::AlignCenter, texte);
}

// Fond + cadre cyan + logo Devena en haut. Renvoie la position Y sous l'en-tête.
int flyerEntete(QPainter &p)
{
    p.setPen(QPen(FLYER_CYAN, 4));
    p.setBrush(FLYER_FOND);
    p.drawRoundedRect(QRectF(8, 8, FLYER_LARGEUR - 16, FLYER_HAUTEUR - 16), 28, 28);

    p.setPen(FLYER_CYAN);
    p.setFont(flyerPolice(54, true));
    p.drawText(QRect(60, 50, 680, 70), Qt::AlignLeft | Qt::AlignVCenter, QString::fromUtf8("◆ Devena"));

    p.setPen(FLYER_MUET);
    p.setFont(flyerPolice(20));
    p.drawText(QRect(64, 120, 680, 30), Qt::AlignLeft | Qt::AlignVCenter,
               QString::fromUtf8("Hack today · Build tomorrow"));

    p.setPen(QPen(FLYER_BORD, 2));
    p.drawLine(60, 175, FLYER_LARGEUR - 60, 175);
    return 175;
}

// Pied de page : texte aligné à droite en bas du flyer
void flyerPied(QPainter &p, const QString &texte)
{
    p.setPen(FLYER_MUET);
    p.setFont(flyerPolice(18));
    p.drawText(QRect(60, FLYER_HAUTEUR - 90, 680, 40), Qt::AlignRight | Qt::AlignVCenter, texte);
}

} // namespace

// ---------------------------------------------------------------------------
//  Flyer d'une évaluation : logo, nom, ID, type, note (étoiles + badge), date
// ---------------------------------------------------------------------------
QImage EvaluationsWindow::creerFlyerEvaluation(const Evaluation &e) const
{
    QImage image(FLYER_LARGEUR, FLYER_HAUTEUR, QImage::Format_ARGB32);
    image.fill(QColor("#050B14"));

    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::TextAntialiasing);

    int y = flyerEntete(p);

    // ----- Titre : nom du jury -----
    p.setPen(FLYER_MUET);
    p.setFont(flyerPolice(22));
    p.drawText(QRect(60, y + 30, 680, 34), Qt::AlignLeft | Qt::AlignVCenter,
               QString::fromUtf8("Résultat de l'évaluation"));

    const QString nom = !e.getNom().trimmed().isEmpty()  ? e.getNom()
                      : !e.getType().trimmed().isEmpty() ? "Jury " + e.getType()
                      : QString::fromUtf8("Évaluation");
    const QFont policeNom = flyerPolice(56, true);
    p.setFont(policeNom);
    p.setPen(FLYER_BLANC);
    p.drawText(QRect(60, y + 68, 680, 80), Qt::AlignLeft | Qt::AlignVCenter,
               QFontMetrics(policeNom).elidedText(nom, Qt::ElideRight, 680));

    // ----- Pastilles : ID et type d'évaluation -----
    const QFont policePastille = flyerPolice(22, true);
    p.setFont(policePastille);
    const QFontMetrics fm(policePastille);
    const QStringList pastilles = {
        "ID : " + e.getId(),
        "Type : " + (e.getType().trimmed().isEmpty() ? QString::fromUtf8("—") : e.getType())
    };
    int x = 60;
    const int yPastilles = y + 170;
    for (const QString &texte : pastilles) {
        const int largeur = fm.horizontalAdvance(texte) + 44;
        flyerPastille(p, QRect(x, yPastilles, largeur, 50), texte,
                      QColor("#092A3D"), FLYER_CYAN, FLYER_CYAN);
        x += largeur + 16;
    }

    // ----- Carte de la note -----
    const QRect carte(60, yPastilles + 95, 680, 400);
    p.setPen(QPen(FLYER_BORD, 2));
    p.setBrush(FLYER_CARTE);
    p.drawRoundedRect(carte, 22, 22);

    const double note   = e.getNote();
    const bool   alerte = note < EvaluationModel::SEUIL_ALERTE;

    // Note en grand : « 16.5 » + « / 20 » plus petit, centrés ensemble
    const QString valeur = QString::number(note, 'f', 1);
    const QString surVingt = " / 20";
    const QFont policeNote = flyerPolice(120, true);
    const QFont policeSur  = flyerPolice(40);
    const int largeurNote  = QFontMetrics(policeNote).horizontalAdvance(valeur);
    const int largeurSur   = QFontMetrics(policeSur).horizontalAdvance(surVingt);
    const int xNote        = carte.center().x() - (largeurNote + largeurSur) / 2;
    const int ligneBase    = carte.top() + 165;

    p.setPen(alerte ? FLYER_ROUGE : FLYER_BLANC);
    p.setFont(policeNote);
    p.drawText(QPoint(xNote, ligneBase), valeur);
    p.setPen(FLYER_MUET);
    p.setFont(policeSur);
    p.drawText(QPoint(xNote + largeurNote, ligneBase), surVingt);

    // Étoiles blanches (rouges si alerte)
    QFont policeEtoiles = flyerPolice(64);
    policeEtoiles.setLetterSpacing(QFont::AbsoluteSpacing, 10);
    p.setFont(policeEtoiles);
    p.setPen(alerte ? FLYER_ROUGE : FLYER_BLANC);
    p.drawText(QRect(carte.left(), carte.top() + 190, carte.width(), 90), Qt::AlignCenter,
               EvaluationModel::etoiles(note));

    // Badge (Excellent / Très bien / Passable / À améliorer)
    const BadgeNote badge = flyerBadge(note);
    const QFont policeBadge = flyerPolice(26, true);
    p.setFont(policeBadge);
    const int largeurBadge = QFontMetrics(policeBadge).horizontalAdvance(badge.texte) + 70;
    flyerPastille(p, QRect(carte.center().x() - largeurBadge / 2, carte.top() + 300, largeurBadge, 58),
                  badge.texte, badge.fond, badge.bord, badge.encre);

    // ----- Pied : date de l'évaluation -----
    flyerPied(p, QString::fromUtf8("Date d'évaluation : ") + evalDate(e.getDateEvaluation()));

    p.end();
    return image;
}

// ---------------------------------------------------------------------------
//  Flyer des gagnants : podium des 3 meilleures équipes (1er au centre)
// ---------------------------------------------------------------------------
QImage EvaluationsWindow::creerFlyerGagnants(const QList<LignePodium> &podium) const
{
    QImage image(FLYER_LARGEUR, FLYER_HAUTEUR, QImage::Format_ARGB32);
    image.fill(QColor("#050B14"));

    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::TextAntialiasing);

    const int y = flyerEntete(p);

    p.setPen(FLYER_BLANC);
    p.setFont(flyerPolice(46, true));
    p.drawText(QRect(40, y + 35, 720, 70), Qt::AlignCenter, QString::fromUtf8("Les gagnants du hackathon"));
    p.setPen(FLYER_MUET);
    p.setFont(flyerPolice(22));
    p.drawText(QRect(40, y + 105, 720, 34), Qt::AlignCenter,
               QString::fromUtf8("Classement selon la note attribuée par le jury"));

    // Place 1 au centre (la plus haute), place 2 à gauche, place 3 à droite
    const int    sol          = 820;
    const int    centres[3]   = {400, 170, 630};
    const int    hauteurs[3]  = {300, 220, 160};
    const QColor medailles[3] = {QColor("#f5c242"), QColor("#C0C8D2"), QColor("#CD7F32")};

    for (int i = 0; i < podium.size() && i < 3; ++i) {
        const LignePodium &ligne = podium[i];
        const int cx = centres[i];
        const QRect bloc(cx - 105, sol - hauteurs[i], 210, hauteurs[i]);

        // Marche du podium
        p.setPen(QPen(i == 0 ? FLYER_CYAN : QColor("#243A52"), 2));
        p.setBrush(i == 0 ? QColor("#092A3D") : QColor("#10283D"));
        p.drawRoundedRect(bloc, 14, 14);

        // Médaille (cercle or / argent / bronze avec le rang)
        const QRect medaille(cx - 42, bloc.top() + 28, 84, 84);
        p.setPen(Qt::NoPen);
        p.setBrush(medailles[i]);
        p.drawEllipse(medaille);
        p.setPen(QColor("#03212A"));
        p.setFont(flyerPolice(44, true));
        p.drawText(medaille, Qt::AlignCenter, QString::number(i + 1));

        // Nom de l'équipe au-dessus de la marche
        const QFont policeEquipe = flyerPolice(i == 0 ? 32 : 26, true);
        p.setFont(policeEquipe);
        p.setPen(FLYER_BLANC);
        p.drawText(QRect(cx - 120, bloc.top() - 100, 240, 46), Qt::AlignCenter,
                   QFontMetrics(policeEquipe).elidedText(ligne.equipe, Qt::ElideRight, 236));

        // Note et jury
        const QFont policeDetail = flyerPolice(19);
        p.setFont(policeDetail);
        p.setPen(FLYER_MUET);
        const QString detail = QString("%1 / 20 · %2").arg(QString::number(ligne.note, 'f', 1), ligne.jury);
        p.drawText(QRect(cx - 120, bloc.top() - 54, 240, 34), Qt::AlignCenter,
                   QFontMetrics(policeDetail).elidedText(detail, Qt::ElideRight, 236));
    }

    // Sol du podium + message
    p.setPen(QPen(FLYER_BORD, 3));
    p.drawLine(60, sol, FLYER_LARGEUR - 60, sol);

    p.setPen(QColor("#DCE7F4"));
    p.setFont(flyerPolice(26, true));
    p.drawText(QRect(40, sol + 25, 720, 44), Qt::AlignCenter,
               QString::fromUtf8("Félicitations à toutes les équipes !"));

    flyerPied(p, QString::fromUtf8("Généré le ") + QDate::currentDate().toString("dd/MM/yyyy"));

    p.end();
    return image;
}

// ---------------------------------------------------------------------------
//  Aperçu du flyer + bouton « Enregistrer en PNG »
// ---------------------------------------------------------------------------
void EvaluationsWindow::afficherApercuFlyer(const QImage &flyer, const QString &nomParDefaut)
{
    QDialog dialog(this);
    dialog.setWindowTitle(QString::fromUtf8("Aperçu du flyer"));

    auto *v = new QVBoxLayout(&dialog);
    auto *apercu = new QLabel;
    apercu->setAlignment(Qt::AlignCenter);
    apercu->setPixmap(QPixmap::fromImage(flyer).scaled(480, 600, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    v->addWidget(apercu);

    auto *boutons = new QHBoxLayout;
    auto *btnFermer = new QPushButton("Fermer");
    btnFermer->setProperty("role", "secondary");
    auto *btnPng = new QPushButton(QString::fromUtf8("💾 Enregistrer en PNG"));
    btnPng->setProperty("role", "primary");
    boutons->addStretch();
    boutons->addWidget(btnFermer);
    boutons->addWidget(btnPng);
    v->addLayout(boutons);

    connect(btnFermer, &QPushButton::clicked, &dialog, &QDialog::reject);
    connect(btnPng, &QPushButton::clicked, &dialog, [&dialog, &flyer, &nomParDefaut] {
        const QString dossier = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
        QString chemin = QFileDialog::getSaveFileName(&dialog, "Enregistrer le flyer",
                                                      QDir(dossier).filePath(nomParDefaut),
                                                      "Images PNG (*.png)");
        if (chemin.isEmpty())
            return;
        if (!chemin.endsWith(".png", Qt::CaseInsensitive))
            chemin += ".png";

        if (!flyer.save(chemin, "PNG")) {
            QMessageBox::critical(&dialog, "Flyer", QString::fromUtf8("Impossible d'enregistrer l'image."));
            return;
        }
        if (QMessageBox::question(&dialog, "Flyer",
                QString::fromUtf8("Flyer enregistré :\n%1\n\nVoulez-vous l'ouvrir ?").arg(chemin)) == QMessageBox::Yes)
            QDesktopServices::openUrl(QUrl::fromLocalFile(chemin));
        dialog.accept();
    });

    dialog.exec();
}

void EvaluationsWindow::ouvrirFlyerEvaluation()
{
    const QString id = idEvaluationSelectionnee();
    if (id.isEmpty()) {
        QMessageBox::information(this, "Flyer", QString::fromUtf8("Sélectionnez d'abord une évaluation dans le tableau."));
        return;
    }
    Evaluation e;
    if (!e.chargerParId(id)) {
        QMessageBox::critical(this, "Flyer", QString::fromUtf8("Évaluation introuvable.\n") + Evaluation::derniereErreur());
        return;
    }
    afficherApercuFlyer(creerFlyerEvaluation(e), QString("flyer_%1.png").arg(id));
}

void EvaluationsWindow::ouvrirFlyerGagnants()
{
    const QList<LignePodium> podium = Evaluation::podium(3);   // jointure EQUIPES + EVALUATION
    if (podium.isEmpty()) {
        QMessageBox::information(this, "Flyer", QString::fromUtf8("Aucune équipe n'est encore évaluée."));
        return;
    }
    afficherApercuFlyer(creerFlyerGagnants(podium), "flyer_gagnants.png");
}

// ===========================================================================
//  MÉTIER CHRONO : temps limité pour remplir le formulaire
//    ajout : 2 min 30   |   modification : 1 min 30
//    30 s restantes : bandeau rouge + bip   |   3 s : grands chiffres 3… 2… 1…
//    temps écoulé : le formulaire recommence depuis le début (rien n'est enregistré)
// ===========================================================================
void EvaluationsWindow::demarrerChronoEvaluation()
{
    m_dureeChrono       = m_idEvaluationEnEdition.isEmpty() ? DUREE_AJOUT : DUREE_MODIFICATION;
    m_secondesRestantes = m_dureeChrono;
    ui->barreChrono->setRange(0, m_dureeChrono);
    majAffichageChronoEvaluation();
    m_chronoEvaluation.start(1000);           // signal timeout() toutes les 1000 ms
}

void EvaluationsWindow::arreterChronoEvaluation()
{
    m_chronoEvaluation.stop();
    ui->lblAlerteChrono->hide();
}

// Slot appelé chaque seconde par le QTimer
void EvaluationsWindow::tickChronoEvaluation()
{
    --m_secondesRestantes;

    if (m_secondesRestantes <= 0) {
        tempsEcouleEvaluation();
        return;
    }
    if (m_secondesRestantes == SEUIL_CHRONO || m_secondesRestantes <= COMPTE_FINAL)
        QApplication::beep();                 // bip à 30 s, puis à 3, 2, 1

    majAffichageChronoEvaluation();
}

void EvaluationsWindow::majAffichageChronoEvaluation()
{
    const int s = m_secondesRestantes;
    const QString temps = QString("%1:%2").arg(s / 60, 2, 10, QChar('0')).arg(s % 60, 2, 10, QChar('0'));
    ui->barreChrono->setValue(s);

    if (s > SEUIL_CHRONO) {
        // Temps normal : chrono cyan
        ui->lblChrono->setText(QString::fromUtf8("⏱ ") + temps);
        ui->lblChrono->setStyleSheet(evalStyle("color:#18D9EF; font-size:22px; font-weight:bold;"));
        ui->barreChrono->setStyleSheet(QString());
        ui->lblAlerteChrono->hide();
    } else {
        const QString bandeau = "background:#421F28; color:#FF8C99; border:1px solid #C44858;"
                                "border-radius:8px; padding:8px; font-weight:bold;";
        ui->barreChrono->setStyleSheet("QProgressBar::chunk { background:#C44858; border-radius:4px; }");
        ui->lblAlerteChrono->setStyleSheet(evalStyle(bandeau));
        ui->lblAlerteChrono->show();

        if (s > COMPTE_FINAL) {
            // 30 dernières secondes : rouge qui clignote (une seconde sur deux)
            ui->lblChrono->setText(QString::fromUtf8("⏱ ") + temps);
            ui->lblChrono->setStyleSheet(evalStyle(QString("color:%1; font-size:22px; font-weight:bold;")
                                                       .arg(s % 2 == 0 ? "#FF8C99" : "#5A2733")));
            ui->lblAlerteChrono->setText(QString::fromUtf8("⚠  Plus que %1 secondes ! Dépêchez-vous d'enregistrer.").arg(s));
        } else {
            // 3 dernières secondes : grands chiffres 3… 2… 1…
            ui->lblChrono->setText(QString::number(s));
            ui->lblChrono->setStyleSheet(evalStyle("color:#FF8C99; font-size:54px; font-weight:bold;"));
            ui->lblAlerteChrono->setText(QString::fromUtf8("⏱  %1…").arg(s));
        }
    }
}

void EvaluationsWindow::tempsEcouleEvaluation()
{
    m_chronoEvaluation.stop();
    QApplication::beep();

    // On recommence depuis le début : rien n'est enregistré dans la base
    const QString id = m_idEvaluationEnEdition;
    if (id.isEmpty() || !chargerFormulaireModification(id))
        viderFormulaireEvaluation();          // ajout : formulaire vide

    ui->lblErreur->setText(QString::fromUtf8("⏱ Temps écoulé ! La saisie recommence depuis le début."));
    demarrerChronoEvaluation();
    ui->leNom->setFocus();
}

// ===========================================================================
//  MODE CLAIR : le bouton change le thème de toute l'application, UNE SEULE FOIS par clic
//  1) feuille de style globale : Theme::feuilleDeStyle() ou Theme::feuilleDeStyleClaire()
//  2) styles écrits dans le .ui (page Évaluation) : convertis avec Theme::versClair()
//  3) styles écrits dans le code : evalStyle() choisit la bonne version à la création
// ===========================================================================
void EvaluationsWindow::basculerModeClairEvaluation()
{
    m_modeClair = !m_modeClair;
    EvaluationModel::modeClair = m_modeClair;     // utilisé par evalStyle() et par le tableau
    m_btnModeClair->setText(m_modeClair ? QString::fromUtf8("🌙 Mode sombre")
                                        : QString::fromUtf8("☀ Mode clair"));

    // Le changement est fait juste après le clic (QTimer::singleShot 0 ms)
    QTimer::singleShot(0, this, [this] {
        setStyleSheet(m_modeClair ? EvalTheme::feuilleDeStyleClaire() : EvalTheme::feuilleDeStyle());
        appliquerThemeEvaluation();               // styles du .ui
        appliquerStylesFixesEvaluation();         // indicateur Oracle, cadres, menu, chrono
        actualiserEvaluations();                  // tableau, statistiques et donut recréés
    });
}

// Styles posés une seule fois dans le code (au démarrage) : ré-appliqués selon le thème
void EvaluationsWindow::appliquerStylesFixesEvaluation()
{
    ui->lblMode->setStyleSheet(evalStyle(estModeDemo()
        ? "color:#f5c242; font-size:12px; padding-top:8px;"
        : "color:#67F0B5; font-size:12px; padding-top:8px;"));

    // Cadres des statistiques (comme « Organigramme des équipes »)
    for (QWidget *carte : {static_cast<QWidget*>(ui->carteStatEvaluations), static_cast<QWidget*>(ui->carteStatTop5),
                           static_cast<QWidget*>(ui->carteStatRepartition), static_cast<QWidget*>(ui->carteStatRecentes)})
        carte->setStyleSheet(evalStyle(QString("QFrame#%1 { background:#091522; border:1px solid #1C3045;"
                                               " border-radius:10px; }").arg(carte->objectName())));

    if (m_menuFlyer)
        m_menuFlyer->setStyleSheet(evalStyle("QMenu { background:#091522; border:1px solid #243A52; padding:4px; }"
                                             "QMenu::item { padding:8px 18px; border-radius:6px; color:#EAF2FF; }"
                                             "QMenu::item:selected { background:#10394B; }"
                                             "QMenu::item:disabled { color:#3A4D65; }"));

    majEtoilesEvaluation(ui->dsbNote->value());
    if (m_chronoEvaluation.isActive())
        majAffichageChronoEvaluation();
}

// Styles écrits dans le .ui (sous-titre, étoile, aide…) : mémorisés au démarrage, convertis au clic
void EvaluationsWindow::appliquerThemeEvaluation()
{
    if (m_stylesUi.isEmpty()) {
        const QList<QWidget *> widgets = centralWidget()->findChildren<QWidget *>();
        for (QWidget *w : widgets) {
            // on ignore ce qui est géré par le code (tableau, cartes, chrono, étoiles, indicateur)
            if (w->styleSheet().isEmpty() || ui->tableEvaluations->isAncestorOf(w)
                || ui->carteStatEvaluations->isAncestorOf(w) || ui->carteStatTop5->isAncestorOf(w)
                || ui->carteStatRepartition->isAncestorOf(w) || ui->carteStatRecentes->isAncestorOf(w)
                || w == ui->lblMode || w == ui->lblChrono || w == ui->barreChrono
                || w == ui->lblAlerteChrono || w == ui->lblEtoilesForm)
                continue;
            m_stylesUi.append({QPointer<QWidget>(w), w->styleSheet()});
        }
    }
    for (const auto &paire : m_stylesUi)
        if (paire.first)
            paire.first->setStyleSheet(m_modeClair ? EvalTheme::versClair(paire.second) : paire.second);
}

// ===========================================================================
//  MÉTIER « AFFECTATION INTELLIGENTE » : quel jury pour quelle équipe ?
//  - les propositions sont calculées par Evaluation::proposerAffectations()
//    (SELECT sur EVALUATION et EQUIPES + algorithme de correspondance)
//  - « Appliquer » : Evaluation::appliquerAffectations() (UPDATE EQUIPES, transaction)
// ===========================================================================
void EvaluationsWindow::ouvrirAffectationEquipes()
{
    const QList<AffectationEquipe> propositions = Evaluation::proposerAffectations();
    if (propositions.isEmpty()) {
        QMessageBox::information(this, "Affectation",
            QString::fromUtf8("Aucune équipe trouvée dans la base.\n") + Evaluation::derniereErreur());
        return;
    }

    int nbChangements = 0, nbBien = 0, nbSans = 0;
    for (const AffectationEquipe &a : propositions) {
        if (a.aChanger)          ++nbChangements;
        else if (a.score > 0)    ++nbBien;
        else                     ++nbSans;
    }

    QDialog dialog(this);
    dialog.setWindowTitle(QString::fromUtf8("Affectation intelligente des équipes"));
    dialog.resize(1050, 600);
    auto *v = new QVBoxLayout(&dialog);
    v->setSpacing(10);

    auto *titre = new QLabel(QString::fromUtf8("🧠  Affectation intelligente des équipes"));
    titre->setProperty("role", "sectionTitle");
    auto *explication = new QLabel(QString::fromUtf8(
        "Pour chaque équipe, l'application compare ses compétences au domaine de chaque jury "
        "(IA, Web, IoT, Sécurité) et propose le jury le plus adapté, en répartissant les équipes "
        "équitablement entre les jurys d'un même domaine."));
    explication->setProperty("role", "muted");
    explication->setWordWrap(true);
    v->addWidget(titre);
    v->addWidget(explication);

    // ----- Tableau des propositions -----
    auto *table = new QTableWidget(propositions.size(), 6);
    table->setHorizontalHeaderLabels({QString::fromUtf8("Équipe"), QString::fromUtf8("Compétences"),
                                      "Jury actuel", QString::fromUtf8("Jury proposé"),
                                      "Correspondance", "Statut"});
    table->verticalHeader()->hide();
    table->verticalHeader()->setDefaultSectionSize(40);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setAlternatingRowColors(true);
    table->setShowGrid(false);
    table->setFocusPolicy(Qt::NoFocus);
    table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);

    const QString vert   = m_modeClair ? "#12946A" : "#67F0B5";
    const QString orange = m_modeClair ? "#B7791F" : "#f5c242";
    const QString rouge  = m_modeClair ? "#C0392B" : "#FF8C99";

    for (int i = 0; i < propositions.size(); ++i) {
        const AffectationEquipe &a = propositions[i];

        QString statut;
        QString couleurStatut;
        if (a.aChanger)          { statut = QString::fromUtf8("⚠ À changer");             couleurStatut = orange; }
        else if (a.score > 0)    { statut = QString::fromUtf8("✅ Bien affectée");         couleurStatut = vert;   }
        else                     { statut = QString::fromUtf8("— Aucune correspondance"); couleurStatut = rouge;  }

        const QString correspondance = a.score > 0
            ? QString("%1 %  (%2)").arg(a.score).arg(a.domaine)
            : QString::fromUtf8("0 %");

        const QStringList valeurs = {a.nomEquipe, a.competences, a.juryActuel, a.juryPropose,
                                     correspondance, statut};
        for (int c = 0; c < valeurs.size(); ++c) {
            auto *item = new QTableWidgetItem(valeurs[c]);
            if (c == 3 && a.aChanger)
                item->setFont([] { QFont f; f.setBold(true); return f; }());
            if (c == 4)
                item->setForeground(QColor(a.score >= 70 ? vert : a.score >= 40 ? orange : rouge));
            if (c == 5)
                item->setForeground(QColor(couleurStatut));
            table->setItem(i, c, item);
        }
    }
    v->addWidget(table, 1);

    // ----- Résumé + boutons -----
    auto *resume = new QLabel(QString::fromUtf8("%1 équipe(s) analysée(s)  ·  %2 bien affectée(s)  ·  "
                                                "%3 changement(s) proposé(s)  ·  %4 sans correspondance")
                                  .arg(propositions.size()).arg(nbBien).arg(nbChangements).arg(nbSans));
    resume->setStyleSheet(evalStyle("color:#DCE7F4; font-weight:bold;"));

    auto *btnFermer = new QPushButton("Fermer");
    btnFermer->setProperty("role", "secondary");
    auto *btnAppliquer = new QPushButton(QString::fromUtf8("Appliquer les changements (%1)").arg(nbChangements));
    btnAppliquer->setProperty("role", "primary");
    btnAppliquer->setEnabled(nbChangements > 0);

    auto *bas = new QHBoxLayout;
    bas->addWidget(resume);
    bas->addStretch();
    bas->addWidget(btnFermer);
    bas->addWidget(btnAppliquer);
    v->addLayout(bas);

    connect(btnFermer, &QPushButton::clicked, &dialog, &QDialog::reject);
    connect(btnAppliquer, &QPushButton::clicked, &dialog, [this, &dialog, &propositions, nbChangements] {
        if (QMessageBox::question(&dialog, "Affectation",
                QString::fromUtf8("Enregistrer %1 changement(s) d'affectation dans la base ?\n"
                                  "(UPDATE de la colonne ID_EVALUATION de la table EQUIPES)")
                    .arg(nbChangements)) != QMessageBox::Yes)
            return;

        if (Evaluation::appliquerAffectations(propositions)) {
            QMessageBox::information(&dialog, "Affectation",
                                     QString::fromUtf8("Affectations enregistrées dans la base."));
            dialog.accept();
            actualiserEvaluations();              // classement, colonne « Équipes », statistiques à jour
        } else {
            QMessageBox::critical(&dialog, "Affectation",
                                  QString::fromUtf8("Affectations non enregistrées (aucun changement fait).\n")
                                      + Evaluation::derniereErreur());
        }
    });

    dialog.exec();
}

// ===========================================================================
//  MÉTIER « GRILLE DE NOTATION PAR CRITÈRES » (aucun lien avec la base)
//  - le jury note 5 critères (0 à 10) avec des curseurs, chacun avec un coefficient
//  - note finale /20 = moyenne pondérée, calculée en direct
//  - graphique radar (QPolarChart) mis à jour en temps réel
//  - remarque générée automatiquement (points forts / à améliorer)
//  - modèles de grille enregistrés / chargés dans un fichier JSON (sur le PC)
// ===========================================================================
namespace {

struct CritereGrille { QString icone; QString nom; int coefficient; };

const QList<CritereGrille> &criteresGrille()
{
    static const QList<CritereGrille> liste = {
        {QString::fromUtf8("💡"), QString::fromUtf8("Innovation"),        3},
        {QString::fromUtf8("⚙"),  QString::fromUtf8("Qualité technique"), 3},
        {QString::fromUtf8("🎤"), QString::fromUtf8("Présentation"),      2},
        {QString::fromUtf8("🌍"), QString::fromUtf8("Impact"),            1},
        {QString::fromUtf8("👥"), QString::fromUtf8("Travail d'équipe"),  1}
    };
    return liste;
}

// Moyenne pondérée ramenée sur 20, arrondie à 0,1
double noteGrille(const QVector<int> &notes, const QVector<int> &coefficients)
{
    int total = 0, maximum = 0;
    for (int i = 0; i < notes.size(); ++i) {
        total   += notes[i] * coefficients[i];
        maximum += 10 * coefficients[i];
    }
    return maximum > 0 ? qRound(200.0 * total / maximum) / 10.0 : 0.0;
}

// Remarque automatique : critères ≥ 8 = points forts, critères ≤ 5 = à améliorer
QString remarqueGrille(const QVector<int> &notes)
{
    QStringList forts, faibles;
    for (int i = 0; i < notes.size(); ++i) {
        const QString nom = criteresGrille()[i].nom.toLower();
        if (notes[i] >= 8)      forts   << nom;
        else if (notes[i] <= 5) faibles << nom;
    }
    QString remarque;
    if (!forts.isEmpty())
        remarque += QString::fromUtf8("Points forts : ") + forts.join(", ") + ". ";
    if (!faibles.isEmpty())
        remarque += QString::fromUtf8("À améliorer : ") + faibles.join(", ") + ".";
    if (remarque.isEmpty())
        remarque = QString::fromUtf8("Projet équilibré, résultats corrects sur tous les critères.");
    return remarque.trimmed().left(Evaluation::REMARQUE_MAX);
}

} // namespace

void EvaluationsWindow::ouvrirGrilleNotation()
{
    const QList<CritereGrille> &criteres = criteresGrille();
    const int n = criteres.size();

    // Valeurs de départ : celles de la dernière utilisation (sinon 5/10 et coefficients par défaut)
    if (m_grilleNotes.size() != n || m_grilleCoefs.size() != n) {
        m_grilleNotes = QVector<int>(n, 5);
        m_grilleCoefs.clear();
        for (const CritereGrille &c : criteres)
            m_grilleCoefs << c.coefficient;
    }

    QDialog dialog(this);
    dialog.setWindowTitle(QString::fromUtf8("Grille de notation par critères"));
    dialog.resize(980, 580);
    auto *racine = new QVBoxLayout(&dialog);
    racine->setSpacing(12);

    auto *titre = new QLabel(QString::fromUtf8("🎯  Grille de notation par critères"));
    titre->setProperty("role", "sectionTitle");
    auto *explication = new QLabel(QString::fromUtf8(
        "Notez chaque critère de 0 à 10. La note sur 20 est la moyenne pondérée par les coefficients. "
        "Le radar montre les points forts et les points faibles du projet."));
    explication->setProperty("role", "muted");
    explication->setWordWrap(true);
    racine->addWidget(titre);
    racine->addWidget(explication);

    auto *centre = new QHBoxLayout;
    centre->setSpacing(20);
    racine->addLayout(centre, 1);

    // ----- Partie gauche : curseurs + coefficients -----
    const QString styleCurseur = evalStyle(
        "QSlider::groove:horizontal { height:6px; background:#15283B; border-radius:3px; }"
        "QSlider::sub-page:horizontal { background:#18D9EF; border-radius:3px; }"
        "QSlider::handle:horizontal { background:#18D9EF; width:16px; margin:-6px 0; border-radius:8px; }");
    const QString styleCoef = evalStyle(
        "QSpinBox { background:#091522; border:1px solid #243A52; border-radius:6px; padding:4px;"
        " color:#FFFFFF; min-width:52px; }");

    auto *grille = new QGridLayout;
    grille->setHorizontalSpacing(14);
    grille->setVerticalSpacing(14);
    const QStringList entetes = {QString::fromUtf8("Critère"), "Note", "", "Coefficient"};
    for (int c = 0; c < entetes.size(); ++c) {
        auto *e = new QLabel(entetes[c]);
        e->setStyleSheet(evalStyle("color:#18D9EF; font-weight:bold;"));
        grille->addWidget(e, 0, c);
    }

    QVector<QSlider *>  curseurs;
    QVector<QLabel *>   valeurs;
    QVector<QSpinBox *> coefficients;
    for (int i = 0; i < n; ++i) {
        auto *libelle = new QLabel(criteres[i].icone + "  " + criteres[i].nom);
        libelle->setStyleSheet("font-weight:bold;");

        auto *curseur = new QSlider(Qt::Horizontal);
        curseur->setRange(0, 10);
        curseur->setPageStep(1);
        curseur->setValue(m_grilleNotes[i]);
        curseur->setMinimumWidth(220);
        curseur->setStyleSheet(styleCurseur);

        auto *valeur = new QLabel;
        valeur->setMinimumWidth(50);

        auto *coef = new QSpinBox;
        coef->setRange(1, 5);
        coef->setPrefix(QString::fromUtf8("× "));
        coef->setValue(m_grilleCoefs[i]);
        coef->setStyleSheet(styleCoef);

        grille->addWidget(libelle, i + 1, 0);
        grille->addWidget(curseur, i + 1, 1);
        grille->addWidget(valeur,  i + 1, 2);
        grille->addWidget(coef,    i + 1, 3);
        curseurs << curseur;
        valeurs << valeur;
        coefficients << coef;
    }

    // Résultat : note, étoiles, remarque générée
    auto *lblNote = new QLabel;
    auto *lblEtoiles = new QLabel;
    lblEtoiles->setProperty("role", "stars");
    auto *lblRemarque = new QLabel;
    lblRemarque->setWordWrap(true);
    lblRemarque->setStyleSheet(evalStyle("color:#DCE7F4; font-style:italic;"));

    auto *ligneNote = new QHBoxLayout;
    ligneNote->addWidget(lblNote);
    ligneNote->addSpacing(12);
    ligneNote->addWidget(lblEtoiles);
    ligneNote->addStretch();

    auto *gauche = new QVBoxLayout;
    gauche->addLayout(grille);
    gauche->addSpacing(10);
    gauche->addLayout(ligneNote);
    gauche->addWidget(lblRemarque);
    gauche->addStretch();
    centre->addLayout(gauche, 1);

    // ----- Partie droite : graphique radar (QPolarChart) -----
    const QColor accent(m_modeClair ? "#0A9FB3" : "#18D9EF");
    const QColor texte(m_modeClair ? "#243447" : "#DCE7F4");
    const QColor grilleCouleur(m_modeClair ? "#D3DDE8" : "#1C3045");

    auto *chart = new QPolarChart;
    chart->legend()->hide();
    chart->setBackgroundVisible(false);
    chart->setMargins(QMargins(0, 0, 0, 0));

    auto *contour = new QLineSeries;
    auto *zone = new QAreaSeries(contour);
    QColor remplissage = accent;
    remplissage.setAlpha(70);
    zone->setBrush(remplissage);
    zone->setPen(QPen(accent, 2));
    chart->addSeries(zone);

    auto *axeAngle = new QCategoryAxis;                      // un rayon par critère
    axeAngle->setRange(0, n);
    axeAngle->setLabelsPosition(QCategoryAxis::AxisLabelsPositionOnValue);
    for (int i = 0; i < n; ++i)
        axeAngle->append(criteres[i].nom, i);
    axeAngle->setLabelsColor(texte);
    axeAngle->setGridLineColor(grilleCouleur);
    axeAngle->setLinePenColor(grilleCouleur);

    auto *axeRayon = new QValueAxis;                         // 0 au centre, 10 au bord
    axeRayon->setRange(0, 10);
    axeRayon->setTickCount(6);
    axeRayon->setLabelFormat("%d");
    axeRayon->setLabelsColor(texte);
    axeRayon->setGridLineColor(grilleCouleur);
    axeRayon->setLinePenColor(grilleCouleur);

    chart->addAxis(axeAngle, QPolarChart::PolarOrientationAngular);
    chart->addAxis(axeRayon, QPolarChart::PolarOrientationRadial);
    zone->attachAxis(axeAngle);
    zone->attachAxis(axeRayon);

    auto *radar = new ChartView;
    radar->setChart(chart);
    radar->setMinimumSize(380, 380);
    centre->addWidget(radar, 1);

    // ----- Boutons -----
    auto *btnCharger  = new QPushButton(QString::fromUtf8("📂 Charger un modèle"));
    auto *btnSauver   = new QPushButton(QString::fromUtf8("💾 Enregistrer le modèle"));
    auto *btnAnnuler  = new QPushButton("Annuler");
    auto *btnUtiliser = new QPushButton(QString::fromUtf8("Utiliser cette note"));
    btnCharger->setProperty("role", "secondary");
    btnSauver->setProperty("role", "secondary");
    btnAnnuler->setProperty("role", "secondary");
    btnUtiliser->setProperty("role", "primary");
    auto *bas = new QHBoxLayout;
    bas->addWidget(btnCharger);
    bas->addWidget(btnSauver);
    bas->addStretch();
    bas->addWidget(btnAnnuler);
    bas->addWidget(btnUtiliser);
    racine->addLayout(bas);

    // ----- Mise à jour en direct (signal valueChanged -> calcul -> affichage) -----
    auto lireNotes = [&curseurs] {
        QVector<int> v;
        for (QSlider *s : curseurs) v << s->value();
        return v;
    };
    auto lireCoefs = [&coefficients] {
        QVector<int> v;
        for (QSpinBox *s : coefficients) v << s->value();
        return v;
    };
    auto mettreAJour = [&] {
        const QVector<int> notes = lireNotes();
        const double note = noteGrille(notes, lireCoefs());
        for (int i = 0; i < n; ++i)
            valeurs[i]->setText(QString("%1 / 10").arg(notes[i]));

        lblNote->setText(QString::number(note, 'f', 1) + " / 20");
        lblNote->setStyleSheet(evalStyle(QString("color:%1; font-size:32px; font-weight:bold;")
                                   .arg(note < EvaluationModel::SEUIL_ALERTE ? "#FF8C99" : "#18D9EF")));
        lblEtoiles->setText(EvaluationModel::etoiles(note));
        lblRemarque->setText(remarqueGrille(notes));

        contour->clear();                                     // polygone fermé du radar
        for (int i = 0; i < n; ++i)
            contour->append(i, notes[i]);
        contour->append(n, notes[0]);
    };
    for (QSlider *s : curseurs)
        connect(s, &QSlider::valueChanged, &dialog, mettreAJour);
    for (QSpinBox *s : coefficients)
        connect(s, QOverload<int>::of(&QSpinBox::valueChanged), &dialog, mettreAJour);
    mettreAJour();

    // ----- Modèle JSON : enregistrer -----
    connect(btnSauver, &QPushButton::clicked, &dialog, [&] {
        const QString dossier = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
        QString chemin = QFileDialog::getSaveFileName(&dialog, QString::fromUtf8("Enregistrer le modèle de grille"),
                                                      QDir(dossier).filePath("grille_notation.json"),
                                                      QString::fromUtf8("Modèle de grille (*.json)"));
        if (chemin.isEmpty())
            return;
        if (!chemin.endsWith(".json", Qt::CaseInsensitive))
            chemin += ".json";

        QJsonArray liste;
        for (int i = 0; i < n; ++i) {
            QJsonObject critere;
            critere["critere"]     = criteres[i].nom;
            critere["coefficient"] = coefficients[i]->value();
            critere["note"]        = curseurs[i]->value();
            liste.append(critere);
        }
        QJsonObject document;
        document["application"] = "Devena";
        document["criteres"]    = liste;

        QFile fichier(chemin);
        if (!fichier.open(QIODevice::WriteOnly)) {
            QMessageBox::critical(&dialog, "Grille", QString::fromUtf8("Impossible d'écrire le fichier."));
            return;
        }
        fichier.write(QJsonDocument(document).toJson(QJsonDocument::Indented));
        QMessageBox::information(&dialog, "Grille", QString::fromUtf8("Modèle enregistré :\n") + chemin);
    });

    // ----- Modèle JSON : charger -----
    connect(btnCharger, &QPushButton::clicked, &dialog, [&] {
        const QString dossier = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
        const QString chemin = QFileDialog::getOpenFileName(&dialog, QString::fromUtf8("Charger un modèle de grille"),
                                                            dossier, QString::fromUtf8("Modèle de grille (*.json)"));
        if (chemin.isEmpty())
            return;

        QFile fichier(chemin);
        if (!fichier.open(QIODevice::ReadOnly)) {
            QMessageBox::critical(&dialog, "Grille", QString::fromUtf8("Impossible de lire le fichier."));
            return;
        }
        QJsonParseError erreur;
        const QJsonDocument document = QJsonDocument::fromJson(fichier.readAll(), &erreur);
        if (erreur.error != QJsonParseError::NoError || !document.object().contains("criteres")) {
            QMessageBox::critical(&dialog, "Grille", QString::fromUtf8("Ce fichier n'est pas un modèle de grille valide."));
            return;
        }
        for (const QJsonValue &valeur : document.object()["criteres"].toArray()) {
            const QJsonObject critere = valeur.toObject();
            for (int i = 0; i < n; ++i)
                if (criteres[i].nom == critere["critere"].toString()) {
                    coefficients[i]->setValue(critere["coefficient"].toInt(criteres[i].coefficient));
                    curseurs[i]->setValue(critere["note"].toInt(curseurs[i]->value()));
                }
        }
    });

    connect(btnAnnuler,  &QPushButton::clicked, &dialog, &QDialog::reject);
    connect(btnUtiliser, &QPushButton::clicked, &dialog, &QDialog::accept);

    const bool utiliser = (dialog.exec() == QDialog::Accepted);

    // On garde les valeurs pour la prochaine ouverture (même si on annule)
    m_grilleNotes = lireNotes();
    m_grilleCoefs = lireCoefs();

    if (!utiliser)
        return;

    // Remplir le formulaire : note + remarque (le jury peut encore modifier avant d'enregistrer)
    ui->dsbNote->setValue(noteGrille(m_grilleNotes, m_grilleCoefs));
    const QString remarque = remarqueGrille(m_grilleNotes);
    if (ui->teRemarque->toPlainText().trimmed().isEmpty()
        || QMessageBox::question(this, "Grille",
               QString::fromUtf8("Remplacer la remarque actuelle par la remarque générée ?\n\n") + remarque)
           == QMessageBox::Yes)
        ui->teRemarque->setPlainText(remarque);
}


// ===========================================================================
//  SCÉNARIO ARDUINO « CLAVIER DU JURY »
//  Input  (Arduino -> Qt) : le jury tape au clavier 4x4 son code employé,
//                           le numéro de l'évaluation puis la note.
//  Traitement (Qt + base) : SELECT EMPLOYES / GERER / EVALUATION, puis
//                           UPDATE EVALUATION SET NOTE (classe Evaluation).
//  Output (Qt -> Arduino) : OK / ERR à chaque étape, puis BLEU (note >= 10)
//                           ou ROUGE (note < 10) pour allumer la bonne LED.
//
//  Messages reçus de l'Arduino : PRET, ETAPE:n, SAISIE:xx, EMP:xxx, EVA:xx, NOTE:xx.x, ANNULER
//  Messages envoyés à l'Arduino : OK, ERR, BLEU, ROUGE (une ligne chacun)
// ===========================================================================
namespace {
const QString JURY_VERT  = QStringLiteral("#67F0B5");   // couleurs du thème sombre (versClair les adapte)
const QString JURY_ROUGE = QStringLiteral("#FF8C99");
const QString JURY_BLEU  = QStringLiteral("#18D9EF");
const QString JURY_GRIS  = QStringLiteral("#7D8BA3");
}

void EvaluationsWindow::ouvrirClavierJury()
{
    // La fenêtre existe déjà : on la remet au premier plan
    if (m_dialogJury) {
        m_dialogJury->show();
        m_dialogJury->raise();
        m_dialogJury->activateWindow();
        if (!m_arduino.getserial()->isOpen())
            connecterArduinoJury();
        return;
    }

    auto *dialog = new QDialog(this);
    m_dialogJury = dialog;
    dialog->setWindowTitle(QString::fromUtf8("Clavier du jury (Arduino)"));
    dialog->resize(820, 640);
    auto *v = new QVBoxLayout(dialog);
    v->setSpacing(10);

    auto *titre = new QLabel(QString::fromUtf8("⌨  Clavier du jury (Arduino)"));
    titre->setProperty("role", "sectionTitle");
    auto *explication = new QLabel(QString::fromUtf8(
        "Le jury saisit sur le clavier de l'Arduino : 1) son code employé, 2) le numéro de l'évaluation, "
        "3) la note sur 20. Chaque saisie est vérifiée dans la base (EMPLOYES, GERER, EVALUATION), "
        "puis la note est enregistrée (UPDATE). L'Arduino allume la LED bleue si la note est ≥ 10, "
        "la LED rouge sinon. Touche A : rechercher une évaluation par son numéro (ex. A 8 # → EV08) "
        "et afficher son jury et sa note."));
    explication->setProperty("role", "muted");
    explication->setWordWrap(true);
    v->addWidget(titre);
    v->addWidget(explication);

    // ----- État de la connexion + bouton Connecter / Déconnecter -----
    auto *ligneConnexion = new QHBoxLayout;
    m_lblJuryConnexion = new QLabel;
    m_btnJuryConnexion = new QPushButton;
    m_btnJuryConnexion->setProperty("role", "secondary");
    m_btnJuryConnexion->setCursor(Qt::PointingHandCursor);
    ligneConnexion->addWidget(m_lblJuryConnexion);
    ligneConnexion->addStretch();
    ligneConnexion->addWidget(m_btnJuryConnexion);
    v->addLayout(ligneConnexion);
    connect(m_btnJuryConnexion, &QPushButton::clicked, this, &EvaluationsWindow::connecterArduinoJury);

    // ----- Les 3 étapes (cartes) -----
    const QStringList titresEtapes = {QString::fromUtf8("1 · Code employé"),
                                      QString::fromUtf8("2 · Évaluation"),
                                      QString::fromUtf8("3 · Note /20")};
    auto *ligneEtapes = new QHBoxLayout;
    for (int i = 0; i < 3; ++i) {
        auto *carte = new QFrame;
        carte->setObjectName(QString("carteJury%1").arg(i));
        auto *vc = new QVBoxLayout(carte);
        auto *t = new QLabel(titresEtapes[i]);
        t->setStyleSheet(evalStyle("color:#7D8BA3; font-size:12px; font-weight:bold; background:transparent;"));
        m_valeursJury[i] = new QLabel(QString::fromUtf8("—"));
        m_valeursJury[i]->setWordWrap(true);
        m_valeursJury[i]->setStyleSheet(evalStyle("color:#DCE7F4; font-size:14px; background:transparent;"));
        vc->addWidget(t);
        vc->addWidget(m_valeursJury[i]);
        vc->addStretch();
        carte->setMinimumHeight(110);
        m_cartesJury[i] = carte;
        ligneEtapes->addWidget(carte, 1);
    }
    v->addLayout(ligneEtapes);

    // ----- Saisie en cours (chiffres tapés sur le clavier, en direct) -----
    m_lblJurySaisie = new QLabel(QString::fromUtf8("—"));
    m_lblJurySaisie->setAlignment(Qt::AlignCenter);
    m_lblJurySaisie->setMinimumHeight(70);
    m_lblJurySaisie->setStyleSheet(evalStyle(
        "background:#030914; border:1px solid #1C3045; border-radius:12px;"
        "color:#FFFFFF; font-size:34px; font-weight:bold; letter-spacing:4px;"));
    v->addWidget(m_lblJurySaisie);

    // ----- Résultat de la dernière note -----
    m_lblJuryResultat = new QLabel;
    m_lblJuryResultat->setAlignment(Qt::AlignCenter);
    m_lblJuryResultat->setStyleSheet(evalStyle("color:#DCE7F4; font-size:16px; font-weight:bold;"));
    v->addWidget(m_lblJuryResultat);

    auto *touches = new QLabel(QString::fromUtf8(
        "Touches :  0-9 chiffres   ·   *  virgule (note)   ·   #  valider   ·   C  effacer   ·   D  annuler tout   ·   A  rechercher"));
    touches->setProperty("role", "muted");
    touches->setAlignment(Qt::AlignCenter);
    v->addWidget(touches);

    // ----- Journal des échanges Arduino <-> Qt -----
    m_journalJury = new QListWidget;
    m_journalJury->setFocusPolicy(Qt::NoFocus);
    m_journalJury->setStyleSheet(evalStyle(
        "QListWidget { background:#030914; border:1px solid #1C3045; border-radius:10px; color:#DCE7F4; }"));
    v->addWidget(m_journalJury, 1);

    auto *btnFermer = new QPushButton("Fermer");
    btnFermer->setProperty("role", "secondary");
    auto *bas = new QHBoxLayout;
    bas->addStretch();
    bas->addWidget(btnFermer);
    v->addLayout(bas);
    connect(btnFermer, &QPushButton::clicked, dialog, &QDialog::close);

    // Fermer la fenêtre libère le port COM (l'Arduino IDE peut à nouveau l'utiliser)
    connect(dialog, &QDialog::finished, this, [this] {
        m_arduino.close_arduino();
        m_bufferArduino.clear();
    });

    reinitialiserJury();
    dialog->show();                     // non modale : on peut continuer à utiliser l'application
    connecterArduinoJury();
}

// Connecter (ou déconnecter) la carte
void EvaluationsWindow::connecterArduinoJury()
{
    if (!m_dialogJury)
        return;

    auto afficherEtat = [this](bool connecte, const QString &texte) {
        m_lblJuryConnexion->setText(texte);
        m_lblJuryConnexion->setStyleSheet(evalStyle(QString("color:%1; font-weight:bold;")
                                                    .arg(connecte ? JURY_VERT : JURY_ROUGE)));
        m_btnJuryConnexion->setText(connecte ? QString::fromUtf8("Déconnecter")
                                             : QString::fromUtf8("🔌 Connecter l'Arduino"));
    };

    if (m_arduino.getserial()->isOpen()) {           // déjà connectée : on déconnecte
        m_arduino.close_arduino();
        afficherEtat(false, QString::fromUtf8("● Arduino déconnectée"));
        journalJury(QString::fromUtf8("Port série fermé."), JURY_GRIS);
        return;
    }

    m_bufferArduino.clear();
    switch (m_arduino.connect_arduino()) {
    case 0:
        afficherEtat(true, QString::fromUtf8("● Arduino connectée (%1)").arg(m_arduino.getarduino_port_name()));
        journalJury(QString::fromUtf8("Connexion à l'Arduino sur %1 (9600 bauds). La carte redémarre…")
                        .arg(m_arduino.getarduino_port_name()), JURY_VERT);
        break;
    case 1:
        afficherEtat(false, QString::fromUtf8("● Port %1 occupé").arg(m_arduino.getarduino_port_name()));
        journalJury(QString::fromUtf8("Port occupé : ferme le Moniteur série de l'Arduino IDE puis clique sur Connecter."),
                    JURY_ROUGE);
        break;
    default:
        afficherEtat(false, QString::fromUtf8("● Arduino non trouvée"));
        journalJury(QString::fromUtf8("Aucune carte Arduino trouvée : vérifie le câble USB puis clique sur Connecter."),
                    JURY_ROUGE);
        break;
    }
}

// Slot appelé par le signal readyRead() : on découpe les données reçues ligne par ligne
void EvaluationsWindow::lectureArduinoJury()
{
    m_bufferArduino += m_arduino.read_from_arduino();

    int fin = m_bufferArduino.indexOf('\n');
    while (fin >= 0) {
        const QString ligne = QString::fromLatin1(m_bufferArduino.left(fin)).trimmed();
        m_bufferArduino.remove(0, fin + 1);
        qDebug() << "Arduino ->" << ligne;                       // visible dans « Sortie de l'application »
        if (!ligne.isEmpty())
            traiterMessageJury(ligne);
        fin = m_bufferArduino.indexOf('\n');
    }
}

void EvaluationsWindow::repondreArduinoJury(const QByteArray &reponse)
{
    m_arduino.write_to_arduino(reponse + "\n");
}

// Un message complet de l'Arduino (ex. « EMP:001 »)
void EvaluationsWindow::traiterMessageJury(const QString &ligne)
{
    if (!m_dialogJury)
        return;

    const int separateur = ligne.indexOf(':');
    const QString cle    = separateur < 0 ? ligne : ligne.left(separateur);
    const QString valeur = separateur < 0 ? QString() : ligne.mid(separateur + 1).trimmed();

    // ----- Messages d'information -----
    if (cle == "PRET") {
        journalJury(QString::fromUtf8("Arduino prête : le jury peut taper son code employé puis #."), JURY_VERT);
        return;
    }
    if (cle == "ETAPE") {
        majEtapeJury(valeur.toInt());
        if (valeur.toInt() == 5) {                               // touche A : mode recherche
            m_lblJuryResultat->setText(QString::fromUtf8("🔍 Recherche : tape le numéro de l'évaluation puis #"));
            m_lblJuryResultat->setStyleSheet(evalStyle(QString("color:%1; font-size:16px; font-weight:bold;")
                                                       .arg(JURY_BLEU)));
        }
        return;
    }
    if (cle == "SAISIE") {
        m_lblJurySaisie->setText(valeur.isEmpty() ? QString::fromUtf8("—") : valeur);
        return;
    }
    if (cle == "ANNULER") {
        reinitialiserJury();
        journalJury(QString::fromUtf8("Saisie annulée par le jury (touche D)."), JURY_GRIS);
        return;
    }

    // ----- Recherche (touche A) : SELECT de l'évaluation + jointure avec EQUIPES -----
    if (cle == "CHERCHE") {
        const QString idEvaluation = Evaluation::idEvaluationDepuisClavier(valeur);
        Evaluation evaluation;
        if (!evaluation.chargerParId(idEvaluation)) {
            m_lblJuryResultat->setText(QString::fromUtf8("❌ %1 introuvable").arg(idEvaluation));
            m_lblJuryResultat->setStyleSheet(evalStyle(QString("color:%1; font-size:16px; font-weight:bold;")
                                                       .arg(JURY_ROUGE)));
            journalJury(QString::fromUtf8("Recherche : %1 introuvable dans la table EVALUATION.").arg(idEvaluation),
                        JURY_ROUGE);
            repondreArduinoJury("ERR");
            return;
        }

        const double note       = evaluation.getNote();
        const bool reussie      = note >= EvaluationModel::SEUIL_ALERTE;
        const QStringList equipes = Evaluation::equipesDuJury(idEvaluation);
        const QString nom  = evaluation.getNom().trimmed().isEmpty()  ? QString::fromUtf8("—") : evaluation.getNom();
        const QString type = evaluation.getType().trimmed().isEmpty() ? QString::fromUtf8("—") : evaluation.getType();

        repondreArduinoJury(reussie ? "BLEU" : "ROUGE");          // Qt -> Arduino : LED selon la note

        m_lblJuryResultat->setText(QString::fromUtf8("🔍 %1 · %2 · %3  →  %4/20  (LED %5)")
                                       .arg(idEvaluation, nom, type).arg(note)
                                       .arg(QString(reussie ? "bleue" : "rouge")));
        m_lblJuryResultat->setStyleSheet(evalStyle(QString("color:%1; font-size:16px; font-weight:bold;")
                                                   .arg(reussie ? JURY_BLEU : JURY_ROUGE)));
        journalJury(QString::fromUtf8("Recherche %1 : « %2 », type %3, note %4/20, %5 équipe(s)%6.")
                        .arg(idEvaluation, nom, type).arg(note).arg(equipes.size())
                        .arg(equipes.isEmpty() ? QString() : QString(" : ") + equipes.join(", ")),
                    reussie ? JURY_BLEU : JURY_ROUGE);

        // On sélectionne la ligne dans le tableau de la page Évaluation
        QAbstractItemModel *modele = ui->tableEvaluations->model();
        for (int ligne = 0; modele && ligne < modele->rowCount(); ++ligne)
            if (modele->index(ligne, Evaluation::COL_ID).data(Qt::UserRole).toString() == idEvaluation) {
                ui->tableEvaluations->selectRow(ligne);
                ui->tableEvaluations->scrollTo(modele->index(ligne, 0));
                break;
            }
        return;
    }

    // ----- Étape 1 : code employé -----
    if (cle == "EMP") {
        reinitialiserJury();
        QString idEmploye, nomComplet;
        if (!Evaluation::trouverEmploye(valeur, idEmploye, nomComplet)) {
            m_valeursJury[0]->setText(QString::fromUtf8("❌ %1 introuvable").arg(valeur));
            journalJury(QString::fromUtf8("Employé « %1 » introuvable dans la table EMPLOYES.").arg(valeur), JURY_ROUGE);
            repondreArduinoJury("ERR");
            return;
        }
        const QStringList evaluations = Evaluation::evaluationsDuJury(idEmploye);
        if (evaluations.isEmpty()) {
            m_valeursJury[0]->setText(QString::fromUtf8("❌ %1 · %2\nn'est jury d'aucune évaluation")
                                          .arg(idEmploye, nomComplet));
            journalJury(QString::fromUtf8("%1 (%2) n'est relié à aucune évaluation (GERER / POSTE).")
                            .arg(nomComplet, idEmploye), JURY_ROUGE);
            repondreArduinoJury("ERR");
            return;
        }
        m_juryIdEmploye  = idEmploye;
        m_juryNomEmploye = nomComplet;
        m_valeursJury[0]->setText(QString::fromUtf8("✅ %1 · %2\nJury de : %3")
                                      .arg(idEmploye, nomComplet, evaluations.join(", ")));
        journalJury(QString::fromUtf8("Employé %1 (%2) reconnu. Évaluations autorisées : %3.")
                        .arg(idEmploye, nomComplet, evaluations.join(", ")), JURY_VERT);
        repondreArduinoJury("OK");
        return;
    }

    // ----- Étape 2 : numéro de l'évaluation -----
    if (cle == "EVA") {
        const QString idEvaluation = Evaluation::idEvaluationDepuisClavier(valeur);
        Evaluation evaluation;
        if (m_juryIdEmploye.isEmpty()) {
            journalJury(QString::fromUtf8("Il faut d'abord saisir le code employé."), JURY_ROUGE);
            repondreArduinoJury("ERR");
            return;
        }
        if (!evaluation.chargerParId(idEvaluation)) {
            m_valeursJury[1]->setText(QString::fromUtf8("❌ %1 introuvable").arg(idEvaluation));
            journalJury(QString::fromUtf8("Évaluation %1 introuvable dans la table EVALUATION.").arg(idEvaluation),
                        JURY_ROUGE);
            repondreArduinoJury("ERR");
            return;
        }
        if (!Evaluation::evaluationsDuJury(m_juryIdEmploye).contains(idEvaluation, Qt::CaseInsensitive)) {
            m_valeursJury[1]->setText(QString::fromUtf8("❌ %1 : non autorisé").arg(idEvaluation));
            journalJury(QString::fromUtf8("%1 n'est pas jury de l'évaluation %2.")
                            .arg(m_juryNomEmploye, idEvaluation), JURY_ROUGE);
            repondreArduinoJury("ERR");
            return;
        }
        m_juryIdEvaluation = idEvaluation;
        const QString libelle = evaluation.getNom().trimmed().isEmpty()
                                    ? QString::fromUtf8("Jury %1").arg(evaluation.getType())
                                    : evaluation.getNom();
        m_valeursJury[1]->setText(QString::fromUtf8("✅ %1 · %2\nNote actuelle : %3/20")
                                      .arg(idEvaluation, libelle).arg(evaluation.getNote()));
        journalJury(QString::fromUtf8("Évaluation %1 (%2) sélectionnée.").arg(idEvaluation, libelle), JURY_VERT);
        repondreArduinoJury("OK");
        return;
    }

    // ----- Étape 3 : la note -> UPDATE dans la base -> LED -----
    if (cle == "NOTE") {
        if (m_juryIdEvaluation.isEmpty()) {
            journalJury(QString::fromUtf8("Il faut d'abord choisir l'évaluation."), JURY_ROUGE);
            repondreArduinoJury("ERR");
            return;
        }
        bool conversionOk = false;
        const double note = valeur.toDouble(&conversionOk);      // le point vient de la touche *
        if (!conversionOk || note < 0.0 || note > Evaluation::NOTE_MAX) {
            m_valeursJury[2]->setText(QString::fromUtf8("❌ %1 : note invalide").arg(valeur));
            journalJury(QString::fromUtf8("Note « %1 » invalide : elle doit être entre 0 et 20.").arg(valeur),
                        JURY_ROUGE);
            repondreArduinoJury("ERR");
            return;
        }
        if (!Evaluation::enregistrerNoteJury(m_juryIdEvaluation, note)) {
            m_valeursJury[2]->setText(QString::fromUtf8("❌ non enregistrée"));
            journalJury(QString::fromUtf8("Note non enregistrée : %1").arg(Evaluation::derniereErreur()), JURY_ROUGE);
            repondreArduinoJury("ERR");
            return;
        }

        const bool reussie = note >= EvaluationModel::SEUIL_ALERTE;
        repondreArduinoJury(reussie ? "BLEU" : "ROUGE");          // Qt -> Arduino : quelle LED allumer

        m_valeursJury[2]->setText(QString::fromUtf8("✅ %1/20").arg(note));
        m_lblJuryResultat->setText(QString::fromUtf8("%1  %2/20 enregistrée pour %3 par %4  →  LED %5")
                                       .arg(QString::fromUtf8(reussie ? "🔵" : "🔴")).arg(note)
                                       .arg(m_juryIdEvaluation, m_juryNomEmploye,
                                            QString(reussie ? "bleue" : "rouge")));
        m_lblJuryResultat->setStyleSheet(evalStyle(QString("color:%1; font-size:16px; font-weight:bold;")
                                                   .arg(reussie ? JURY_BLEU : JURY_ROUGE)));
        journalJury(QString::fromUtf8("UPDATE EVALUATION : %1 = %2/20 (jury %3). LED %4 allumée.")
                        .arg(m_juryIdEvaluation).arg(note)
                        .arg(m_juryNomEmploye, QString(reussie ? "bleue" : "rouge")),
                    reussie ? JURY_BLEU : JURY_ROUGE);

        actualiserEvaluations();                                  // tableau, alertes, statistiques à jour
        m_juryIdEmploye.clear();                                  // prêt pour le jury suivant
        m_juryNomEmploye.clear();
        m_juryIdEvaluation.clear();
        return;
    }

    journalJury(QString::fromUtf8("Message inconnu reçu : %1").arg(ligne), JURY_GRIS);
}

// Met en évidence la carte de l'étape en cours (1, 2 ou 3)
void EvaluationsWindow::majEtapeJury(int etape)
{
    for (int i = 0; i < 3; ++i) {
        if (!m_cartesJury[i])
            continue;
        const bool active = (i == etape - 1);
        m_cartesJury[i]->setStyleSheet(evalStyle(QString(
            "QFrame#carteJury%1 { background:#091522; border:%2 solid %3; border-radius:12px; }")
            .arg(i).arg(active ? QString("2px") : QString("1px"))
            .arg(active ? QString("#18D9EF") : QString("#1C3045"))));
    }
    if (m_lblJurySaisie)
        m_lblJurySaisie->setText(QString::fromUtf8("—"));
}

// Remet la fenêtre à zéro (nouvelle saisie)
void EvaluationsWindow::reinitialiserJury()
{
    m_juryIdEmploye.clear();
    m_juryNomEmploye.clear();
    m_juryIdEvaluation.clear();
    for (QLabel *l : m_valeursJury)
        if (l)
            l->setText(QString::fromUtf8("—"));
    majEtapeJury(1);
}

// Une ligne du journal : heure + texte en couleur
void EvaluationsWindow::journalJury(const QString &texte, const QString &couleur)
{
    if (!m_journalJury)
        return;
    auto *item = new QListWidgetItem(QTime::currentTime().toString("HH:mm:ss") + "   " + texte);
    item->setForeground(QColor(m_modeClair ? EvalTheme::versClair(couleur) : couleur));
    m_journalJury->addItem(item);
    m_journalJury->scrollToBottom();
}

// =============================================================================
// === FIN MODULE EVALUATION ===================================================
// =============================================================================
