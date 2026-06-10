QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

# ── Chemins d'inclusion ─────────────────────────────────────────────────────
INCLUDEPATH += include

# ── Sources ─────────────────────────────────────────────────────────────────
SOURCES += \
    src/DeadlineHelper.cpp \
    src/DlgHelp.cpp \
    src/DlgSelectAOVs.cpp \
    src/DragDropLineEdit.cpp \
    src/MainWindow.cpp \
    src/RendermanHelper.cpp \
    src/main.cpp

# ── Headers ──────────────────────────────────────────────────────────────────
HEADERS += \
    include/DeadlineHelper.h \
    include/DlgHelp.h \
    include/DlgSelectAOVs.h \
    include/DragDropLineEdit.h \
    include/MainWindow.h \
    include/RendermanHelper.h

# ── Formulaires Qt Designer ──────────────────────────────────────────────────
FORMS += \
    ui/DlgHelp.ui \
    ui/DlgSelectAOVs.ui \
    ui/MainWindow.ui

# ── Ressources ───────────────────────────────────────────────────────────────
RESOURCES += \
    rc.qrc

# ── Icône de l'exécutable Windows ────────────────────────────────────────────
RC_ICONS = rc/icon.ico

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
