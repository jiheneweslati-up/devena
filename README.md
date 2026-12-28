# Devena — module de Rayan Trabelsi

Login, tableau de bord et gestion des employés de l'application **Devena — Smart Hackathon** (Qt 6.7.3, MinGW, Oracle via ODBC).
L'application complète, avec les modules des autres membres, est sur la branche `main`.

## Fonctionnalités
- **Login** animé (thème hackathon), vérifié en base Oracle ; blocage 30 s après 5 échecs.
- **Droits d'accès par rôle** (colonne `POSTE`) : `ADMIN` = tous les modules ; jurys `EV01`–`EV04` = Évaluations en écriture, autres modules en lecture seule, pas d'accès aux employés.
- **Mot de passe oublié par email** : ID + email vérifiés en base, code à 6 chiffres envoyé par Gmail (SMTP), valable 5 minutes, 3 essais.
- **Connexion par reconnaissance faciale** : Python + OpenCV (YuNet, SFace), vérification de vivacité ; seule une signature de 128 nombres est stockée (table `VISAGE_EMPLOYE`), jamais la photo.
- **Mode sombre / mode clair** (tableau de bord et Employés, synchronisés) : sombre par défaut ; le mode clair utilise un fond gris-bleu doux et un cyan adouci, moins fatigant pour les yeux.
- **Employés** : CRUD Oracle (ID, nom, prénom, mot de passe, poste, email, téléphone, date d'embauche, salaire), recherche, tri (« Trier par » + croissant/décroissant), statistiques, export PDF de la liste et fiche PDF par employé.

- **Arduino — Quiz Devena (partie sortie)** : bouton « ◆ Quiz Arduino » du tableau de bord. La classe `Arduino` (`arduino.cpp/.h`, Qt SerialPort, 9600 bauds) envoie à la carte `START`/`END` (buzzer au début et à la fin), `OK` (LED verte) et `KO` (LED rouge) selon la réponse. La partie entrée (les 4 boutons qui choisissent la réponse) est dans le module Participants de Nour (branche `Nour2`) ; les deux sont réunies dans l'application intégrée.

## Arduino
- Programme de la carte : `devena_quiz/devena_quiz.ino` (Arduino Uno).
- Câblage : `docs/cablage.svg` et `docs/cablage_gros_plans.svg` — LED verte D8 et LED rouge D9 (chacune avec une résistance de 220 Ω), buzzer D10, boutons D2 à D5 vers GND.
- Fermer le moniteur série de l'IDE Arduino avant de connecter la carte dans Devena (un seul programme peut ouvrir le port COM).

## Mise en place
1. Base (SQL Developer, F5) :
   - base vide : exécuter `sql/devena_rayan.sql` (tables `EMPLOYES` et `VISAGE_EMPLOYE` + employés de démonstration ; admin de démo : ID `009`, mot de passe `Admin2026`) ;
   - base existante : exécuter `sql/ajouter_colonnes_employes.sql` puis `faceid/creer_table_visage.sql` (rien n'est supprimé).
2. Email : copier `smtp_config.ini.exemple` en `smtp_config.ini` et y mettre l'adresse Gmail et son mot de passe d'application (ne jamais pousser `smtp_config.ini`).
3. Reconnaissance faciale : lancer `faceid/installer_faceid.bat` (Python, OpenCV, modèles).
4. Ouvrir `devena.pro` dans Qt Creator et lancer.
 
## Suivi du projet 
Version integree de Devena.
