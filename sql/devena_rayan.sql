-- =====================================================================
--  Devena - base de donnees du module de Rayan
--  (login, tableau de bord, Employes, droits d'acces, mot de passe oublie,
--   reconnaissance faciale)
--
--  Installation complete sur une base VIDE, a executer une seule fois
--  dans SQL Developer (F5) avec l'utilisateur de l'application (DSN devena).
--  Base deja existante : utiliser plutot sql/ajouter_colonnes_employes.sql
--  puis faceid/creer_table_visage.sql (rien n'est supprime).
--
--  Les mots de passe ci-dessous sont des mots de passe de DEMONSTRATION.
-- =====================================================================

-- ---------------------------------------------------------------------
--  Table EMPLOYES
--  POSTE = role et droits d'acces :
--    ADMIN : tous les modules, en ecriture
--    EV01 (Jury IA), EV02 (Jury Web), EV03 (Jury IoT), EV04 (Jury Securite) :
--      Evaluations en ecriture, autres modules en lecture, pas d'acces aux Employes
--  EMAIL : adresse ou est envoye le code "mot de passe oublie"
-- ---------------------------------------------------------------------
CREATE TABLE EMPLOYES (
    ID_EMPLOYE    VARCHAR2(30)  NOT NULL,
    NOM           VARCHAR2(30 CHAR),
    PRENOM        VARCHAR2(30 CHAR),
    MOT_DE_PASSE  VARCHAR2(30 CHAR),
    POSTE         VARCHAR2(30),
    EMAIL         VARCHAR2(100),
    TELEPHONE     VARCHAR2(20),
    DATE_EMBAUCHE DATE,
    SALAIRE       NUMBER(10,2) CHECK (SALAIRE >= 0),
    CONSTRAINT PK_EMPLOYES PRIMARY KEY (ID_EMPLOYE)
);

-- ---------------------------------------------------------------------
--  Table VISAGE_EMPLOYE (reconnaissance faciale)
--  Une ligne par employe : signature du visage (128 nombres en base64),
--  jamais la photo.
-- ---------------------------------------------------------------------
CREATE TABLE VISAGE_EMPLOYE (
    ID_EMPLOYE          VARCHAR2(20)   NOT NULL,
    EMBEDDING           VARCHAR2(4000) NOT NULL,
    DATE_ENREGISTREMENT DATE DEFAULT SYSDATE,
    CONSTRAINT PK_VISAGE_EMPLOYE PRIMARY KEY (ID_EMPLOYE)
);

-- ---------------------------------------------------------------------
--  Donnees de demonstration
-- ---------------------------------------------------------------------
INSERT INTO EMPLOYES (ID_EMPLOYE, NOM, PRENOM, MOT_DE_PASSE, POSTE, EMAIL, TELEPHONE, DATE_EMBAUCHE, SALAIRE)
VALUES ('001', 'Aakari',    'Mahdi', 'Jury2026ia',  'EV01', NULL, NULL, TO_DATE('02/11/2026','DD/MM/YYYY'), 1200);
INSERT INTO EMPLOYES (ID_EMPLOYE, NOM, PRENOM, MOT_DE_PASSE, POSTE, EMAIL, TELEPHONE, DATE_EMBAUCHE, SALAIRE)
VALUES ('002', 'Ben Salah', 'Amira', 'Jury2026ia',  'EV01', NULL, NULL, TO_DATE('02/11/2026','DD/MM/YYYY'), 1200);
INSERT INTO EMPLOYES (ID_EMPLOYE, NOM, PRENOM, MOT_DE_PASSE, POSTE, EMAIL, TELEPHONE, DATE_EMBAUCHE, SALAIRE)
VALUES ('003', 'Gharbi',    'Walid', 'Jury2026web', 'EV02', NULL, NULL, TO_DATE('03/11/2026','DD/MM/YYYY'), 1200);
INSERT INTO EMPLOYES (ID_EMPLOYE, NOM, PRENOM, MOT_DE_PASSE, POSTE, EMAIL, TELEPHONE, DATE_EMBAUCHE, SALAIRE)
VALUES ('004', 'Trabelsi',  'Ines',  'Jury2026web', 'EV02', NULL, NULL, TO_DATE('03/11/2026','DD/MM/YYYY'), 1200);
INSERT INTO EMPLOYES (ID_EMPLOYE, NOM, PRENOM, MOT_DE_PASSE, POSTE, EMAIL, TELEPHONE, DATE_EMBAUCHE, SALAIRE)
VALUES ('005', 'Mansouri',  'Karim', 'Jury2026iot', 'EV03', NULL, NULL, TO_DATE('04/11/2026','DD/MM/YYYY'), 1200);
INSERT INTO EMPLOYES (ID_EMPLOYE, NOM, PRENOM, MOT_DE_PASSE, POSTE, EMAIL, TELEPHONE, DATE_EMBAUCHE, SALAIRE)
VALUES ('006', 'Jebali',    'Sonia', 'Jury2026iot', 'EV03', NULL, NULL, TO_DATE('04/11/2026','DD/MM/YYYY'), 1200);
INSERT INTO EMPLOYES (ID_EMPLOYE, NOM, PRENOM, MOT_DE_PASSE, POSTE, EMAIL, TELEPHONE, DATE_EMBAUCHE, SALAIRE)
VALUES ('007', 'Haddad',    'Nizar', 'Jury2026sec', 'EV04', NULL, NULL, TO_DATE('05/11/2026','DD/MM/YYYY'), 1200);
INSERT INTO EMPLOYES (ID_EMPLOYE, NOM, PRENOM, MOT_DE_PASSE, POSTE, EMAIL, TELEPHONE, DATE_EMBAUCHE, SALAIRE)
VALUES ('008', 'Karray',    'Leila', 'Jury2026sec', 'EV04', NULL, NULL, TO_DATE('05/11/2026','DD/MM/YYYY'), 1200);
INSERT INTO EMPLOYES (ID_EMPLOYE, NOM, PRENOM, MOT_DE_PASSE, POSTE, EMAIL, TELEPHONE, DATE_EMBAUCHE, SALAIRE)
VALUES ('009', 'Trabelsi',  'Rayen', 'Admin2026',   'ADMIN', NULL, NULL, TO_DATE('16/11/2026','DD/MM/YYYY'), 2000);

COMMIT;

-- Controle
SELECT ID_EMPLOYE, NOM, PRENOM, POSTE, DATE_EMBAUCHE, SALAIRE FROM EMPLOYES ORDER BY ID_EMPLOYE;
