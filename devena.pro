QT += core gui widgets sql printsupport charts network multimedia

CONFIG += c++17

TEMPLATE = app
TARGET = devena

INCLUDEPATH += $$PWD \
    $$PWD/modules/evaluations     # evaluationswindow.h, inclus par le code genere depuis le .ui

# Les quatre modules sont dans l'application (voir appshell.cpp)
DEFINES += DEVENA_INTEGRATION

# ==========================================
# APPLICATION : login, tableau de bord, Employes (Rayan)
# ==========================================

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
    quizarduino.h \
    modules/droits.h

# ==========================================
# EQUIPES (Alaa)
# ==========================================

SOURCES += \
    modules/equipes/equipeswindow.cpp \
    modules/equipes/equipe.cpp \
    modules/equipes/arduinorfid.cpp

HEADERS += \
    modules/equipes/equipeswindow.h \
    modules/equipes/equipe.h \
    modules/equipes/arduinorfid.h

# ==========================================
# PROJETS (Jihene)
# ==========================================

SOURCES += \
    modules/projets/projetswindow.cpp \
    modules/projets/projet.cpp

HEADERS += \
    modules/projets/projetswindow.h \
    modules/projets/projet.h

FORMS += modules/projets/projetswindow.ui

# ==========================================
# PARTICIPANTS (Nour)
# ==========================================

SOURCES += \
    modules/participants/participant.cpp \
    modules/participants/chatbot.cpp

HEADERS += \
    modules/participants/participant.h \
    modules/participants/chatbot.h

# Lecture des CV au format PDF
qtHaveModule(pdf) {
    QT += pdf
    DEFINES += HAS_QTPDF
}

# ==========================================
# EVALUATIONS (Amin)
# ==========================================

SOURCES += \
    modules/evaluations/evaluationswindow.cpp \
    modules/evaluations/evaluation.cpp \
    modules/evaluations/arduinojury.cpp

HEADERS += \
    modules/evaluations/evaluationswindow.h \
    modules/evaluations/evaluation.h \
    modules/evaluations/arduinojury.h

FORMS += modules/evaluations/evaluationswindow.ui

# ==========================================
# RESSOURCES
# ==========================================

RC_ICONS = devena.ico

RESOURCES += \
    icons.qrc

# ==========================================
# ARDUINO
# ==========================================

# Le port serie est obligatoire : Projets (ecran LCD) et Evaluations (clavier du jury).
QT += serialport
DEFINES += HAS_SERIAL

# Quiz : boutons (entree) et LEDs + buzzer (sortie)
DEFINES += QUIZ_ENTREE QUIZ_SORTIE
