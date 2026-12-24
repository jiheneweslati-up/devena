#include "faceid.h"

#include <QCoreApplication>
#include <QDialog>
#include <QDir>
#include <QEventLoop>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPair>
#include <QLabel>
#include <QProcess>
#include <QPushButton>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QVBoxLayout>
#include <cstring>
#include <QtMath>

namespace {

QSqlDatabase base() { return QSqlDatabase::database("devena_conn"); }

QString encoder(const QVector<float> &v)
{
    return QString::fromLatin1(QByteArray(reinterpret_cast<const char *>(v.constData()),
                                          int(v.size() * sizeof(float))).toBase64());
}

QVector<float> decoder(const QString &texte)
{
    const QByteArray brut = QByteArray::fromBase64(texte.trimmed().toLatin1());
    QVector<float> v(int(brut.size() / int(sizeof(float))));
    memcpy(v.data(), brut.constData(), size_t(v.size()) * sizeof(float));
    return v;
}

double cosinus(const QVector<float> &a, const QVector<float> &b)
{
    if (a.isEmpty() || a.size() != b.size()) return -1.0;
    double ab = 0, aa = 0, bb = 0;
    for (int i = 0; i < a.size(); ++i) { ab += a[i]*b[i]; aa += a[i]*a[i]; bb += b[i]*b[i]; }
    if (aa <= 0 || bb <= 0) return -1.0;
    return ab / (qSqrt(aa) * qSqrt(bb));
}

// Cherche faceid/face_service.py a cote de l'executable ou dans les dossiers parents
// (Qt Creator lance l'application depuis build/.../debug).
QString cheminScript()
{
    QDir d(QCoreApplication::applicationDirPath());
    for (int niveau = 0; niveau < 5; ++niveau) {
        const QString f = d.filePath("faceid/face_service.py");
        if (QFileInfo::exists(f)) return f;
        if (!d.cdUp()) break;
    }
    return QString();
}

// Trouve un Python qui fonctionne vraiment. Sous Windows, "py" ou "python" peuvent n'etre
// que des raccourcis qui proposent d'installer Python : on teste chaque candidat avec --version.
bool pythonFonctionne(const QString &programme, const QStringList &arguments)
{
    QProcess test;
    test.start(programme, QStringList(arguments) << "--version");
    if (!test.waitForFinished(8000)) { test.kill(); return false; }
    const QString sortie = QString::fromLocal8Bit(test.readAllStandardOutput() + test.readAllStandardError());
    return test.exitStatus() == QProcess::NormalExit && test.exitCode() == 0
           && sortie.contains("Python 3");
}

bool programmePython(QString &programme, QStringList &arguments)
{
    static QString progMemo;
    static QStringList argsMemo;
    if (!progMemo.isEmpty()) { programme = progMemo; arguments = argsMemo; return true; }

    QList<QPair<QString, QStringList>> candidats;
    // Installations classiques de python.org / winget (par utilisateur, puis pour tous)
    const QStringList racines = {
        QDir::fromNativeSeparators(qEnvironmentVariable("LOCALAPPDATA")) + "/Programs/Python",
        QDir::fromNativeSeparators(qEnvironmentVariable("ProgramFiles"))};
    for (const QString &racine : racines) {
        if (racine.startsWith('/') || racine.isEmpty()) continue;
        QDir dossier(racine);
        const QStringList versions = dossier.entryList({"Python3*"}, QDir::Dirs, QDir::Name | QDir::Reversed);
        for (const QString &v : versions) {
            const QString exe = dossier.filePath(v + "/python.exe");
            if (QFileInfo::exists(exe)) candidats.append({exe, {}});
        }
    }
    const QString py = QStandardPaths::findExecutable("py");
    if (!py.isEmpty()) candidats.append({py, {"-3"}});
    const QString python = QStandardPaths::findExecutable("python");
    if (!python.isEmpty()) candidats.append({python, {}});

    for (const auto &c : candidats) {
        if (pythonFonctionne(c.first, c.second)) {
            progMemo = programme = c.first;
            argsMemo = arguments = c.second;
            return true;
        }
    }
    return false;
}

} // namespace

namespace FaceId {

bool capturer(QWidget *parent, QVector<float> &signature, QString &erreur)
{
    signature.clear();
    const QString script = cheminScript();
    if (script.isEmpty()) {
        erreur = "Le dossier faceid (face_service.py) est introuvable à côté de l'application.";
        return false;
    }
    QString programme;
    QStringList arguments;
    if (!programmePython(programme, arguments)) {
        erreur = "Python est introuvable. Installez Python puis lancez faceid\\installer_faceid.bat.";
        return false;
    }
    arguments << script << "capture";

    QProcess processus;
    processus.setWorkingDirectory(QFileInfo(script).absolutePath());

    // Petite fenetre d'attente pendant que la camera est ouverte
    QDialog attente(parent);
    attente.setWindowTitle("Reconnaissance faciale");
    attente.setModal(true);
    attente.setStyleSheet("QDialog{background:#0b1220;} QLabel{color:#e2e8f0;font-size:13px;}"
                          "QPushButton{background:transparent;color:#94a3b8;border:1px solid #1e3a5f;"
                          "border-radius:8px;padding:8px 14px;}");
    auto *lay = new QVBoxLayout(&attente);
    lay->setContentsMargins(22, 18, 22, 18);
    auto *texte = new QLabel("La fenêtre de la caméra s'ouvre…\n"
                             "1. Tournez lentement la tête d'un côté puis de l'autre\n"
                             "2. Regardez la caméra de face");
    lay->addWidget(texte);
    auto *annuler = new QPushButton("Annuler");
    lay->addWidget(annuler);
    QObject::connect(annuler, &QPushButton::clicked, &attente, [&] { processus.kill(); });
    QObject::connect(&processus, &QProcess::finished,
                     &attente, &QDialog::accept);
    QObject::connect(&processus, &QProcess::errorOccurred, &attente, [&](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) attente.reject();
    });

    processus.start(programme, arguments);
    if (!processus.waitForStarted(5000)) {
        erreur = "Impossible de lancer Python : " + processus.errorString();
        return false;
    }
    attente.exec();
    if (processus.state() != QProcess::NotRunning) {
        processus.kill();
        processus.waitForFinished(2000);
    }

    // Derniere ligne JSON de la sortie standard
    const QList<QByteArray> lignes = processus.readAllStandardOutput().trimmed().split('\n');
    QJsonObject resultat;
    for (int i = lignes.size() - 1; i >= 0 && resultat.isEmpty(); --i)
        resultat = QJsonDocument::fromJson(lignes[i].trimmed()).object();

    if (resultat.isEmpty()) {
        const QString detail = QString::fromLocal8Bit(processus.readAllStandardError()).trimmed();
        erreur = detail.isEmpty() ? "Capture annulée." : "Erreur Python :\n" + detail.right(400);
        return false;
    }
    if (!resultat.value("ok").toBool()) {
        erreur = resultat.value("error").toString();
        return false;
    }
    signature = decoder(resultat.value("embedding").toString());
    if (signature.size() != resultat.value("dim").toInt() || signature.isEmpty()) {
        erreur = "Signature faciale invalide.";
        signature.clear();
        return false;
    }
    return true;
}

bool enregistrer(const QString &idEmploye, const QVector<float> &signature, QString &erreur)
{
    QSqlDatabase db = base();
    if (!db.isOpen()) { erreur = "Base de données non disponible."; return false; }
    QSqlQuery q(db);
    q.prepare("MERGE INTO VISAGE_EMPLOYE v "
              "USING (SELECT TRIM(:id) AS ID_EMPLOYE FROM DUAL) s ON (v.ID_EMPLOYE = s.ID_EMPLOYE) "
              "WHEN MATCHED THEN UPDATE SET v.EMBEDDING = :emb1, v.DATE_ENREGISTREMENT = SYSDATE "
              "WHEN NOT MATCHED THEN INSERT (ID_EMPLOYE, EMBEDDING, DATE_ENREGISTREMENT) "
              "VALUES (s.ID_EMPLOYE, :emb2, SYSDATE)");
    const QString texte = encoder(signature);
    q.bindValue(":id", idEmploye);
    q.bindValue(":emb1", texte);
    q.bindValue(":emb2", texte);
    if (!q.exec()) {
        erreur = q.lastError().text();
        if (erreur.contains("ORA-00942"))
            erreur = "La table VISAGE_EMPLOYE n'existe pas. Exécutez faceid\\creer_table_visage.sql.";
        return false;
    }
    return true;
}

bool supprimer(const QString &idEmploye, QString &erreur)
{
    QSqlDatabase db = base();
    if (!db.isOpen()) { erreur = "Base de données non disponible."; return false; }
    QSqlQuery q(db);
    q.prepare("DELETE FROM VISAGE_EMPLOYE WHERE ID_EMPLOYE = TRIM(:id)");
    q.bindValue(":id", idEmploye);
    if (!q.exec()) { erreur = q.lastError().text(); return false; }
    return true;
}

bool estEnregistre(const QString &idEmploye)
{
    QSqlDatabase db = base();
    if (!db.isOpen()) return false;
    QSqlQuery q(db);
    q.prepare("SELECT COUNT(*) FROM VISAGE_EMPLOYE WHERE ID_EMPLOYE = TRIM(:id)");
    q.bindValue(":id", idEmploye);
    return q.exec() && q.next() && q.value(0).toInt() > 0;
}

QString identifier(const QVector<float> &signature, double *score, QString &erreur)
{
    if (score) *score = -1.0;
    QSqlDatabase db = base();
    if (!db.isOpen()) { erreur = "Base de données non disponible."; return QString(); }
    QSqlQuery q(db);
    if (!q.exec("SELECT ID_EMPLOYE, EMBEDDING FROM VISAGE_EMPLOYE")) {
        erreur = q.lastError().text();
        if (erreur.contains("ORA-00942"))
            erreur = "La table VISAGE_EMPLOYE n'existe pas. Exécutez faceid\\creer_table_visage.sql.";
        return QString();
    }
    QString meilleurId;
    double meilleur = -1.0;
    int nombre = 0;
    while (q.next()) {
        ++nombre;
        const double s = cosinus(signature, decoder(q.value(1).toString()));
        if (s > meilleur) { meilleur = s; meilleurId = q.value(0).toString().trimmed(); }
    }
    if (score) *score = meilleur;
    if (nombre == 0) { erreur = "Aucun visage n'est encore enregistré."; return QString(); }
    if (meilleur < SEUIL) { erreur = "Visage non reconnu."; return QString(); }
    return meilleurId;
}

} // namespace FaceId
