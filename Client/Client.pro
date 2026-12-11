QT += core gui widgets network

CONFIG += c++11
TARGET = ChatClient
TEMPLATE = app

INCLUDEPATH += $$PWD/../common

SOURCES += main.cpp \
           chatclient.cpp \
           clientwindow.cpp

HEADERS += chatclient.h \
           clientwindow.h
