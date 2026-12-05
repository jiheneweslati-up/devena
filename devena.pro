
QT += core gui widgets printsupport sql
CONFIG += c++17

SOURCES += \
    arduino.cpp \
    equipe.cpp \
    main.cpp \
    mainwindow.cpp \
    connection.cpp

HEADERS += \
    arduino.h \
    connection.h \
    equipe.h \
    mainwindow.h

FORMS += \
    mainwindow.ui

qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
