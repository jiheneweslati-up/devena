# Devena — Quiz Arduino (Rayan Trabelsi)

Un quiz dans l'application Devena : on répond avec **4 boutons** branchés sur une carte **Arduino Uno**.
La **LED verte** s'allume pour une bonne réponse, la **LED rouge** pour une mauvaise, et le **buzzer** marque le début et la fin du quiz.

![Schéma de câblage](docs/cablage.svg)

## Contenu
| Fichier | Rôle |
|---|---|
| `devena_quiz/devena_quiz.ino` | Programme de la carte (IDE Arduino) |
| `qt/quizarduino.h`, `qt/quizarduino.cpp` | Fenêtre « Quiz Arduino » de Devena (Qt, port série) |
| `docs/cablage.svg`, `docs/cablage_gros_plans.svg` | Schéma de câblage et gros plans |

## Matériel et câblage (Arduino Uno)
| Composant | Broche | Remarque |
|---|---|---|
| Boutons 1 à 4 (2 cosses) | D2, D3, D4, D5 | autre cosse vers GND, pas de résistance (`INPUT_PULLUP`) |
| LED verte | D8 | via résistance 220 Ω, patte courte vers GND |
| LED rouge | D9 | via résistance 220 Ω, patte courte vers GND |
| Buzzer | D10 (+) | patte − vers GND |

## Dialogue série (9600 bauds, une commande par ligne)
- Carte → Devena : `READY` au démarrage, `BTN:1` … `BTN:4` à chaque appui.
- Devena → Carte : `START` (mélodie de début), `OK` (LED verte), `KO` (LED rouge), `END` (mélodie de fin), `PING` → `PONG`.

## Intégrer dans le projet Qt Devena
1. Copier `qt/quizarduino.h` et `qt/quizarduino.cpp` dans le projet et les ajouter à `SOURCES` / `HEADERS`.
2. Dans le `.pro` :
   ```
   qtHaveModule(serialport) {
       QT += serialport
       DEFINES += HAS_SERIAL
   }
   ```
   (sans le module Qt Serial Port, le quiz fonctionne à la souris, en mode simulation)
3. Ouvrir la fenêtre : `QuizArduinoDialog dlg(this); dlg.exec();`

## Utilisation
1. Téléverser `devena_quiz.ino` avec l'IDE Arduino, puis **fermer le moniteur série**.
2. Dans Devena : tableau de bord → « ◆ Quiz Arduino » → choisir le port COM de la carte → « Connecter la carte » → « Démarrer le quiz ».
