#-------------------------------------------------
# 客户端（QTcpSocket 异步 + QStackedWidget 两页）
#-------------------------------------------------
QT       += core gui widgets network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG   += c++11
QMAKE_CXXFLAGS += -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8
CODECFORTR = UTF-8

TARGET   = chatclient
TEMPLATE = app

INCLUDEPATH += ../shared

SOURCES += \
    main.cpp \
    clientwindow.cpp

HEADERS += \
    clientwindow.h \
    ../shared/chatprotocol.h
