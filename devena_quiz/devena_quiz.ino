/*
 * Devena — Quiz Arduino
 * ---------------------------------------------------------------
 * 4 boutons = 4 réponses, LED verte = bonne réponse,
 * LED rouge = mauvaise réponse, buzzer = début et fin du quiz.
 *
 * Câblage (Arduino Uno) :
 *   Bouton 1 -> D2   (autre patte -> GND)   } résistances de tirage
 *   Bouton 2 -> D3   (autre patte -> GND)   } INTERNES (INPUT_PULLUP) :
 *   Bouton 3 -> D4   (autre patte -> GND)   } aucune résistance à ajouter
 *   Bouton 4 -> D5   (autre patte -> GND)   }
 *   LED verte : D8 -> résistance 220 Ω -> anode (patte longue), cathode -> GND
 *   LED rouge : D9 -> résistance 220 Ω -> anode (patte longue), cathode -> GND
 *   Buzzer    : + -> D10, - -> GND
 *
 * Protocole série (9600 bauds, une commande par ligne) :
 *   Arduino -> Devena : "READY"        au démarrage
 *                       "BTN:1".."BTN:4" quand un bouton est appuyé
 *   Devena -> Arduino : "START"  mélodie de début
 *                       "OK"     LED verte 1 s + bip aigu
 *                       "KO"     LED rouge 1 s + bip grave
 *                       "END"    mélodie de fin
 *                       "PING"   répond "PONG" (test de connexion)
 */

const byte BOUTONS[4]  = {2, 3, 4, 5};
const byte LED_VERTE   = 8;
const byte LED_ROUGE   = 9;
const byte BUZZER      = 10;

const unsigned long ANTI_REBOND_MS = 40;   // filtre les rebonds mécaniques
const unsigned long DUREE_LED_MS   = 1000;

bool          etatStable[4]     = {HIGH, HIGH, HIGH, HIGH};
bool          dernierEtat[4]    = {HIGH, HIGH, HIGH, HIGH};
unsigned long dernierChgt[4]    = {0, 0, 0, 0};
unsigned long finLed            = 0;
String        ligne;

void setup() {
  Serial.begin(9600);
  for (byte i = 0; i < 4; i++) pinMode(BOUTONS[i], INPUT_PULLUP);
  pinMode(LED_VERTE, OUTPUT);
  pinMode(LED_ROUGE, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  // Petit test au démarrage : les deux LED clignotent une fois
  digitalWrite(LED_VERTE, HIGH);
  digitalWrite(LED_ROUGE, HIGH);
  delay(200);
  eteindreLeds();
  Serial.println("READY");
}

void loop() {
  lireBoutons();
  lireCommandes();
  if (finLed && millis() > finLed) {   // extinction automatique des LED
    eteindreLeds();
    finLed = 0;
  }
}

// ---- Boutons : envoie BTN:n à l'appui (front descendant, anti-rebond) ----
void lireBoutons() {
  for (byte i = 0; i < 4; i++) {
    bool lu = digitalRead(BOUTONS[i]);
    if (lu != dernierEtat[i]) dernierChgt[i] = millis();
    if (millis() - dernierChgt[i] > ANTI_REBOND_MS && lu != etatStable[i]) {
      etatStable[i] = lu;
      if (lu == LOW) {                 // LOW = bouton appuyé (INPUT_PULLUP)
        Serial.print("BTN:");
        Serial.println(i + 1);
        tone(BUZZER, 1500, 25);        // petit clic sonore
      }
    }
    dernierEtat[i] = lu;
  }
}

// ---- Commandes envoyées par Devena ----
void lireCommandes() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      ligne.trim();
      if (ligne.length()) executer(ligne);
      ligne = "";
    } else if (ligne.length() < 16) {
      ligne += c;
    }
  }
}

void executer(const String &cmd) {
  if (cmd == "START")      melodieDebut();
  else if (cmd == "END")   melodieFin();
  else if (cmd == "OK")    bonneReponse();
  else if (cmd == "KO")    mauvaiseReponse();
  else if (cmd == "PING")  Serial.println("PONG");
}

void eteindreLeds() {
  digitalWrite(LED_VERTE, LOW);
  digitalWrite(LED_ROUGE, LOW);
}

void bonneReponse() {
  eteindreLeds();
  digitalWrite(LED_VERTE, HIGH);
  tone(BUZZER, 1800, 120);
  finLed = millis() + DUREE_LED_MS;
}

void mauvaiseReponse() {
  eteindreLeds();
  digitalWrite(LED_ROUGE, HIGH);
  tone(BUZZER, 300, 300);
  finLed = millis() + DUREE_LED_MS;
}

// Do - Mi - Sol - Do aigu : le quiz commence
void melodieDebut() {
  const int notes[] = {523, 659, 784, 1047};
  for (byte i = 0; i < 4; i++) { tone(BUZZER, notes[i], 140); delay(170); }
  noTone(BUZZER);
}

// Sol - Mi - Do + les deux LED clignotent : le quiz est terminé
void melodieFin() {
  const int notes[] = {784, 659, 523};
  for (byte i = 0; i < 3; i++) {
    digitalWrite(LED_VERTE, HIGH); digitalWrite(LED_ROUGE, HIGH);
    tone(BUZZER, notes[i], 200); delay(230);
    eteindreLeds(); delay(60);
  }
  tone(BUZZER, 523, 600);
}
