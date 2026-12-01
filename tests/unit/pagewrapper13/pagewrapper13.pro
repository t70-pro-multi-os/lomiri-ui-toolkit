include(../test-include-x11.pri)
QT += core-private qml-private quick-private gui-private LomiriToolkit

SOURCES += \
    tst_pagewrapper.cpp

DISTFILES += \
    Document.qml \
    TestApp.qml
