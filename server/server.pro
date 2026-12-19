#-------------------------------------------------
# 服务器端（多线程：QThreadPool + 每连接一个 QRunnable）
#-------------------------------------------------
QT       += core gui widgets network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG   += c++11
QMAKE_CXXFLAGS += -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8
CODECFORTR = UTF-8

TARGET   = chatserver
TEMPLATE = app

INCLUDEPATH += ../shared

SOURCES += \
    main.cpp \
    serverwindow.cpp \
    servercore.cpp \
    clienttask.cpp

HEADERS += \
    serverwindow.h \
    servercore.h \
    clienttask.h \
    ../shared/chatprotocol.h
