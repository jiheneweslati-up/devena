// ===========================================================================
//  Devena - Module Evaluation : scenario Arduino "clavier du jury"
//
//  Le jury saisit au clavier 4x4 :
//    1) son code employe          (ex. 001)          puis #
//    2) le numero de l'evaluation (ex. 5  -> EV05)    puis #
//    3) la note sur 20            (ex. 15*5 -> 15.5)  puis #
//
//  Chaque saisie est envoyee a Qt par le port serie. Qt la verifie dans la
//  base Oracle (EMPLOYES, GERER, EVALUATION), enregistre la note (UPDATE)
//  puis repond a l'Arduino :
//    OK    -> saisie acceptee, on passe a l'etape suivante (petit flash bleu)
//    ERR   -> saisie refusee, on recommence l'etape (la rouge clignote 3 fois)
//    BLEU  -> note enregistree et >= 10 : LED bleue allumee
//    ROUGE -> note enregistree et <  10 : LED rouge allumee
//
//  Recherche (touche A) : A, numero de l'evaluation (ex. 8 -> EV08), puis #
//    Qt affiche le jury trouve et sa note, puis repond :
//    BLEU (note >= 10) | ROUGE (note < 10) | ERR (introuvable : la rouge clignote 3 fois)
//
//  Touches : 0-9 chiffres | * virgule (note) | # valider | C effacer | D annuler tout | A rechercher
//
//  Messages envoyes a Qt : PRET, ETAPE:n, SAISIE:xxx, EMP:xxx, EVA:xx, NOTE:xx.x, CHERCHE:xx, ANNULER
//  Messages recus de Qt  : OK, ERR, BLEU, ROUGE
//
//  Cablage (verifie par la calibration du clavier) :
//    Clavier   : lignes -> pins 2, 3, 4, 5  |  colonnes -> pins 6, 7, 8, 9
//    LED bleue : pin 10 -> LED -> R1 (220 ohms) -> GND
//    LED rouge : pin 11 -> LED -> R2 (220 ohms) -> GND
// ===========================================================================

// ----- Clavier 4x4 (lu "a la main", sans bibliotheque) -----
const byte LIGNES = 4;
const byte COLONNES = 4;

char touches[LIGNES][COLONNES] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

const byte pinsLignes[LIGNES]     = {2, 3, 4, 5};
const byte pinsColonnes[COLONNES] = {6, 7, 8, 9};

// ----- LED -----
const int LED_BLEUE = 10;   // note >= 10
const int LED_ROUGE = 11;   // note < 10

// ----- Etapes de la saisie -----
const byte ETAPE_EMPLOYE    = 0;
const byte ETAPE_EVALUATION = 1;
const byte ETAPE_NOTE       = 2;
const byte ETAPE_ATTENTE    = 3;   // on attend la reponse de Qt
const byte ETAPE_RECHERCHE  = 4;   // touche A : recherche d'une evaluation par son numero

// Indices : employe | evaluation | note | (attente) | recherche
const char *PREFIXES[5]      = {"EMP:", "EVA:", "NOTE:", "", "CHERCHE:"};
const byte  LONGUEUR_MAX[5]  = {3, 2, 5, 0, 2};    // 001 | 05 | 15.25 | - | 08

const unsigned long DELAI_REPONSE = 4000;          // 4 s pour que Qt reponde

byte etape = ETAPE_EMPLOYE;
byte etapeEnvoyee = ETAPE_EMPLOYE;                 // etape dont on attend la reponse
String saisie = "";                                // chiffres tapes a l'etape en cours
String reponse = "";                               // ligne en cours de reception (Qt)
unsigned long debutAttente = 0;
bool ledResultat = false;                          // une LED de resultat est allumee

// ===========================================================================
//  Clavier : renvoie la touche appuyee, ou 0 si aucune
//  On met UNE ligne a 0 a la fois : si une colonne lit 0, la touche
//  (ligne, colonne) est appuyee.
// ===========================================================================
char lireClavier() {
  for (byte l = 0; l < LIGNES; l++) {
    digitalWrite(pinsLignes[l], LOW);
    for (byte c = 0; c < COLONNES; c++) {
      if (digitalRead(pinsColonnes[c]) == LOW) {
        delay(20);                                    // anti-rebond
        if (digitalRead(pinsColonnes[c]) == LOW) {
          while (digitalRead(pinsColonnes[c]) == LOW) // attendre le relachement
            ;
          digitalWrite(pinsLignes[l], HIGH);
          return touches[l][c];
        }
      }
    }
    digitalWrite(pinsLignes[l], HIGH);
  }
  return 0;
}

// ===========================================================================
//  LED
// ===========================================================================
void eteindreLeds() {
  digitalWrite(LED_BLEUE, LOW);
  digitalWrite(LED_ROUGE, LOW);
  ledResultat = false;
}

void clignoter(int led, int fois) {
  for (int i = 0; i < fois; i++) {
    digitalWrite(led, HIGH);
    delay(150);
    digitalWrite(led, LOW);
    delay(150);
  }
}

// ===========================================================================
//  Messages vers Qt
// ===========================================================================
void envoyerSaisie() {
  Serial.print("SAISIE:");
  Serial.println(saisie);
}

void changerEtape(byte nouvelleEtape) {
  etape = nouvelleEtape;
  saisie = "";
  Serial.print("ETAPE:");
  Serial.println(etape + 1);          // 1, 2, 3 ou 5 (recherche) : affiche dans Qt
}

// Envoie la saisie de l'etape en cours (ex. "EMP:001") et attend la reponse
void validerSaisie() {
  if (saisie.length() == 0 || saisie.endsWith(".")) {
    clignoter(LED_ROUGE, 1);          // rien a envoyer
    return;
  }
  Serial.print(PREFIXES[etape]);
  Serial.println(saisie);
  etapeEnvoyee = etape;
  etape = ETAPE_ATTENTE;
  debutAttente = millis();
}

// ===========================================================================
//  Reponse de Qt : OK, ERR, BLEU ou ROUGE
// ===========================================================================
void traiterReponse(String r) {
  r.trim();
  if (etape != ETAPE_ATTENTE)
    return;                           // reponse inattendue : ignoree

  if (r == "OK") {
    clignoter(LED_BLEUE, 1);
    changerEtape(etapeEnvoyee + 1);   // etape suivante
  } else if (r == "ERR") {
    clignoter(LED_ROUGE, 3);
    changerEtape(etapeEnvoyee);       // on recommence la meme etape
  } else if (r == "BLEU" || r == "ROUGE") {
    eteindreLeds();
    digitalWrite(r == "BLEU" ? LED_BLEUE : LED_ROUGE, HIGH);
    ledResultat = true;               // reste allumee jusqu'a la prochaine touche
    changerEtape(ETAPE_EMPLOYE);      // pret pour le jury suivant (ou une autre recherche)
  }
}

void lireReponseQt() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '\n') {
      traiterReponse(reponse);
      reponse = "";
    } else if (c != '\r') {
      reponse += c;
    }
  }
}

// ===========================================================================
//  Une touche du clavier
// ===========================================================================
void traiterTouche(char touche) {
  if (ledResultat)
    eteindreLeds();                   // nouvelle saisie : on eteint le resultat precedent

  if (touche == 'D') {                // annuler tout
    Serial.println("ANNULER");
    changerEtape(ETAPE_EMPLOYE);
    return;
  }
  if (etape == ETAPE_ATTENTE)
    return;                           // on attend Qt : les autres touches sont ignorees

  if (touche == 'A') {                // mode recherche par numero d'evaluation
    changerEtape(ETAPE_RECHERCHE);
    return;
  }

  if (touche >= '0' && touche <= '9') {
    if (saisie.length() < LONGUEUR_MAX[etape]) {
      saisie += touche;
      envoyerSaisie();
    }
  } else if (touche == '*') {         // virgule : seulement pour la note
    if (etape == ETAPE_NOTE && saisie.length() > 0 && saisie.indexOf('.') < 0
        && saisie.length() < LONGUEUR_MAX[etape]) {
      saisie += '.';
      envoyerSaisie();
    }
  } else if (touche == 'C') {         // effacer la saisie de l'etape
    saisie = "";
    envoyerSaisie();
  } else if (touche == '#') {         // valider
    validerSaisie();
  }
  // B : non utilisee
}

// ===========================================================================
void setup() {
  Serial.begin(9600);

  for (byte l = 0; l < LIGNES; l++) {
    pinMode(pinsLignes[l], OUTPUT);
    digitalWrite(pinsLignes[l], HIGH);
  }
  for (byte c = 0; c < COLONNES; c++)
    pinMode(pinsColonnes[c], INPUT_PULLUP);

  pinMode(LED_BLEUE, OUTPUT);
  pinMode(LED_ROUGE, OUTPUT);
  eteindreLeds();
  clignoter(LED_BLEUE, 1);            // test des 2 LED au demarrage
  clignoter(LED_ROUGE, 1);

  Serial.println("PRET");
  changerEtape(ETAPE_EMPLOYE);
}

void loop() {
  lireReponseQt();

  // Qt ne repond pas (application fermee ?) : on recommence l'etape
  if (etape == ETAPE_ATTENTE && millis() - debutAttente > DELAI_REPONSE) {
    clignoter(LED_ROUGE, 2);
    changerEtape(etapeEnvoyee);
  }

  char touche = lireClavier();
  if (touche)
    traiterTouche(touche);
}
