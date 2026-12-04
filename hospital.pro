#-------------------------------------------------
# 实验3：医院诊疗系统用户信息管理
# Qt SQL 数据库模块 + Model/View 结构
#-------------------------------------------------

QT       += core gui widgets sql

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG   += c++11
QMAKE_CXXFLAGS += -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8

TARGET   = hospital
TEMPLATE = app

# 源码统一使用 UTF-8 编码（无 BOM）
CODECFORTR = UTF-8

SOURCES += \
    main.cpp \
    db/database.cpp \
    service/queryservice.cpp \
    model/patientmodel.cpp \
    model/delegates.cpp \
    ui/formdialog.cpp \
    ui/loginpage.cpp \
    ui/homepage.cpp \
    ui/patientpage.cpp \
    ui/crudpage.cpp \
    ui/mainwindow.cpp

HEADERS += \
    db/database.h \
    service/queryservice.h \
    model/patientmodel.h \
    model/delegates.h \
    ui/formdialog.h \
    ui/loginpage.h \
    ui/homepage.h \
    ui/patientpage.h \
    ui/crudpage.h \
    ui/mainwindow.h \
    ui/appinfo.h

DISTFILES += \
    sql/schema.sql

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
