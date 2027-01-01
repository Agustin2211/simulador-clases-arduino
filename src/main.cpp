/***************************************************************************
 *   Copyright (C) 2012 by Santiago González                               *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <QApplication>
#include <QTranslator>
#include <QLibraryInfo>
#include <QStandardPaths>
#include <QtGui>
#include <cstdio>
#ifdef _WIN32
#include <windows.h>
#endif

#include "mainwindow.h"
#include "circuitwidget.h"
#include "editorwindow.h"
#include "batchtest.h"
#include "explicartest.h"

void myMessageOutput( QtMsgType type, const QMessageLogContext &context, const QString &msg )
{
    QByteArray localMsg = msg.toLocal8Bit();
    const char* file     = context.file ? context.file : "";
    const char* function = context.function ? context.function : "";
    switch (type) {
    case QtDebugMsg:
        if( CircuitWidget::self() ) CircuitWidget::self()->simDebugMessage( msg );
        fprintf( stderr, "%s \n", localMsg.constData() );
        break;
    case QtInfoMsg:
        fprintf(stderr, "Info: %s (%s:%u, %s)\n", localMsg.constData(), file, context.line, function);
        break;
    case QtWarningMsg:
        fprintf(stderr, "Warning: %s (%s:%u, %s)\n", localMsg.constData(), file, context.line, function);
        break;
    case QtCriticalMsg:
        fprintf(stderr, "Critical: %s (%s:%u, %s)\n", localMsg.constData(), file, context.line, function);
        break;
    case QtFatalMsg:
        fprintf(stderr, "Fatal: %s (%s:%u, %s)\n", localMsg.constData(), file, context.line, function);
        break;
    }
}

QString langFile( QString locale )
{
    QString langF = ":/simulide_"+locale+".qm";

    if( !QFile::exists( langF ) ) langF = "";

    return langF;
}

int main( int argc, char *argv[] )
{
    qInstallMessageHandler( myMessageOutput );

#ifdef _WIN32
    // Use the console it was started from, unless the output is already redirected
    if( _fileno( stderr ) < 0 && AttachConsole(ATTACH_PARENT_PROCESS)) {
        freopen("CONOUT$", "w", stdout);
        freopen("CONOUT$", "w", stderr);
    }
#endif

    QApplication app( argc, argv );

    QSettings settings( QStandardPaths::standardLocations( QStandardPaths::AppDataLocation).first()+"/simulide.ini",  QSettings::IniFormat, 0l );

    QString locale = QLocale::system().name();
    if( settings.contains( "language" ) ) locale = settings.value( "language" ).toString();

    QString langF = langFile( locale );
    if( langF == "" )
    {
        locale = QLocale::system().name().split("_").first();
        langF = langFile( locale );
    }
    if( langF == "" ) langF = ":/simulide_en.qm";

    QTranslator translator;
    if( translator.load( langF ) )
        app.installTranslator( &translator );

    QTranslator qtTranslator;                 // Standard dialogs (open, save...)
    if( qtTranslator.load( "qtbase_"+langF.section( "simulide_", 1 ).section( ".", 0, 0 )
                         , QLibraryInfo::location( QLibraryInfo::TranslationsPath ) ) )
        app.installTranslator( &qtTranslator );

    app.setApplicationVersion( APP_VERSION );

    MainWindow window;
    window.setLoc( locale );
    window.show();

    bool noGui = false;

    const QStringList args = app.arguments(); // argv loses accents in Windows
    argc = args.size();
    for( int i=1; i<argc; ++i )
    {
        QString arg = args.at( i );

        if( arg == "-nogui")
        {
            window.hideGui();
            noGui = true;
        }
        else if( arg == "-test" )
        {
            i++;
            if( i >= argc ){
                qDebug() <<"ERROR: missing argument for"<< arg;
                return 1;
            }
            arg = args.at( i );
            QTimer::singleShot( 500, [arg](){ BatchTest::doBatchTest( arg ); } );
            break;
        }
        else if( arg == "-explicar" && i+2 < argc ) // Automatic test of the classroom tools
        {
            QString file = args.at( i+1 );
            int steps = args.at( i+2 ).toInt();
            QTimer::singleShot( 500, [file, steps](){ ExplicarTest::correr( file, steps ); } );
            break;
        }
        else{
            QString file = "file://";
            if( arg.startsWith( file ) ) arg.replace( file, "" ).replace("\r\n", "" ).replace("%20", " ");
#ifdef _WIN32
            if( arg.startsWith( "/" )) arg.remove( 0, 1 );
#endif
            if( !QFile::exists( arg ) ){
                qDebug() <<"ERROR: unrecognized argument"<< arg;
                break;
            }
            if( arg.endsWith(".sim2") || arg.endsWith(".sim1") || arg.endsWith(".simu") )
            {
                QTimer::singleShot( 500, CircuitWidget::self()
                                  , [arg,noGui]()->void{ CircuitWidget::self()->loadCirc( arg );
                                                   if( noGui ) MainWindow::self()->hideGui(); } );
            }
            else{
                QTimer::singleShot( 500, CircuitWidget::self()
                                   , [arg]()->void{ MainWindow::self()->mostrarEditor( true ), EditorWindow::self()->loadFile( arg ); } );
            }
            break;
        }
    }

    return app.exec();
}

