# Devena — module de Rayan Trabelsi

Login, tableau de bord et gestion des employés de l'application **Devena — Smart Hackathon** (Qt 6.7.3, MinGW, Oracle via ODBC).
L'application complète, avec les modules des autres membres, est sur la branche `main`.

## Fonctionnalités
- **Login** animé (thème hackathon), vérifié en base Oracle ; blocage 30 s après 5 échecs.
- **Droits d'accès par rôle** (colonne `POSTE`) : `ADMIN` = tous les modules ; jurys `EV01`–`EV04` = Évaluations en écriture, autres modules en lecture seule, pas d'accès aux employés.
- **Mot de passe oublié par email** : ID + email vérifiés en base, code à 6 chiffres envoyé par Gmail (SMTP), valable 5 minutes, 3 essais.
- **Connexion par reconnaissance faciale** : Python + OpenCV (YuNet, SFace), vérification de vivacité ; seule une signature de 128 nombres est stockée (table `VISAGE_EMPLOYE`), jamais la photo.
- **Employés** : CRUD Oracle (ID, nom, prénom, mot de passe, poste, email, téléphone, date d'embauche, salaire), recherche, tri (« Trier par » + croissant/décroissant), statistiques, export PDF de la liste et fiche PDF par employé.

## Mise en place
1. Base : exécuter `sql/ajouter_colonnes_employes.sql` puis `faceid/creer_table_visage.sql` (SQL Developer, F5).
2. Email : copier `smtp_config.ini.exemple` en `smtp_config.ini` et y mettre l'adresse Gmail et son mot de passe d'application (ne jamais pousser `smtp_config.ini`).
3. Reconnaissance faciale : lancer `faceid/installer_faceid.bat` (Python, OpenCV, modèles).
4. Ouvrir `devena.pro` dans Qt Creator et lancer.
