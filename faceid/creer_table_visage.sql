-- Devena - reconnaissance faciale
-- Cree une NOUVELLE table : les tables existantes (EMPLOYES, ...) ne sont pas modifiees.
-- Une ligne par employe : la signature du visage (128 nombres encodes en base64), jamais la photo.
-- A executer une seule fois dans SQL Developer (F5), avec le meme utilisateur que l'application.

CREATE TABLE VISAGE_EMPLOYE (
    ID_EMPLOYE          VARCHAR2(20)   NOT NULL,
    EMBEDDING           VARCHAR2(4000) NOT NULL,
    DATE_ENREGISTREMENT DATE DEFAULT SYSDATE,
    CONSTRAINT PK_VISAGE_EMPLOYE PRIMARY KEY (ID_EMPLOYE)
);

COMMENT ON TABLE VISAGE_EMPLOYE IS 'Signatures faciales (embedding SFace 128 float32, base64) pour la connexion par visage';

-- Controle
SELECT TABLE_NAME FROM USER_TABLES WHERE TABLE_NAME = 'VISAGE_EMPLOYE';
