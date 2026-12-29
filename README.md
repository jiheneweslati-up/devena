# Devena — Module Évaluation (Qt / C++ / Oracle)

Module réalisé d'après l'**Atelier 3 : CRUD (architecture Modèle-Vue)**.

## Architecture Modèle-Vue (3 sources + 3 en-têtes)
| Fichier | Contenu | Rôle |
|---|---|---|
| `connexion.h / connexion.cpp` | classe `Connection` (Singleton) + base de démonstration | Une seule connexion à la BD (QODBC → Oracle), secours SQLite si Oracle est indisponible |
| `evaluation.h / evaluation.cpp` | classe `Evaluation` + classe `EvaluationModel` | **Modèle** : toutes les requêtes SQL (préparées, `bindValue`) et la mise en forme du tableau |
| `header.h` | thème, widget `ChartView`, déclaration de `MainWindow` | **Vue** (déclarations), code découpé en zones `// === MODULE XXX ===` |
| `main.cpp` | `main()` + implémentation de `MainWindow` | Lancement de l'appli et **Vue** (aucune requête SQL) |
| `arduino.h / arduino.cpp` | classe `Arduino` (atelier Qt / Arduino) | Liaison série USB avec la carte (`QSerialPort`, 9600 bauds) |
| `arduino/devena_jury/devena_jury.ino` | programme de la carte Arduino | Scénario « clavier du jury » (côté Arduino IDE) |
| `mainwindow.ui` | **un seul .ui** pour tous les modules | stackedWidget principal : une page par module |

## Entité gérée : EVALUATION (base commune `database/devena.sql`, schéma DEVENA)
`EVALUATION (ID_EVALUATION, NOTE, REMARQUE, DATE_EVALUATION, NOM, TYPE)`
`EQUIPES (..., #ID_EVALUATION, #ID_PROJET)` · `GERER (#ID_EMPLOYE, #ID_EVALUATION, ID_GERER)` ·
`EMPLOYES (ID_EMPLOYE, NOM, PRENOM, MOT_DE_PASSE, POSTE)` · `PROJETS` · `PARTICIPANTS (..., #ID_EQUIPE)`

| CRUD | Méthode (classe Evaluation) | Requête |
|---|---|---|
| Create | `bool ajouter()` | `INSERT INTO EVALUATION … VALUES (:id, :note, :remarque, :date, :nom, :type)` (id EV05, EV06… généré) |
| Read | `QSqlQueryModel* afficher(recherche, tri, période)` | `SELECT … , (SELECT COUNT(*) FROM EQUIPES …) FROM EVALUATION` |
| Update | `bool modifier()` | `UPDATE EVALUATION SET … WHERE ID_EVALUATION = :id` |
| Delete | `bool supprimer(QString id)` | `DELETE FROM EVALUATION WHERE ID_EVALUATION = :id` (refusé si des équipes ou des employés via GERER y sont liés) |

Après chaque ajout / modification / suppression réussi, la vue appelle `actualiserEvaluations()`
qui ré-exécute `afficher()` (actualisation de l'affichage, cf. atelier).

## Interface (sans fenêtres de dialogue, avec un QStackedWidget)
1. **Liste** : tableau (QTableView), recherche, tri, filtre par période ; colonne **Actions**
   sur chaque ligne (✎ Modifier · 🗑 Supprimer · 📄 Fiche PDF). Les boutons « + Nouvelle évaluation »
   et « 🖼 Flyer » sont à côté des onglets.
2. **Ajouter / Modifier** : formulaire intégré (nom, type, note /20, date, remarque)
3. **Classement & alertes** : podium des équipes (note de leur évaluation) + évaluations avec note < 10/20

## Contrôles de saisie (C++) et contraintes (BD)
- Nom et type obligatoires (20 caractères max) · note entre 0 et 20 · date valide et pas dans le futur
- Remarque de 3 à 200 caractères avec au moins une lettre
- Règles métier : pas deux évaluations avec même nom + type + date ; suppression interdite si l'évaluation est utilisée
- Côté Oracle : clés primaires / étrangères, `CHECK (NOTE BETWEEN 0 AND 20)`, `NOT NULL`…

## Fonctionnalités avancées
Recherche multicritère + tri + période · Export PDF (liste, fiche, alertes) au thème sombre de
l'interface (dessin `QPainter`) · Statistiques au style commun de l'équipe (cartes : Évaluations,
Notes des équipes (top 5), Répartition des notes, Dernières évaluations) · Classement des équipes · Alertes

### Métier Flyer (affiche PNG)
Bouton « 🖼 Flyer » (menu `QMenu`) : *Flyer de l'évaluation sélectionnée* (logo Devena, nom,
ID, type, note avec étoiles et badge Excellent / Très bien / Passable / À améliorer, date) ou
*Flyer des gagnants* (podium des 3 meilleures équipes). Dessin avec `QPainter` sur une `QImage`,
aperçu puis export PNG. Données lues par `Evaluation::podium()` (jointure EQUIPES / EVALUATION,
lecture seule : aucune modification de la base).

### Métier Affectation intelligente (quel jury pour quelle équipe ?)
Bouton « 🧠 Affectation intelligente des équipes » (onglet Classement) : l'application lit les jurys
(`EVALUATION`) et les équipes (`EQUIPES`), reconnaît le domaine de chacun (IA, Web, IoT, Sécurité) par
mots-clés, calcule un score de correspondance (compétences / domaine) et propose le meilleur jury avec
un algorithme glouton qui équilibre le nombre d'équipes par jury. « Appliquer » enregistre les
changements (`UPDATE EQUIPES SET ID_EVALUATION`) dans une transaction (tout ou rien).
Aucune table ni colonne ajoutée.

### Métier Grille de notation par critères (sans lien avec la base)
Bouton « 🎯 Grille de notation » à côté du champ Note : le jury note 5 critères (Innovation, Qualité
technique, Présentation, Impact, Travail d'équipe) de 0 à 10 avec des curseurs (`QSlider`), chacun avec
un coefficient (`QSpinBox`). La note /20 est la moyenne pondérée, calculée en direct, avec un graphique
radar (`QPolarChart`) et une remarque générée automatiquement (points forts / à améliorer).
« Utiliser cette note » remplit le formulaire. Les modèles de grille (coefficients) sont enregistrés et
chargés dans un fichier JSON (`QJsonDocument`). Les dernières valeurs sont gardées en mémoire.

### Scénario Arduino « clavier du jury » (Input + Output, avec la base)
Matériel : Arduino Uno, clavier 4x4, LED bleue (pin 10), LED rouge (pin 11), 2 résistances 220 Ω.
Câblage du clavier vérifié par calibration : lignes → pins 2, 3, 4, 5 ; colonnes → pins 6, 7, 8, 9.

| Étape | Jury (clavier) | Arduino → Qt | Qt + base Oracle | Qt → Arduino |
|---|---|---|---|---|
| 1 | code employé puis `#` | `EMP:001` | `SELECT` EMPLOYES + évaluations du jury (GERER / POSTE) | `OK` ou `ERR` |
| 2 | numéro d'évaluation puis `#` | `EVA:5` | `EV05` existe ? le jury en fait partie ? | `OK` ou `ERR` |
| 3 | note (`*` = virgule) puis `#` | `NOTE:15.5` | `UPDATE EVALUATION SET NOTE` | `BLEU` (≥ 10) ou `ROUGE` (< 10) |

Touches : `0-9` chiffres · `*` virgule · `#` valider · `C` effacer · `D` annuler tout.
Qt : bouton **⌨ Clavier jury** (en haut de la page) → fenêtre avec les 3 étapes, la saisie en direct
et le journal des échanges. La lecture se fait avec le signal `readyRead()` du `QSerialPort`.
Fermer la fenêtre libère le port COM (le Moniteur série de l'Arduino IDE doit être fermé pendant l'utilisation).

### Métier Chrono (temps de saisie limité)
`QTimer` (signal `timeout()` chaque seconde) dans le formulaire : 2 min 30 pour un ajout,
1 min 30 pour une modification. À 30 s : bandeau rouge + bip ; à 3 s : grands chiffres 3… 2… 1… ;
à 0 : le formulaire recommence depuis le début (rien n'est enregistré).

## Mise en place
1. **SQL Developer** : connecté en `Devena` (mot de passe `esprit2006`), exécuter tout
   `database/devena.sql` (F5 / « Exécuter le script »).
2. **ODBC 64 bits** : source utilisateur `Devena` (pilote Oracle, TNS `localhost:1521/XE`,
   User ID `Devena`) → *Test Connection*.
3. Qt Creator → `Devena.pro` → kit MinGW 64-bit → **Ctrl + R** → « Connexion réussie ».
   Connexion dans `connexion.cpp` : source `Devena`, utilisateur `Devena`, mot de passe `esprit2006`.

4. **Arduino** : ouvrir `arduino/devena_jury/devena_jury.ino` dans l'Arduino IDE, carte « Arduino Uno »,
   port COM5 → Téléverser. Dans `Devena.pro` : `QT += serialport` (module **Qt Serial Port** installé
   avec le Maintenance Tool de Qt si qmake affiche « Unknown module(s) in QT: serialport »).

Si la connexion échoue, l'appli démarre sur la **base de démonstration** (indicateur jaune
en haut) : tout fonctionne mais rien n'est enregistré dans Oracle.

## Mode clair
Bouton « ☀ Mode clair » en haut de la page Évaluation : toute l'application passe du thème sombre au
thème clair (et inversement). `Theme::feuilleDeStyleClaire()` reprend les mêmes règles que
`Theme::feuilleDeStyle()` avec les couleurs claires (`Theme::versClair()`), qui convertit aussi les
styles écrits dans le code. Les flyers et les PDF gardent le thème sombre de Devena.

## Thème et dimensions (communs à l'équipe)
- Fenêtre 1400 × 900, barre latérale de 220 px, menu : Tableau de bord, Employés, Participants,
  Équipe, Projet, Évaluation, Paramètre.
- Palette : fond `#050B14`, barre latérale `#030914`, cartes `#091522`, accent `#18D9EF`
  (définie une seule fois dans `header.h`, `Theme::feuilleDeStyle()`).

## Intégration (guide d'intégration collaborative)
- Un seul `mainwindow.ui` : chaque module a sa page dans `stackedPages`.
- Navigation (barre latérale) dans la zone « SLOTS GÉNÉRAUX » de `main.cpp`.
- Chaque étudiant ajoute **sa classe métier** (`equipe.h/.cpp`, `projet.h/.cpp`…) et écrit
  **uniquement dans sa zone** `// === MODULE XXX ===` de `header.h` et `main.cpp`.
- Même configuration de connexion pour toute l'équipe (`connexion.cpp`) : même source ODBC `Devena`,
  même utilisateur `Devena`, même mot de passe `esprit2006`.

## GitHub (jamais d'« upload »)
```
git pull origin main          # toujours avant de commencer
git add -A
git commit -m "Module Evaluation : CRUD + métiers"
git pull origin main          # récupérer le travail des autres avant de pousser
git push origin main
```

## Version intégrée dans l'application Devena (branche `main`)
Le dossier `version_integree/` contient le module Évaluation tel qu'il est intégré dans
l'application commune de l'équipe (`main` → `modules/evaluations`) :
- `evaluationswindow.cpp/.h/.ui` : la page Évaluations dans la fenêtre principale de Devena
  (menu commun, droits d'accès par rôle : seuls l'admin et les jurys EV01–EV04 modifient) ;
- `evaluation.cpp/.h` : le modèle (requêtes Oracle préparées sur `EVALUATION`, `EQUIPES`, `GERER`) ;
- `arduinojury.cpp/.h` : le scénario Arduino « clavier du jury » relié à la page.

Cette version dépend du reste de l'application (connexion commune, SessionManager, thème) :
elle se compile depuis la branche `main` (`devena.pro`), pas seule.
La version autonome du module reste à la racine de cette branche.
