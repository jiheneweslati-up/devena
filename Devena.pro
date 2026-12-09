QT       += core gui widgets sql charts printsupport serialport

CONFIG   += c++17
TARGET    = Devena
TEMPLATE  = app

SOURCES += \
    main.cpp \
    connexion.cpp \
    evaluation.cpp \
    arduino.cpp

HEADERS += \
    header.h \
    connexion.h \
    evaluation.h \
    arduino.h

FORMS += \
    mainwindow.ui

DISTFILES += \
    database/devena.sql \
    README.md \
    arduino/devena_jury/devena_jury.ino
