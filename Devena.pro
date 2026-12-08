
QT += core gui widgets printsupport charts network sql

CONFIG += c++17
TEMPLATE = app
TARGET = Devena

SOURCES += \
    main.cpp \
    participant.cpp \
    connection.cpp \
    chatbot.cpp \
    arduino.cpp \
    quizarduino.cpp

HEADERS += \
    participant.h \
    connection.h \
    chatbot.h \
    arduino.h \
    quizarduino.h

# Lecture des CV au format PDF
greaterThan(QT_MAJOR_VERSION, 5) {
    qtHaveModule(pdf) {
        QT += pdf
        DEFINES += HAS_QTPDF
    }
}

# Arduino (Quiz Devena) : partie ENTREE -> les 4 boutons de la carte choisissent la reponse.
# (La partie sortie, LEDs + buzzer, est dans la branche Rayan ; les deux sont reunies dans l'application integree.)
DEFINES += QUIZ_ENTREE
qtHaveModule(serialport) {
    QT += serialport
    DEFINES += HAS_SERIAL
}
