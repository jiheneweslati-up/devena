
QT += core gui widgets sql printsupport charts network multimedia

CONFIG += c++17

TEMPLATE = app
TARGET = devena

# ==========================================
# SOURCES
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
    equipe.cpp \
    mainwindow.cpp \
    arduino.cpp \
    quizarduino.cpp

# ==========================================
# HEADERS
# ==========================================

HEADERS += \
    appshell.h \
    connection.h \
    SessionManager.h \
    motdepasseoublie.h \
    faceid.h \
    mailer.h \
    employee.h \
    equipe.h \
    mainwindow.h \
    arduino.h \
    quizarduino.h

# ==========================================
# RESOURCES
# ==========================================

RC_ICONS = devena.ico

RESOURCES += \
    icons.qrc

# ==========================================
# ARDUINO
# ==========================================

DEFINES += QUIZ_SORTIE

qtHaveModule(serialport) {
    QT += serialport
    DEFINES += HAS_SERIAL
}
