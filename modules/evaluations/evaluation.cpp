#include "evaluation.h"

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlRecord>
#include <QVariant>
#include <QObject>
#include <QRegularExpression>
#include <QColor>
#include <QDateTime>
#include <QBrush>
#include <utility>
#include <cmath>
#include <algorithm>


// ===========================================================================
//  Outils internes
// ===========================================================================
namespace {

QString g_erreur;

bool executer(QSqlQuery &q)
{
    if (!q.exec()) {
        g_erreur = q.lastError().text();
        return false;
    }
    g_erreur.clear();
    return true;
}

// Partie commune des requêtes d'affichage
// (le nombre d'équipes évaluées vient de la clé étrangère EQUIPES.ID_EVALUATION)
const char *SELECT_LISTE =
    "SELECT ev.ID_EVALUATION, ev.NOM, ev.TYPE, ev.NOTE, ev.REMARQUE, ev.DATE_EVALUATION, "
    "       (SELECT COUNT(*) FROM EQUIPES eq WHERE eq.ID_EVALUATION = ev.ID_EVALUATION) AS NB_EQUIPES "
    "FROM EVALUATION ev ";

// Les dates vides (NULL) sont placées à la fin, aussi bien sous Oracle que sous SQLite
const char *ORDRE_RECENTES =
    " ORDER BY CASE WHEN ev.DATE_EVALUATION IS NULL THEN 1 ELSE 0 END, "
    "          ev.DATE_EVALUATION DESC, ev.ID_EVALUATION DESC";

// Tri : seules ces valeurs sont possibles (jamais de texte saisi dans un ORDER BY)
QString clauseTri(int tri)
{
    switch (tri) {
    case 1:  return " ORDER BY ev.NOTE DESC, ev.ID_EVALUATION";
    case 2:  return " ORDER BY ev.NOTE ASC, ev.ID_EVALUATION";
    case 3:  return " ORDER BY CASE WHEN ev.NOM IS NULL THEN 1 ELSE 0 END, ev.NOM ASC, ev.ID_EVALUATION";
    default: return ORDRE_RECENTES;                                  // plus récentes
    }
}

// Recherche multicritère (identifiant, nom, type, remarque) + période
QSqlQuery requeteListe(const QString &recherche, int tri, const QDate &depuis)
{
    QString sql = QString(SELECT_LISTE) +
                  "WHERE (UPPER(ev.ID_EVALUATION) LIKE :m1 "
                  "    OR UPPER(ev.NOM)           LIKE :m2 "
                  "    OR UPPER(ev.TYPE)          LIKE :m3 "
                  "    OR UPPER(ev.REMARQUE)      LIKE :m4) ";
    if (depuis.isValid())
        sql += "  AND ev.DATE_EVALUATION >= :depuis ";
    sql += clauseTri(tri);

    QSqlQuery q;
    q.prepare(sql);
    const QString motif = "%" + recherche.trimmed().toUpper() + "%";
    q.bindValue(":m1", motif);
    q.bindValue(":m2", motif);
    q.bindValue(":m3", motif);
    q.bindValue(":m4", motif);
    if (depuis.isValid())
        q.bindValue(":depuis", depuis);
    return q;
}

void entetesListe(QSqlQueryModel *model)
{
    model->setHeaderData(Evaluation::COL_ID,       Qt::Horizontal, QObject::tr("ID"));
    model->setHeaderData(Evaluation::COL_NOM,      Qt::Horizontal, QObject::tr("Nom"));
    model->setHeaderData(Evaluation::COL_TYPE,     Qt::Horizontal, QObject::tr("Type d'évaluation"));
    model->setHeaderData(Evaluation::COL_NOTE,     Qt::Horizontal, QObject::tr("Note / 20"));
    model->setHeaderData(Evaluation::COL_REMARQUE, Qt::Horizontal, QObject::tr("Remarque"));
    model->setHeaderData(Evaluation::COL_DATE,     Qt::Horizontal, QObject::tr("Date d'évaluation"));
    model->setHeaderData(Evaluation::COL_EQUIPES,  Qt::Horizontal, QObject::tr("Équipes"));
}

QDate lireDate(const QVariant &v)
{
    if (v.isNull())
        return QDate();
    return v.toDate().isValid() ? v.toDate() : v.toDateTime().date();
}

QList<ResumeEvaluation> lireResumes(QSqlQuery &q, int maximum = -1)
{
    QList<ResumeEvaluation> liste;
    while (q.next() && (maximum < 0 || liste.size() < maximum)) {
        ResumeEvaluation r;
        r.id        = q.value(0).toString();
        r.nom       = q.value(1).toString();
        r.type      = q.value(2).toString();
        r.note      = q.value(3).toDouble();
        r.remarque  = q.value(4).toString();
        r.date      = lireDate(q.value(5));
        r.nbEquipes = q.value(6).toInt();
        liste.append(r);
    }
    return liste;
}

int compter(const QString &sql, const QString &id)
{
    QSqlQuery q;
    q.prepare(sql);
    q.bindValue(":id", id);
    if (!executer(q) || !q.next())
        return 0;
    return q.value(0).toInt();
}

} // namespace

// ===========================================================================
//  Constructeurs
// ===========================================================================
Evaluation::Evaluation()
    : note(0.0), dateEvaluation(QDate::currentDate())
{
}

Evaluation::Evaluation(const QString &id, double note, const QString &remarque,
                       const QDate &dateEvaluation, const QString &nom, const QString &type)
{
    this->id             = id;
    this->note           = note;
    this->remarque       = remarque;
    this->dateEvaluation = dateEvaluation;
    this->nom            = nom;
    this->type           = type;
}

QString Evaluation::derniereErreur()
{
    return g_erreur;
}

// ===========================================================================
//  Identifiant suivant : EV01, EV02, EV03, EV04  ->  EV05
// ===========================================================================
QString Evaluation::prochainId()
{
    static const QRegularExpression format("^EV(\\d+)$", QRegularExpression::CaseInsensitiveOption);

    int max = 0;
    QSqlQuery query;
    query.prepare("SELECT ID_EVALUATION FROM EVALUATION");
    if (executer(query)) {
        while (query.next()) {
            const QRegularExpressionMatch m = format.match(query.value(0).toString().trimmed());
            if (m.hasMatch())
                max = qMax(max, m.captured(1).toInt());
        }
    }
    return QString("EV%1").arg(max + 1, 2, 10, QChar('0'));
}

// ===========================================================================
//  CREATE
// ===========================================================================
bool Evaluation::ajouter()
{
    if (id.trimmed().isEmpty())
        id = prochainId();

    QSqlQuery query;
    query.prepare("INSERT INTO EVALUATION (ID_EVALUATION, NOTE, REMARQUE, DATE_EVALUATION, NOM, TYPE) "
                  "VALUES (:id, :note, :remarque, :date, :nom, :type)");

    // Création des variables liées
    query.bindValue(":id",       id);
    query.bindValue(":note",     note);
    query.bindValue(":remarque", remarque);
    query.bindValue(":date",     dateEvaluation);
    query.bindValue(":nom",      nom);
    query.bindValue(":type",     type);

    return executer(query);
}

// ===========================================================================
//  READ
// ===========================================================================
QSqlQueryModel *Evaluation::afficher(const QString &recherche, int tri, const QDate &depuis)
{
    auto *model = new EvaluationModel();
    model->setColonneNote(COL_NOTE);
    model->setColonneDate(COL_DATE);

    QSqlQuery query = requeteListe(recherche, tri, depuis);
    executer(query);
    model->setQuery(std::move(query));
    entetesListe(model);
    return model;
}

QList<ResumeEvaluation> Evaluation::lister(const QString &recherche, int tri, const QDate &depuis)
{
    QSqlQuery query = requeteListe(recherche, tri, depuis);
    if (!executer(query))
        return {};
    return lireResumes(query);
}

bool Evaluation::chargerParId(const QString &idRecherche)
{
    QSqlQuery query;
    query.prepare("SELECT NOTE, REMARQUE, DATE_EVALUATION, NOM, TYPE "
                  "FROM EVALUATION WHERE ID_EVALUATION = :id");
    query.bindValue(":id", idRecherche);
    if (!executer(query) || !query.next())
        return false;

    id             = idRecherche;
    note           = query.value(0).toDouble();
    remarque       = query.value(1).toString();
    dateEvaluation = lireDate(query.value(2));
    nom            = query.value(3).toString();
    type           = query.value(4).toString();
    return true;
}

// ===========================================================================
//  UPDATE
// ===========================================================================
bool Evaluation::modifier()
{
    QSqlQuery query;
    query.prepare("UPDATE EVALUATION SET NOTE = :note, REMARQUE = :remarque, "
                  "DATE_EVALUATION = :date, NOM = :nom, TYPE = :type "
                  "WHERE ID_EVALUATION = :id");
    query.bindValue(":note",     note);
    query.bindValue(":remarque", remarque);
    query.bindValue(":date",     dateEvaluation);
    query.bindValue(":nom",      nom);
    query.bindValue(":type",     type);
    query.bindValue(":id",       id);

    if (!executer(query))
        return false;
    if (query.numRowsAffected() == 0) {
        g_erreur = QObject::tr("Aucune évaluation ne correspond à l'identifiant %1.").arg(id);
        return false;
    }
    return true;
}

// ===========================================================================
//  DELETE
//  EQUIPES et GERER référencent EVALUATION (clés étrangères) :
//  on vérifie d'abord qu'aucune ligne n'en dépend, sinon Oracle refuse
//  la suppression (ORA-02292).
// ===========================================================================
bool Evaluation::supprimer(const QString &idASupprimer)
{
    const int equipes  = nbEquipesLiees(idASupprimer);
    const int employes = nbEmployesLies(idASupprimer);
    if (equipes > 0 || employes > 0) {
        g_erreur = QObject::tr("L'évaluation %1 est encore utilisée par %2 équipe(s) et %3 employé(s).\n"
                               "Rattachez-les d'abord à une autre évaluation.")
                       .arg(idASupprimer).arg(equipes).arg(employes);
        return false;
    }

    QSqlQuery query;
    query.prepare("DELETE FROM EVALUATION WHERE ID_EVALUATION = :id");
    query.bindValue(":id", idASupprimer);

    if (!executer(query))
        return false;
    if (query.numRowsAffected() == 0) {
        g_erreur = QObject::tr("Aucune évaluation ne correspond à l'identifiant %1.").arg(idASupprimer);
        return false;
    }
    return true;
}

// ===========================================================================
//  Contrôles métier
// ===========================================================================
// Pas deux évaluations avec le même nom, le même type et la même date
bool Evaluation::existeDeja() const
{
    QSqlQuery query;
    query.prepare("SELECT COUNT(*) FROM EVALUATION "
                  "WHERE UPPER(NOM) = UPPER(:nom) AND UPPER(TYPE) = UPPER(:type) "
                  "AND DATE_EVALUATION = :date AND ID_EVALUATION <> :id");
    query.bindValue(":nom",  nom);
    query.bindValue(":type", type);
    query.bindValue(":date", dateEvaluation);
    query.bindValue(":id",   id.isEmpty() ? QString("-") : id);
    if (!executer(query) || !query.next())
        return false;
    return query.value(0).toInt() > 0;
}

int Evaluation::nbEquipesLiees(const QString &id)
{
    return compter("SELECT COUNT(*) FROM EQUIPES WHERE ID_EVALUATION = :id", id);
}

int Evaluation::nbEmployesLies(const QString &id)
{
    // Les employés sont rattachés aux évaluations par l'association GERER
    return compter("SELECT COUNT(*) FROM GERER WHERE ID_EVALUATION = :id", id);
}

// ===========================================================================
//  Fonctionnalités avancées
// ===========================================================================
QSqlQueryModel *Evaluation::classementEquipes()
{
    auto *model = new EvaluationModel();
    model->setColonneRang(0);
    model->setColonneNote(2);

    QSqlQuery query;
    query.prepare("SELECT ROW_NUMBER() OVER (ORDER BY ev.NOTE DESC, eq.NOM_EQUIPE) AS RANG, "
                  "       eq.NOM_EQUIPE, ev.NOTE, ev.ID_EVALUATION "
                  "FROM EQUIPES eq JOIN EVALUATION ev ON ev.ID_EVALUATION = eq.ID_EVALUATION "
                  "ORDER BY RANG");
    executer(query);
    model->setQuery(std::move(query));
    model->setHeaderData(0, Qt::Horizontal, QObject::tr("Rang"));
    model->setHeaderData(1, Qt::Horizontal, QObject::tr("Équipe"));
    model->setHeaderData(2, Qt::Horizontal, QObject::tr("Note / 20"));
    model->setHeaderData(3, Qt::Horizontal, QObject::tr("Évaluation"));
    return model;
}

QSqlQueryModel *Evaluation::alertes()
{
    auto *model = new EvaluationModel();
    model->setColonneNote(COL_NOTE);
    model->setColonneDate(COL_DATE);

    QSqlQuery query;
    query.prepare(QString(SELECT_LISTE) + "WHERE ev.NOTE < :seuil ORDER BY ev.NOTE ASC, ev.ID_EVALUATION");
    query.bindValue(":seuil", EvaluationModel::SEUIL_ALERTE);
    executer(query);
    model->setQuery(std::move(query));
    entetesListe(model);
    return model;
}

StatistiquesEvaluation Evaluation::statistiques()
{
    StatistiquesEvaluation s;

    QSqlQuery q1;
    q1.prepare("SELECT COUNT(*), COALESCE(AVG(NOTE), 0), "
               "       SUM(CASE WHEN NOTE >= 16 THEN 1 ELSE 0 END), "
               "       SUM(CASE WHEN NOTE >= 14 AND NOTE < 16 THEN 1 ELSE 0 END), "
               "       SUM(CASE WHEN NOTE >= 10 AND NOTE < 14 THEN 1 ELSE 0 END), "
               "       SUM(CASE WHEN NOTE < 10 THEN 1 ELSE 0 END) "
               "FROM EVALUATION");
    if (executer(q1) && q1.next()) {
        s.total   = q1.value(0).toInt();
        s.moyenne = q1.value(1).toDouble();
        for (int i = 0; i < 4; ++i)
            s.tranches[i] = q1.value(2 + i).toInt();
    }

    const QDate auj = QDate::currentDate();
    QSqlQuery q2;
    q2.prepare("SELECT COUNT(*) FROM EVALUATION WHERE DATE_EVALUATION >= :debut");
    q2.bindValue(":debut", QDate(auj.year(), auj.month(), 1));
    if (executer(q2) && q2.next())
        s.totalCeMois = q2.value(0).toInt();

    QSqlQuery q3;
    q3.prepare("SELECT COUNT(*), SUM(CASE WHEN ID_EVALUATION IS NOT NULL THEN 1 ELSE 0 END) FROM EQUIPES");
    if (executer(q3) && q3.next()) {
        s.totalEquipes    = q3.value(0).toInt();
        s.equipesEvaluees = q3.value(1).toInt();
    }

    QSqlQuery q4;
    q4.prepare("SELECT COUNT(*) FROM EMPLOYES");
    if (executer(q4) && q4.next())
        s.totalEmployes = q4.value(0).toInt();

    // Évaluateurs = employés reliés à au moins une évaluation (association GERER)
    QSqlQuery q4b;
    q4b.prepare("SELECT COUNT(DISTINCT ID_EMPLOYE) FROM GERER");
    if (executer(q4b) && q4b.next())
        s.evaluateurs = q4b.value(0).toInt();

    QSqlQuery q5;
    q5.prepare("SELECT eq.NOM_EQUIPE, ev.NOTE "
               "FROM EQUIPES eq JOIN EVALUATION ev ON ev.ID_EVALUATION = eq.ID_EVALUATION "
               "ORDER BY ev.NOTE DESC, eq.NOM_EQUIPE");
    if (executer(q5))
        while (q5.next())
            s.noteParEquipe.append({q5.value(0).toString(), q5.value(1).toDouble()});

    return s;
}

// ===========================================================================
//  Métier Flyer : podium des équipes (lecture seule, aucune modification)
//  Jointure EQUIPES / EVALUATION grâce à la clé étrangère ID_EVALUATION
// ===========================================================================
QList<LignePodium> Evaluation::podium(int nombre)
{
    QList<LignePodium> liste;

    QSqlQuery query;
    query.prepare("SELECT eq.NOM_EQUIPE, ev.NOTE, ev.NOM, ev.TYPE, ev.ID_EVALUATION "
                  "FROM EQUIPES eq JOIN EVALUATION ev ON ev.ID_EVALUATION = eq.ID_EVALUATION "
                  "ORDER BY ev.NOTE DESC, eq.NOM_EQUIPE");
    if (!executer(query))
        return liste;

    while (query.next() && liste.size() < nombre) {
        LignePodium ligne;
        ligne.equipe       = query.value(0).toString();
        ligne.note         = query.value(1).toDouble();
        ligne.idEvaluation = query.value(4).toString();

        const QString nomJury  = query.value(2).toString().trimmed();
        const QString typeJury = query.value(3).toString().trimmed();
        ligne.jury = !nomJury.isEmpty()  ? nomJury
                   : !typeJury.isEmpty() ? "Jury " + typeJury
                   : ligne.idEvaluation;
        liste.append(ligne);
    }
    return liste;
}

// ===========================================================================
//  Métier « Affectation intelligente » : quel jury pour quelle équipe ?
//  1) on lit les jurys (EVALUATION) et les équipes (EQUIPES) dans la base
//  2) on reconnaît le domaine de chaque jury et de chaque équipe (mots-clés)
//  3) score = compétences de l'équipe qui correspondent au domaine du jury (en %)
//  4) algorithme glouton avec équilibrage : un jury ne reçoit pas trop d'équipes
//  5) « Appliquer » : UPDATE EQUIPES SET ID_EVALUATION (dans une transaction)
//  Aucune table ni colonne ajoutée.
// ===========================================================================
namespace {

struct Domaine { QString nom; QStringList motsCles; };

// Mots-clés de chaque domaine (sans accents, en minuscules)
const QList<Domaine> &domaines()
{
    static const QList<Domaine> liste = {
        {"IA",       {"ia", "intelligence", "python", "data", "donnees", "pytorch", "tensorflow",
                      "vision", "opencv", "machine", "modeles", "imagerie", "sql"}},
        {"Web",      {"web", "react", "angular", "javascript", "node", "flutter", "firebase",
                      "ui", "ux", "html", "css", "java", "spring", "interfaces", "php"}},
        {"IoT",      {"iot", "arduino", "esp32", "raspberry", "capteurs", "mqtt", "embarque",
                      "prototypes", "electronique"}},
        {"Sécurité", {"securite", "cybersecurite", "reseaux", "reseau", "linux", "intrusion",
                      "risques", "cryptographie"}}
    };
    return liste;
}

// « Données d'entraînement » -> {"donnees", "d", "entrainement"}
QStringList motsNormalises(const QString &texte)
{
    const QString decompose = texte.normalized(QString::NormalizationForm_D);
    QString propre;
    for (const QChar c : decompose)
        if (c.category() != QChar::Mark_NonSpacing)
            propre += c;
    static const QRegularExpression separateurs("[^a-z0-9]+");
    return propre.toLower().split(separateurs, Qt::SkipEmptyParts);
}

// Nombre de mots du texte qui sont des mots-clés du domaine
int nbMotsCles(const QStringList &mots, const QStringList &motsCles)
{
    int n = 0;
    for (const QString &m : mots)
        if (motsCles.contains(m))
            ++n;
    return n;
}

// Domaine d'un jury : on regarde le TYPE, puis le NOM, puis la REMARQUE (« Jury IA : … »)
int domaineDuJury(const QString &type, const QString &nom, const QString &remarque)
{
    for (const QString &source : {type, nom, remarque}) {
        const QStringList mots = motsNormalises(source);
        int meilleur = -1, maxi = 0;
        for (int d = 0; d < domaines().size(); ++d) {
            const int n = nbMotsCles(mots, domaines()[d].motsCles);
            if (n > maxi) { maxi = n; meilleur = d; }
        }
        if (meilleur >= 0)
            return meilleur;
    }
    return -1;                                   // domaine inconnu
}

// Score (0 à 100) : part des compétences de l'équipe qui appartiennent au domaine
int scoreEquipe(const QString &competences, int domaine)
{
    const QStringList liste = competences.split(',', Qt::SkipEmptyParts);
    if (liste.isEmpty() || domaine < 0)
        return 0;
    int correspondances = 0;
    for (const QString &competence : liste)
        if (nbMotsCles(motsNormalises(competence), domaines()[domaine].motsCles) > 0)
            ++correspondances;
    return qRound(100.0 * correspondances / liste.size());
}

} // namespace

QList<AffectationEquipe> Evaluation::proposerAffectations()
{
    QList<AffectationEquipe> resultat;

    // ----- 1) Les jurys (EVALUATION) et leur domaine -----
    struct Jury { QString id; QString libelle; int domaine; int charge; };
    QList<Jury> jurys;

    QSqlQuery qJurys;
    qJurys.prepare("SELECT ID_EVALUATION, NOM, TYPE, REMARQUE FROM EVALUATION ORDER BY ID_EVALUATION");
    if (!executer(qJurys))
        return resultat;
    while (qJurys.next()) {
        Jury j;
        j.id      = qJurys.value(0).toString();
        j.domaine = domaineDuJury(qJurys.value(2).toString(), qJurys.value(1).toString(),
                                  qJurys.value(3).toString());
        const QString nom = qJurys.value(1).toString().trimmed();
        j.libelle = j.id + QString::fromUtf8(" · ")
                  + (!nom.isEmpty()    ? nom
                     : j.domaine >= 0  ? "Jury " + domaines()[j.domaine].nom
                                       : QString::fromUtf8("—"));
        j.charge  = 0;
        jurys.append(j);
    }

    auto libelleJury = [&jurys](const QString &id) {
        for (const Jury &j : jurys)
            if (j.id == id)
                return j.libelle;
        return id.isEmpty() ? QString::fromUtf8("—") : id;
    };

    // ----- 2) Les équipes (EQUIPES) et leur meilleur domaine -----
    QSqlQuery qEquipes;
    qEquipes.prepare("SELECT ID_EQUIPE, NOM_EQUIPE, COMPETENCES, ID_EVALUATION FROM EQUIPES ORDER BY NOM_EQUIPE");
    if (!executer(qEquipes))
        return resultat;
    QList<int> domaineEquipe;
    while (qEquipes.next()) {
        AffectationEquipe a;
        a.idEquipe    = qEquipes.value(0).toString();
        a.nomEquipe   = qEquipes.value(1).toString();
        a.competences = qEquipes.value(2).toString();
        a.idActuel    = qEquipes.value(3).toString();
        a.juryActuel  = libelleJury(a.idActuel);

        int meilleur = -1;
        for (int d = 0; d < domaines().size(); ++d) {
            const int s = scoreEquipe(a.competences, d);
            if (s > a.score) { a.score = s; meilleur = d; }
        }
        a.domaine = meilleur >= 0 ? domaines()[meilleur].nom : QString();
        domaineEquipe.append(meilleur);
        resultat.append(a);
    }

    // ----- 3) Capacité d'un jury = équipes du domaine ÷ jurys du domaine (arrondi au-dessus) -----
    QVector<int> capacite(domaines().size(), 0);
    for (int d = 0; d < domaines().size(); ++d) {
        int nbEquipes = 0, nbJurys = 0;
        for (int de : domaineEquipe)  if (de == d) ++nbEquipes;
        for (const Jury &j : jurys)   if (j.domaine == d) ++nbJurys;
        capacite[d] = nbJurys > 0 ? (nbEquipes + nbJurys - 1) / nbJurys : 0;
    }

    // ----- 4) Algorithme glouton : les équipes les plus sûres choisissent d'abord -----
    QList<int> ordre;
    for (int i = 0; i < resultat.size(); ++i)
        ordre.append(i);
    std::stable_sort(ordre.begin(), ordre.end(),
                     [&resultat](int a, int b) { return resultat[a].score > resultat[b].score; });

    for (int i : ordre) {
        AffectationEquipe &a = resultat[i];
        const int d = domaineEquipe[i];

        a.idPropose = a.idActuel;                        // par défaut : on ne change rien
        if (d < 0 || a.score == 0)
            continue;                                    // aucune compétence reconnue

        int choix = -1;
        // on garde le jury actuel s'il est du bon domaine et pas surchargé
        for (int k = 0; k < jurys.size(); ++k)
            if (jurys[k].id == a.idActuel && jurys[k].domaine == d && jurys[k].charge < capacite[d])
                choix = k;
        // sinon : le jury du domaine qui a le moins d'équipes
        if (choix < 0)
            for (int k = 0; k < jurys.size(); ++k)
                if (jurys[k].domaine == d && (choix < 0 || jurys[k].charge < jurys[choix].charge))
                    choix = k;
        if (choix < 0)
            continue;                                    // aucun jury de ce domaine

        ++jurys[choix].charge;
        a.idPropose = jurys[choix].id;
    }

    for (AffectationEquipe &a : resultat) {
        a.juryPropose = libelleJury(a.idPropose);
        a.aChanger    = !a.idPropose.isEmpty() && a.idPropose != a.idActuel;
    }
    return resultat;
}

bool Evaluation::appliquerAffectations(const QList<AffectationEquipe> &liste)
{
    // Tout ou rien : si une mise à jour échoue, on annule les autres (rollback)
    QSqlDatabase db = QSqlDatabase::database();
    const bool enTransaction = db.transaction();

    for (const AffectationEquipe &a : liste) {
        if (!a.aChanger)
            continue;
        QSqlQuery query;
        query.prepare("UPDATE EQUIPES SET ID_EVALUATION = :evaluation WHERE ID_EQUIPE = :equipe");
        query.bindValue(":evaluation", a.idPropose);
        query.bindValue(":equipe",     a.idEquipe);
        if (!executer(query)) {
            if (enTransaction)
                db.rollback();
            return false;
        }
    }
    if (enTransaction && !db.commit()) {
        g_erreur = db.lastError().text();
        db.rollback();
        return false;
    }
    return true;
}

QList<ResumeEvaluation> Evaluation::dernieres(int nombre)
{
    QSqlQuery query;
    query.prepare(QString(SELECT_LISTE) + ORDRE_RECENTES);
    if (!executer(query))
        return {};
    return lireResumes(query, nombre);
}

// ===========================================================================
//  SCÉNARIO ARDUINO « CLAVIER DU JURY »
//  Le jury tape au clavier : code employé -> numéro d'évaluation -> note.
//  Chaque saisie est vérifiée ici dans la base avant l'enregistrement.
// ===========================================================================

// Cherche l'employé : le code tapé tel quel (« 001 »), puis complété à 3 chiffres (« 1 » -> « 001 »)
bool Evaluation::trouverEmploye(const QString &code, QString &idEmploye, QString &nomComplet)
{
    const QStringList essais = {code.trimmed(), code.trimmed().rightJustified(3, QChar('0'))};
    for (const QString &essai : essais) {
        QSqlQuery query;
        query.prepare("SELECT ID_EMPLOYE, NOM, PRENOM FROM EMPLOYES WHERE TRIM(ID_EMPLOYE) = :id");
        query.bindValue(":id", essai);
        if (executer(query) && query.next()) {
            idEmploye  = query.value(0).toString().trimmed();
            nomComplet = (query.value(2).toString().trimmed() + " " + query.value(1).toString().trimmed()).trimmed();
            return true;
        }
    }
    return false;
}

// Évaluations que l'employé a le droit de noter :
//  - association GERER (employé évaluateur de l'évaluation)
//  - ou colonne EMPLOYES.POSTE qui contient l'identifiant de l'évaluation (ex. « EV01 »)
QStringList Evaluation::evaluationsDuJury(const QString &idEmploye)
{
    QStringList liste;

    QSqlQuery gerer;
    gerer.prepare("SELECT ID_EVALUATION FROM GERER WHERE TRIM(ID_EMPLOYE) = :id");
    gerer.bindValue(":id", idEmploye);
    if (executer(gerer))
        while (gerer.next()) {
            const QString ev = gerer.value(0).toString().trimmed().toUpper();
            if (!ev.isEmpty() && !liste.contains(ev))
                liste.append(ev);
        }

    QSqlQuery poste;
    poste.prepare("SELECT ev.ID_EVALUATION FROM EMPLOYES em, EVALUATION ev "
                  "WHERE TRIM(em.ID_EMPLOYE) = :id AND UPPER(TRIM(em.POSTE)) = UPPER(ev.ID_EVALUATION)");
    poste.bindValue(":id", idEmploye);
    if (executer(poste))
        while (poste.next()) {
            const QString ev = poste.value(0).toString().trimmed().toUpper();
            if (!ev.isEmpty() && !liste.contains(ev))
                liste.append(ev);
        }

    liste.sort();
    return liste;
}

// Le clavier n'a que des chiffres : « 5 » ou « 05 » -> « EV05 »
QString Evaluation::idEvaluationDepuisClavier(const QString &chiffres)
{
    return QString("EV%1").arg(chiffres.trimmed().toInt(), 2, 10, QChar('0'));
}

// Enregistre la note saisie au clavier (seule la colonne NOTE change)
bool Evaluation::enregistrerNoteJury(const QString &idEvaluation, double nouvelleNote)
{
    if (nouvelleNote < 0.0 || nouvelleNote > NOTE_MAX) {
        g_erreur = QObject::tr("La note doit être comprise entre 0 et 20.");
        return false;
    }

    QSqlQuery query;
    query.prepare("UPDATE EVALUATION SET NOTE = :note WHERE ID_EVALUATION = :id");
    query.bindValue(":note", nouvelleNote);
    query.bindValue(":id",   idEvaluation);
    if (!executer(query))
        return false;
    if (query.numRowsAffected() == 0) {
        g_erreur = QObject::tr("Aucune évaluation ne correspond à l'identifiant %1.").arg(idEvaluation);
        return false;
    }
    return true;
}

// Recherche au clavier (touche A) : noms des équipes notées par ce jury
// Jointure EQUIPES / EVALUATION grâce à la clé étrangère ID_EVALUATION
QStringList Evaluation::equipesDuJury(const QString &idEvaluation)
{
    QStringList noms;
    QSqlQuery query;
    query.prepare("SELECT eq.NOM_EQUIPE FROM EQUIPES eq "
                  "JOIN EVALUATION ev ON ev.ID_EVALUATION = eq.ID_EVALUATION "
                  "WHERE ev.ID_EVALUATION = :id ORDER BY eq.NOM_EQUIPE");
    query.bindValue(":id", idEvaluation);
    if (executer(query))
        while (query.next())
            noms.append(query.value(0).toString().trimmed());
    return noms;
}

// ===========================================================================
//  Types proposés dans le formulaire (ceux de la base + thématiques des projets)
// ===========================================================================
QStringList Evaluation::listeTypes()
{
    QStringList types = {"IA", "Web", "IoT", "Securite"};
    QSqlQuery query;
    query.prepare("SELECT DISTINCT TYPE FROM EVALUATION WHERE TYPE IS NOT NULL");
    if (executer(query))
        while (query.next()) {
            const QString t = query.value(0).toString().trimmed();
            if (!t.isEmpty() && !types.contains(t, Qt::CaseInsensitive))
                types.append(t);
        }
    return types;
}

// ===========================================================================
// Classe EvaluationModel
// ===========================================================================

EvaluationModel::EvaluationModel(QObject *parent) : QSqlQueryModel(parent)
{
}

// Note sur 20 -> 0 à 5 étoiles (4 points par étoile)
QString EvaluationModel::etoiles(double note)
{
    const int pleines = qBound(0, static_cast<int>(note / 4.0 + 0.3), 5);
    return QString::fromUtf8("★").repeated(pleines) + QString::fromUtf8("☆").repeated(5 - pleines);
}

QVariant EvaluationModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid())
        return QVariant();

    const QVariant brut = QSqlQueryModel::data(index, Qt::DisplayRole);
    const int col = index.column();

    // Note de la ligne (sert aussi à colorer toute la ligne en cas d'alerte)
    double noteLigne = -1;
    if (m_colNote >= 0)
        noteLigne = QSqlQueryModel::data(this->index(index.row(), m_colNote), Qt::DisplayRole).toDouble();
    const bool alerte = noteLigne >= 0 && noteLigne < SEUIL_ALERTE;

    // Colonne ajoutée par la vue (« Actions ») : pas de texte, seulement le fond d'alerte
    if (col == m_colActions)
        return (role == Qt::BackgroundRole && alerte) ? QVariant(QBrush(QColor(110, 39, 48, 70))) : QVariant();

    switch (role) {
    case Qt::DisplayRole:
        if (col == m_colNote) {
            const double n = brut.toDouble();
            return etoiles(n) + "   " + QString::number(n, 'f', 1) + " / 20"
                   + (alerte ? QString::fromUtf8("  ⚠") : QString());
        }
        if (col == m_colRang) {
            const int r = brut.toInt();
            if (r == 1) return QString::fromUtf8("🥇");
            if (r == 2) return QString::fromUtf8("🥈");
            if (r == 3) return QString::fromUtf8("🥉");
            return QString::number(r);
        }
        if (brut.isNull() || brut.toString().trimmed().isEmpty())
            return QString::fromUtf8("—");                     // valeur vide dans la base
        if (col == m_colDate) {
            const QDate d = brut.toDate().isValid() ? brut.toDate() : brut.toDateTime().date();
            return d.isValid() ? d.toString("dd/MM/yyyy") : brut.toString();
        }
        if (brut.userType() == QMetaType::Double) {
            const double v = brut.toDouble();
            return (v == std::floor(v)) ? QString::number(static_cast<qlonglong>(v))
                                        : QString::number(v, 'f', 1);
        }
        return brut;

    case Qt::ForegroundRole:
        if (col == m_colNote)
            return QBrush(alerte ? QColor(modeClair ? "#C0392B" : "#ff8a8a")
                                 : QColor(modeClair ? "#182433" : "#FFFFFF"));
        return QVariant();

    case Qt::BackgroundRole:
        if (alerte)
            return QBrush(QColor(110, 39, 48, 70));
        return QVariant();

    case Qt::TextAlignmentRole:
        if (col == m_colRang)
            return int(Qt::AlignCenter);
        return int(Qt::AlignLeft | Qt::AlignVCenter);

    case Qt::UserRole:          // valeur brute (pour le code)
        return brut;

    default:
        return QSqlQueryModel::data(index, role);
    }
}
