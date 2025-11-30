QT += widgets network charts
CONFIG += c++14 console
CONFIG -= app_bundle
CONFIG += warn_on

TEMPLATE = app
TARGET = lab4_client

SOURCES += \
    src/main.cpp \
    src/mainwindow.cpp \
    src/datasetmodel.cpp \
    src/datacommon.cpp

HEADERS += \
    src/mainwindow.h \
    src/datasetmodel.h \
    src/datacommon.h

RESOURCES +=

# Enable high DPI scaling where available
DEFINES += QT_DEPRECATED_WARNINGS QT_DISABLE_DEPRECATED_BEFORE=0x050f00

# Use UTF-8 source encoding
QMAKE_CXXFLAGS += -std=c++14
