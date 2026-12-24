-- Ajoute a EMPLOYES les attributs manquants. Les lignes existantes ne sont pas modifiees :
-- les nouvelles colonnes sont vides (NULL) pour les employes deja enregistres.
ALTER TABLE EMPLOYES ADD (
    EMAIL         VARCHAR2(100),
    TELEPHONE     VARCHAR2(20),
    DATE_EMBAUCHE DATE,
    SALAIRE       NUMBER(10,2) CHECK (SALAIRE >= 0)
);

-- Controle
SELECT COLUMN_NAME, DATA_TYPE FROM USER_TAB_COLUMNS WHERE TABLE_NAME = 'EMPLOYES' ORDER BY COLUMN_ID;
