#include "connection.h"

#include <QCoreApplication>
#include <QDir>
#include <QSettings>

// Ctor
// Initialise l'attribut `db` avec le driver ODBC (Oracle).
// Utilise un nom de connexion unique "devena_conn" pour éviter les conflits
// si Qt détecte une tentative d'enregistrement d'une connexion déjà existante.
// On le fait dans le constructeur pour que `db` soit stocké dans le Singleton.
// Cela signifie que la même instance de `QSqlDatabase` sera utilisée partout dans l'application
// via le Singleton, au lieu de créer une nouvelle connexion à chaque fois.
Connection::Connection() {
    // Vérifie si une connexion nommée existe déjà pour éviter les duplicatas
    if (QSqlDatabase::contains("devena_conn")) {
        db = QSqlDatabase::database("devena_conn");
    } else {
        db = QSqlDatabase::addDatabase("QODBC", "devena_conn");
    }
}

//Dtor
// Ferme la connexion si elle est encore ouverte lorsque l'objet est détruit
Connection::~Connection() {
    if (db.isOpen())
        db.close(); // Libère proprement les ressources
}

// --- Accès à l'instance unique du Singleton ---
// Utilise la technique "Meyers Singleton" : instance statique locale
// Elle est créée la première fois qu'on appelle createInstance()
// et reste vivante pendant toute la durée du programme (thread-safe en C++11+)
Connection& Connection::createInstance() {
    static Connection instance;  // Instance unique du Singleton
    return instance; // Retourne une référence à cette instance
}


bool Connection::createConnection() {
    // Reglages propres a chaque PC : devena_db.ini (non suivi par git), cherche a cote de
    // l'executable puis dans les dossiers parents. Sans ce fichier : valeurs par defaut.
    QString chemin;
    QDir dossier(QCoreApplication::applicationDirPath());
    for (int niveau = 0; niveau < 5 && chemin.isEmpty(); ++niveau) {
        if (dossier.exists("devena_db.ini")) chemin = dossier.filePath("devena_db.ini");
        else if (!dossier.cdUp()) break;
    }
    const QSettings reglages(chemin, QSettings::IniFormat);
    db.setDatabaseName(reglages.value("oracle/dsn", "devena").toString());          // source ODBC de Windows
    db.setUserName(reglages.value("oracle/utilisateur", "devena").toString());
    db.setPassword(reglages.value("oracle/mot_de_passe", "esprit2006").toString());

    if (db.open()) {
        // Les modules Equipes (Alaa) et Projets (Jihene) utilisent la connexion
        // par defaut de Qt : on l'ouvre aussi, avec les memes parametres.
        if (!QSqlDatabase::contains(QSqlDatabase::defaultConnection)) {
            QSqlDatabase defaut = QSqlDatabase::addDatabase("QODBC");
            defaut.setDatabaseName(db.databaseName());
            defaut.setUserName(db.userName());
            defaut.setPassword(db.password());
            // Les NUMBER Oracle sont lus en double (evite "4,6" / "4.6" dans les Evaluations)
            defaut.setNumericalPrecisionPolicy(QSql::LowPrecisionDouble);
            if (!defaut.open())
                qDebug() << "[Devena] Connexion par defaut non ouverte :" << defaut.lastError().text();
        }
        qDebug() << "[Devena] Connexion Oracle/ODBC établie via DSN :" << db.databaseName();
        return true;
    }

    qDebug() << "[Devena] Échec de la connexion Oracle/ODBC :" << db.lastError().text();
    return false;
}

