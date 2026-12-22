QT += core gui widgets sql printsupport charts network multimedia
CONFIG += c++17
TEMPLATE = app
TARGET = devena

# Module de Rayan : login, tableau de bord, Employes,
# droits d'acces par role, mot de passe oublie par email, connexion par reconnaissance faciale.
# (Les autres modules sont dans l'application integree, branche main : DEVENA_INTEGRATION.)
SOURCES += \
    main.cpp \
    appshell.cpp \
    connection.cpp \
    SessionManager.cpp \
    motdepasseoublie.cpp \
    faceid.cpp \
    mailer.cpp \
    employee.cpp \
    arduino.cpp \
    quizarduino.cpp

HEADERS += \
    appshell.h \
    connection.h \
    SessionManager.h \
    motdepasseoublie.h \
    faceid.h \
    mailer.h \
    employee.h \
    arduino.h \
    quizarduino.h

# Icone de l'application (barre des taches + fichier .exe)
RC_ICONS = devena.ico
RESOURCES += icons.qrc

# Arduino (Quiz Devena) : partie SORTIE -> LED verte / rouge et buzzer commandes par l'application.
# Programme de la carte : devena_quiz/devena_quiz.ino   -   cablage : docs/cablage.svg
DEFINES += QUIZ_SORTIE
qtHaveModule(serialport) {
    QT += serialport
    DEFINES += HAS_SERIAL
}
