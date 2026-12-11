QT += core gui widgets
CONFIG += c++17
CONFIG -= app_bundle
TEMPLATE = app
TARGET = ThreadedParser

SOURCES += main.cpp \
           mainwindow.cpp \
           parser.cpp

HEADERS += mainwindow.h \
           parser.h
