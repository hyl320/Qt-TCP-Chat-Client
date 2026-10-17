QT       += core gui network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17
CONFIG += console

SOURCES += \
    main.cpp \
    widget.cpp \
    src/network/TcpClientNet.cpp \
    src/ui/BubbleDelegate.cpp \
    src/ui/ChatMainWindow.cpp \
    src/ui/LoginDialog.cpp

HEADERS += \
    widget.h \
    src/protocol/ChatProtocol.h \
    src/network/TcpClientNet.h \
    src/model/ChatMessageModel.h \
    src/ui/BubbleDelegate.h \
    src/ui/ChatMainWindow.h \
    src/ui/LoginDialog.h

FORMS += \
    widget.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
