-- =====================================================================
--  DEVENA - base de donnees commune a TOUS les modules de l'application integree
--    Login / Tableau de bord / Employes (Rayan)  -  Equipes (Alaa)
--    Projets (Jihene)  -  Participants (Nour)  -  Evaluations (Amin)
--
--  Donnees : base des coequipiers (export du 28/12/2026)
--          + ajouts du module de Rayan (EMAIL, TELEPHONE, DATE_EMBAUCHE,
--            SALAIRE dans EMPLOYES ; table VISAGE_EMPLOYE pour le Face ID).
--
--  A executer UNE fois dans SQL Developer, connecte en DEVENA :
--    ouvrir ce fichier puis "Executer le script" (F5).
--
--  Ce que fait le script :
--   1. Sauvegarde les tables PROJETS, EVALUATION, EQUIPES, PARTICIPANTS et GERER
--      actuelles dans SAUV_PROJETS, SAUV_EVALUATION, ... (rien n'est perdu),
--      puis les recree avec la structure et les donnees des coequipiers.
--   2. GARDE la table EMPLOYES et ses lignes (vos employes, mots de passe,
--      emails) : il ajoute seulement les colonnes manquantes et les 8 jurys
--      de demonstration s'ils n'existent pas.
--   3. GARDE la table VISAGE_EMPLOYE (les visages enregistres), ou la cree.
-- =====================================================================

SET DEFINE OFF
SET SERVEROUTPUT ON

-- ---------------------------------------------------------------------
-- 1. Sauvegarde puis suppression des tables des autres modules
-- ---------------------------------------------------------------------
BEGIN
    FOR v IN (SELECT view_name FROM user_views WHERE view_name = 'V_EQUIPES') LOOP
        EXECUTE IMMEDIATE 'DROP VIEW V_EQUIPES';
    END LOOP;
    FOR t IN (SELECT table_name FROM user_tables
              WHERE table_name IN ('GERER', 'PARTICIPANTS', 'EQUIPES', 'EVALUATION', 'PROJETS')) LOOP
        FOR s IN (SELECT table_name FROM user_tables WHERE table_name = 'SAUV_' || t.table_name) LOOP
            EXECUTE IMMEDIATE 'DROP TABLE ' || s.table_name || ' PURGE';
        END LOOP;
        EXECUTE IMMEDIATE 'CREATE TABLE SAUV_' || t.table_name || ' AS SELECT * FROM ' || t.table_name;
        EXECUTE IMMEDIATE 'DROP TABLE ' || t.table_name || ' CASCADE CONSTRAINTS PURGE';
        DBMS_OUTPUT.PUT_LINE('Sauvegarde : SAUV_' || t.table_name);
    END LOOP;
END;
/

-- ---------------------------------------------------------------------
-- 2. EMPLOYES (Rayan) : creee si absente, sinon completee sans rien effacer
-- ---------------------------------------------------------------------
DECLARE
    n NUMBER;
    PROCEDURE ajouter_colonne(p_col VARCHAR2, p_def VARCHAR2) IS
        c NUMBER;
    BEGIN
        SELECT COUNT(*) INTO c FROM user_tab_columns
         WHERE table_name = 'EMPLOYES' AND column_name = p_col;
        IF c = 0 THEN
            EXECUTE IMMEDIATE 'ALTER TABLE EMPLOYES ADD (' || p_col || ' ' || p_def || ')';
            DBMS_OUTPUT.PUT_LINE('EMPLOYES : colonne ajoutee ' || p_col);
        END IF;
    END;
BEGIN
    SELECT COUNT(*) INTO n FROM user_tables WHERE table_name = 'EMPLOYES';
    IF n = 0 THEN
        EXECUTE IMMEDIATE '
            CREATE TABLE EMPLOYES (
                ID_EMPLOYE    VARCHAR2(30)      NOT NULL,
                NOM           VARCHAR2(30 CHAR) NOT NULL,
                PRENOM        VARCHAR2(30 CHAR) NOT NULL,
                MOT_DE_PASSE  VARCHAR2(30 CHAR) NOT NULL,
                POSTE         VARCHAR2(30)      NOT NULL,
                CONSTRAINT EMPLOYES_PK PRIMARY KEY (ID_EMPLOYE)
            )';
        DBMS_OUTPUT.PUT_LINE('EMPLOYES : table creee');
    END IF;
    ajouter_colonne('EMAIL',         'VARCHAR2(100)');
    ajouter_colonne('TELEPHONE',     'VARCHAR2(20)');
    ajouter_colonne('DATE_EMBAUCHE', 'DATE');
    ajouter_colonne('SALAIRE',       'NUMBER(10,2)');

    SELECT COUNT(*) INTO n FROM user_constraints
     WHERE table_name = 'EMPLOYES' AND constraint_type = 'P';
    IF n = 0 THEN
        EXECUTE IMMEDIATE 'ALTER TABLE EMPLOYES ADD CONSTRAINT EMPLOYES_PK PRIMARY KEY (ID_EMPLOYE)';
    END IF;

    SELECT COUNT(*) INTO n FROM user_tables WHERE table_name = 'VISAGE_EMPLOYE';
    IF n = 0 THEN
        EXECUTE IMMEDIATE '
            CREATE TABLE VISAGE_EMPLOYE (
                ID_EMPLOYE          VARCHAR2(20)   NOT NULL,
                EMBEDDING           VARCHAR2(4000) NOT NULL,
                DATE_ENREGISTREMENT DATE DEFAULT SYSDATE,
                CONSTRAINT PK_VISAGE_EMPLOYE PRIMARY KEY (ID_EMPLOYE)
            )';
        DBMS_OUTPUT.PUT_LINE('VISAGE_EMPLOYE : table creee');
    END IF;
END;
/

-- Jurys de demonstration (ajoutes seulement s'ils n'existent pas : vos employes
-- et vos mots de passe actuels ne sont pas modifies)

MERGE INTO EMPLOYES e USING (SELECT '001' ID FROM DUAL) s ON (TRIM(e.ID_EMPLOYE) = s.ID)
WHEN NOT MATCHED THEN INSERT (ID_EMPLOYE, NOM, PRENOM, MOT_DE_PASSE, POSTE) VALUES ('001', 'aakari', 'mahdi', 'ai', 'EV01');
MERGE INTO EMPLOYES e USING (SELECT '002' ID FROM DUAL) s ON (TRIM(e.ID_EMPLOYE) = s.ID)
WHEN NOT MATCHED THEN INSERT (ID_EMPLOYE, NOM, PRENOM, MOT_DE_PASSE, POSTE) VALUES ('002', 'Ben Salah', 'Amira', 'Data science', 'EV01');
MERGE INTO EMPLOYES e USING (SELECT '003' ID FROM DUAL) s ON (TRIM(e.ID_EMPLOYE) = s.ID)
WHEN NOT MATCHED THEN INSERT (ID_EMPLOYE, NOM, PRENOM, MOT_DE_PASSE, POSTE) VALUES ('003', 'Gharbi', 'Walid', 'Développement web', 'EV02');
MERGE INTO EMPLOYES e USING (SELECT '004' ID FROM DUAL) s ON (TRIM(e.ID_EMPLOYE) = s.ID)
WHEN NOT MATCHED THEN INSERT (ID_EMPLOYE, NOM, PRENOM, MOT_DE_PASSE, POSTE) VALUES ('004', 'Trabelsi', 'Ines', 'UX design', 'EV02');
MERGE INTO EMPLOYES e USING (SELECT '005' ID FROM DUAL) s ON (TRIM(e.ID_EMPLOYE) = s.ID)
WHEN NOT MATCHED THEN INSERT (ID_EMPLOYE, NOM, PRENOM, MOT_DE_PASSE, POSTE) VALUES ('005', 'Mansouri', 'Karim', 'Systèmes embarqués', 'EV03');
MERGE INTO EMPLOYES e USING (SELECT '006' ID FROM DUAL) s ON (TRIM(e.ID_EMPLOYE) = s.ID)
WHEN NOT MATCHED THEN INSERT (ID_EMPLOYE, NOM, PRENOM, MOT_DE_PASSE, POSTE) VALUES ('006', 'Jebali', 'Sonia', 'Réseaux IoT', 'EV03');
MERGE INTO EMPLOYES e USING (SELECT '007' ID FROM DUAL) s ON (TRIM(e.ID_EMPLOYE) = s.ID)
WHEN NOT MATCHED THEN INSERT (ID_EMPLOYE, NOM, PRENOM, MOT_DE_PASSE, POSTE) VALUES ('007', 'Haddad', 'Nizar', 'Cybersécurité', 'EV04');
MERGE INTO EMPLOYES e USING (SELECT '008' ID FROM DUAL) s ON (TRIM(e.ID_EMPLOYE) = s.ID)
WHEN NOT MATCHED THEN INSERT (ID_EMPLOYE, NOM, PRENOM, MOT_DE_PASSE, POSTE) VALUES ('008', 'Karray', 'Leila', 'Sécurité réseau', 'EV04');
MERGE INTO EMPLOYES e USING (SELECT '009' ID FROM DUAL) s ON (TRIM(e.ID_EMPLOYE) = s.ID)
WHEN NOT MATCHED THEN INSERT (ID_EMPLOYE, NOM, PRENOM, MOT_DE_PASSE, POSTE) VALUES ('009', 'Trabelsi', 'Rayen', 'Admin2026', 'ADMIN');

-- ---------------------------------------------------------------------
-- 3. Tables des autres modules (structure des coequipiers)
-- ---------------------------------------------------------------------

-- Projets (Jihene)
CREATE TABLE PROJETS (
    ID_PROJET     VARCHAR2(30)       NOT NULL,
    TITRE         VARCHAR2(80 CHAR)  NOT NULL,
    DESCRIPTION   VARCHAR2(400 CHAR) NOT NULL,
    THEMATIQUE    VARCHAR2(30 CHAR)  NOT NULL,
    STATUT        VARCHAR2(30),
    DATE_CREATION DATE,
    DATE_LIMITE   DATE,
    CONSTRAINT PROJETS_PK PRIMARY KEY (ID_PROJET),
    CONSTRAINT CK_PROJETS_THEMATIQUE CHECK (THEMATIQUE IN ('IA', 'Web', 'IoT'))
);

-- Evaluations / jurys (Amin) : ID_EVALUATION = EV01..EV04 = POSTE des jurys
CREATE TABLE EVALUATION (
    ID_EVALUATION   VARCHAR2(30)       NOT NULL,
    NOTE            NUMBER(4,1)        NOT NULL,
    REMARQUE        VARCHAR2(200 CHAR) NOT NULL,
    DATE_EVALUATION DATE,
    NOM             VARCHAR2(20),
    TYPE            VARCHAR2(20),
    CONSTRAINT EVALUATION_PK PRIMARY KEY (ID_EVALUATION),
    CONSTRAINT CK_EVALUATION_NOTE CHECK (NOTE BETWEEN 0 AND 20)
);

-- Equipes (Alaa)
CREATE TABLE EQUIPES (
    ID_EQUIPE     VARCHAR2(30)       NOT NULL,
    NOM_EQUIPE    VARCHAR2(50 CHAR)  NOT NULL,
    NB_MEMBRES    NUMBER             NOT NULL,
    CAPACITE_MAX  NUMBER DEFAULT 6   NOT NULL,
    SEXE          VARCHAR2(20)       NOT NULL,
    AGE           NUMBER             NOT NULL,
    COMPETENCES   VARCHAR2(200 CHAR) NOT NULL,
    DATE_CREATION VARCHAR2(20),
    ID_PROJET     VARCHAR2(20),
    ID_EVALUATION VARCHAR2(20),
    CONSTRAINT EQUIPES_PK PRIMARY KEY (ID_EQUIPE),
    CONSTRAINT CK_EQUIPES_CAPACITE CHECK (CAPACITE_MAX BETWEEN 1 AND 6),
    CONSTRAINT CK_EQUIPES_MEMBRES  CHECK (NB_MEMBRES BETWEEN 0 AND CAPACITE_MAX)
);

-- Participants (Nour)
CREATE TABLE PARTICIPANTS (
    ID_PARTICIPANT VARCHAR2(30)       NOT NULL,
    NOM            VARCHAR2(30 CHAR)  NOT NULL,
    PRENOM         VARCHAR2(30 CHAR)  NOT NULL,
    EMAIL          VARCHAR2(80 CHAR)  NOT NULL,
    COMPETENCES    VARCHAR2(100 CHAR) NOT NULL,
    ID_EQUIPE      VARCHAR2(30)       NOT NULL,
    SEXE           VARCHAR2(20)       NOT NULL,
    NUM            NUMBER,
    AGE            NUMBER,
    CONSTRAINT PARTICIPANTS_PK PRIMARY KEY (ID_PARTICIPANT),
    CONSTRAINT UQ_PARTICIPANTS_EMAIL UNIQUE (EMAIL),
    CONSTRAINT FK_PARTICIPANTS_EQUIPE FOREIGN KEY (ID_EQUIPE) REFERENCES EQUIPES (ID_EQUIPE)
);

-- Association employe (jury) <-> evaluation
CREATE TABLE GERER (
    ID_GERER      VARCHAR2(20) NOT NULL,
    ID_EMPLOYE    VARCHAR2(30) NOT NULL,
    ID_EVALUATION VARCHAR2(30) NOT NULL,
    CONSTRAINT GERER_PK PRIMARY KEY (ID_GERER),
    CONSTRAINT FK_EMPLOYES_GERER   FOREIGN KEY (ID_EMPLOYE)    REFERENCES EMPLOYES (ID_EMPLOYE),
    CONSTRAINT FK_EVALUATION_GERER FOREIGN KEY (ID_EVALUATION) REFERENCES EVALUATION (ID_EVALUATION)
);

BEGIN
    FOR i IN (SELECT 1 FROM DUAL WHERE NOT EXISTS
              (SELECT 1 FROM user_ind_columns WHERE table_name = 'EMPLOYES' AND column_name = 'POSTE')) LOOP
        EXECUTE IMMEDIATE 'CREATE INDEX IDX_EMPLOYES_EVALUATION ON EMPLOYES (POSTE)';
    END LOOP;
END;
/
CREATE INDEX IDX_EQUIPES_EVALUATION  ON EQUIPES (ID_EVALUATION);
CREATE INDEX IDX_PARTICIPANTS_EQUIPE ON PARTICIPANTS (ID_EQUIPE);

CREATE OR REPLACE VIEW V_EQUIPES AS
    SELECT ID_EQUIPE, NOM_EQUIPE, NB_MEMBRES, CAPACITE_MAX, SEXE, AGE,
           COMPETENCES, DATE_CREATION, ID_PROJET, ID_EVALUATION
      FROM EQUIPES;

-- ---------------------------------------------------------------------
-- 4. Donnees des coequipiers
-- ---------------------------------------------------------------------

-- PROJETS
INSERT INTO PROJETS (ID_PROJET, TITRE, DESCRIPTION, THEMATIQUE, STATUT, DATE_CREATION, DATE_LIMITE) VALUES ('P001', 'Smart City', 'Tableau de bord qui pilote l''éclairage public, le trafic et le stationnement en temps réel.', 'IA', 'Terminé', null, null);
INSERT INTO PROJETS (ID_PROJET, TITRE, DESCRIPTION, THEMATIQUE, STATUT, DATE_CREATION, DATE_LIMITE) VALUES ('P002', 'Health App', 'Application de suivi des rendez-vous médicaux et des constantes de santé des étudiants.', 'Web', 'Annulé', null, null);
INSERT INTO PROJETS (ID_PROJET, TITRE, DESCRIPTION, THEMATIQUE, STATUT, DATE_CREATION, DATE_LIMITE) VALUES ('P011', 'Test', 'Projet de test', 'IA', 'En attente', to_date('09/11/26','DD/MM/RR'), to_date('16/11/26','DD/MM/RR'));
INSERT INTO PROJETS (ID_PROJET, TITRE, DESCRIPTION, THEMATIQUE, STATUT, DATE_CREATION, DATE_LIMITE) VALUES ('P012', 'Test', 'Projet de test', 'IA', 'En cours', to_date('09/11/26','DD/MM/RR'), to_date('16/11/26','DD/MM/RR'));
INSERT INTO PROJETS (ID_PROJET, TITRE, DESCRIPTION, THEMATIQUE, STATUT, DATE_CREATION, DATE_LIMITE) VALUES ('P006', 'CampusNav', 'Plan interactif du campus pour trouver les salles, les stands et les ateliers.', 'Web', 'Annulé', null, null);
INSERT INTO PROJETS (ID_PROJET, TITRE, DESCRIPTION, THEMATIQUE, STATUT, DATE_CREATION, DATE_LIMITE) VALUES ('P010', 'JobMatch', 'Mise en relation des étudiants et des entreprises selon leurs compétences.', 'Web', 'En attente', null, null);

-- EVALUATION
INSERT INTO EVALUATION (ID_EVALUATION, NOTE, REMARQUE, DATE_EVALUATION, NOM, TYPE) VALUES ('EV01', 16.5, 'Jury IA : modèles convaincants, données d''entraînement bien préparées.', null, null, null);
INSERT INTO EVALUATION (ID_EVALUATION, NOTE, REMARQUE, DATE_EVALUATION, NOM, TYPE) VALUES ('EV02', 14.5, 'Jury Web : interfaces soignées, démonstrations à mieux préparer.', null, null, null);
INSERT INTO EVALUATION (ID_EVALUATION, NOTE, REMARQUE, DATE_EVALUATION, NOM, TYPE) VALUES ('EV03', 15.5, 'Jury IoT : prototypes fonctionnels, documentation technique à compléter.', null, null, null);
INSERT INTO EVALUATION (ID_EVALUATION, NOTE, REMARQUE, DATE_EVALUATION, NOM, TYPE) VALUES ('EV04', 13, 'Jury Sécurité : bonne analyse des risques, tests d''intrusion insuffisants.', null, null, null);

-- EQUIPES
INSERT INTO EQUIPES (ID_EQUIPE, NOM_EQUIPE, NB_MEMBRES, CAPACITE_MAX, SEXE, AGE, COMPETENCES, DATE_CREATION, ID_PROJET, ID_EVALUATION) VALUES ('e5', 'GreenCode', 4, 6, '2H/2F', 20, 'IoT, Arduino, capteurs', null, 'P001', null);
INSERT INTO EQUIPES (ID_EQUIPE, NOM_EQUIPE, NB_MEMBRES, CAPACITE_MAX, SEXE, AGE, COMPETENCES, DATE_CREATION, ID_PROJET, ID_EVALUATION) VALUES ('e8', 'AgriTech Squad', 3, 6, '2H/1F', 22, 'IoT, ESP32, MQTT', null, 'P012', null);
INSERT INTO EQUIPES (ID_EQUIPE, NOM_EQUIPE, NB_MEMBRES, CAPACITE_MAX, SEXE, AGE, COMPETENCES, DATE_CREATION, ID_PROJET, ID_EVALUATION) VALUES ('e9', 'MedAIs', 4, 6, '1H/3F', 23, 'IA, imagerie médicale, PyTorch', null, 'P011', null);
INSERT INTO EQUIPES (ID_EQUIPE, NOM_EQUIPE, NB_MEMBRES, CAPACITE_MAX, SEXE, AGE, COMPETENCES, DATE_CREATION, ID_PROJET, ID_EVALUATION) VALUES ('e11', 'CloudNine', 3, 6, '2H/1F', 20, 'Web, Flutter, Firebase', null, 'P002', null);
INSERT INTO EQUIPES (ID_EQUIPE, NOM_EQUIPE, NB_MEMBRES, CAPACITE_MAX, SEXE, AGE, COMPETENCES, DATE_CREATION, ID_PROJET, ID_EVALUATION) VALUES ('e13', 'zerty', 0, 6, '0 H / 0 F', 0, '-', '11/11/26', 'P001', null);
INSERT INTO EQUIPES (ID_EQUIPE, NOM_EQUIPE, NB_MEMBRES, CAPACITE_MAX, SEXE, AGE, COMPETENCES, DATE_CREATION, ID_PROJET, ID_EVALUATION) VALUES ('e17', 'alaa', 0, 6, '0 H / 0 F', 0, '-', '11/11/26', 'P010', null);
INSERT INTO EQUIPES (ID_EQUIPE, NOM_EQUIPE, NB_MEMBRES, CAPACITE_MAX, SEXE, AGE, COMPETENCES, DATE_CREATION, ID_PROJET, ID_EVALUATION) VALUES ('e19', 'EFG', 0, 6, '0 H / 0 F', 0, '-', '15/11/26', 'P012', null);

-- PARTICIPANTS
INSERT INTO PARTICIPANTS (ID_PARTICIPANT, NOM, PRENOM, EMAIL, COMPETENCES, ID_EQUIPE, SEXE, NUM, AGE) VALUES ('PA18', 'Khelifi', 'Rayen', 'rayen.khelifi@esprit.tn', 'Arduino', 'e5', 'Homme', null, 21);
INSERT INTO PARTICIPANTS (ID_PARTICIPANT, NOM, PRENOM, EMAIL, COMPETENCES, ID_EQUIPE, SEXE, NUM, AGE) VALUES ('PA19', 'Hajji', 'Molka', 'molka.hajji@esprit.tn', 'Capteurs IoT', 'e5', 'Femme', null, 20);
INSERT INTO PARTICIPANTS (ID_PARTICIPANT, NOM, PRENOM, EMAIL, COMPETENCES, ID_EQUIPE, SEXE, NUM, AGE) VALUES ('PA20', 'Belhadj', 'Skander', 'skander.belhadj@esprit.tn', 'C embarqué', 'e5', 'Homme', null, 22);
INSERT INTO PARTICIPANTS (ID_PARTICIPANT, NOM, PRENOM, EMAIL, COMPETENCES, ID_EQUIPE, SEXE, NUM, AGE) VALUES ('PA21', 'Saidi', 'Hiba', 'hiba.saidi@esprit.tn', 'Électronique', 'e5', 'Femme', null, 19);
INSERT INTO PARTICIPANTS (ID_PARTICIPANT, NOM, PRENOM, EMAIL, COMPETENCES, ID_EQUIPE, SEXE, NUM, AGE) VALUES ('PA30', 'Brahmi', 'Iheb', 'iheb.brahmi@esprit.tn', 'ESP32', 'e8', 'Homme', null, 23);
INSERT INTO PARTICIPANTS (ID_PARTICIPANT, NOM, PRENOM, EMAIL, COMPETENCES, ID_EQUIPE, SEXE, NUM, AGE) VALUES ('PA31', 'Fourati', 'Aya', 'aya.fourati@esprit.tn', 'MQTT', 'e8', 'Femme', null, 20);
INSERT INTO PARTICIPANTS (ID_PARTICIPANT, NOM, PRENOM, EMAIL, COMPETENCES, ID_EQUIPE, SEXE, NUM, AGE) VALUES ('PA32', 'Arfaoui', 'Malek', 'malek.arfaoui@esprit.tn', 'Capteurs', 'e8', 'Homme', null, 22);
INSERT INTO PARTICIPANTS (ID_PARTICIPANT, NOM, PRENOM, EMAIL, COMPETENCES, ID_EQUIPE, SEXE, NUM, AGE) VALUES ('PA33', 'Bouslama', 'Farah', 'farah.bouslama@esprit.tn', 'PyTorch', 'e9', 'Femme', null, 21);
INSERT INTO PARTICIPANTS (ID_PARTICIPANT, NOM, PRENOM, EMAIL, COMPETENCES, ID_EQUIPE, SEXE, NUM, AGE) VALUES ('PA34', 'Chouchane', 'Lina', 'lina.chouchane@esprit.tn', 'Imagerie médicale', 'e9', 'Femme', null, 20);
INSERT INTO PARTICIPANTS (ID_PARTICIPANT, NOM, PRENOM, EMAIL, COMPETENCES, ID_EQUIPE, SEXE, NUM, AGE) VALUES ('PA35', 'Mabrouk', 'Asma', 'asma.mabrouk@esprit.tn', 'Python', 'e9', 'Femme', null, 19);
INSERT INTO PARTICIPANTS (ID_PARTICIPANT, NOM, PRENOM, EMAIL, COMPETENCES, ID_EQUIPE, SEXE, NUM, AGE) VALUES ('PA36', 'Ghanmi', 'Ali', 'ali.ghanmi@esprit.tn', 'Deep learning', 'e9', 'Homme', null, 23);
INSERT INTO PARTICIPANTS (ID_PARTICIPANT, NOM, PRENOM, EMAIL, COMPETENCES, ID_EQUIPE, SEXE, NUM, AGE) VALUES ('PA42', 'Kefi', 'Nidhal', 'nidhal.kefi@esprit.tn', 'Flutter', 'e11', 'Homme', null, 24);
INSERT INTO PARTICIPANTS (ID_PARTICIPANT, NOM, PRENOM, EMAIL, COMPETENCES, ID_EQUIPE, SEXE, NUM, AGE) VALUES ('PA43', 'Bejaoui', 'Mouna', 'mouna.bejaoui@esprit.tn', 'Firebase', 'e11', 'Femme', null, 21);
INSERT INTO PARTICIPANTS (ID_PARTICIPANT, NOM, PRENOM, EMAIL, COMPETENCES, ID_EQUIPE, SEXE, NUM, AGE) VALUES ('PA44', 'Lahmar', 'Zied', 'zied.lahmar@esprit.tn', 'Dart', 'e11', 'Homme', null, 22);

COMMIT;

-- ---------------------------------------------------------------------
-- 5. Controle : nombre de lignes par table
-- ---------------------------------------------------------------------
SELECT 'EMPLOYES' AS TABLE_, COUNT(*) AS LIGNES FROM EMPLOYES
UNION ALL SELECT 'VISAGE_EMPLOYE', COUNT(*) FROM VISAGE_EMPLOYE
UNION ALL SELECT 'PROJETS',        COUNT(*) FROM PROJETS
UNION ALL SELECT 'EVALUATION',     COUNT(*) FROM EVALUATION
UNION ALL SELECT 'EQUIPES',        COUNT(*) FROM EQUIPES
UNION ALL SELECT 'PARTICIPANTS',   COUNT(*) FROM PARTICIPANTS
UNION ALL SELECT 'GERER',          COUNT(*) FROM GERER;
