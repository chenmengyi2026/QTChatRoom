QT += core gui widgets network

CONFIG += c++11
TARGET = ChatServer
TEMPLATE = app

INCLUDEPATH += $$PWD/../common

SOURCES += main.cpp \
           chatserver.cpp \
           clienttask.cpp \
           serverwindow.cpp

HEADERS += chatserver.h \
           clienttask.h \
           serverwindow.h
