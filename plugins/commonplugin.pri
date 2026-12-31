# Common qmake settings for SimulIDE plugins. Included from each plugin .pro
#
# Each plugin has a build.sh that runs qmake from its own build directory:
#   plugins/<name>/build/   qmake and make run here (out-of-source)
#
# Output (all under plugins/<name>/build):
#   build/bin/lib<name>.so  final plugin
#   build/obj/              object files and moc/rcc/ui output
#
# Nothing is copied or moved at build time. Deployment is a separate step.


TEMPLATE = lib
CONFIG += plugin
CONFIG += qt
CONFIG += warn_on
CONFIG *= c++11

QT += core
QT += xml
QT += widgets

DESTDIR     = $$OUT_PWD/bin
OBJECTS_DIR = $$OUT_PWD/obj
MOC_DIR     = $$OUT_PWD/obj
RCC_DIR     = $$OUT_PWD/obj
UI_DIR      = $$OUT_PWD/obj

mkpath($$DESTDIR)

INCLUDEPATH += $$PWD/../src/plugins

win32 {
    CONFIG -= debug_and_release debug_and_release_target
    DEFINES += _WIN32_WINNT=0x0603 WINVER=0x0603   # Windows 8.1
    contains( QT_ARCH, x86_64 ) { ARQ_WIN = 64 } else {
        ARQ_WIN = 32
        QMAKE_CXXFLAGS += -msse2 -mfpmath=sse -mstackrealign
    }
    # Host exports its API with __declspec(dllexport), plugins import it
    DEFINES += MAINMODULE_EXPORT=__declspec\\\(dllimport\\\)
    LIBS += $$PWD/../lib/win$$ARQ_WIN/libsimulide.a
}
unix {
    DEFINES += MAINMODULE_EXPORT=
}

message( "------  SIMULIDE PLUGIN  -------" )
message( "  Output: $$DESTDIR/$${TARGET}.so (unix) / .dll (win)" )
message( "-----------------------------" )
