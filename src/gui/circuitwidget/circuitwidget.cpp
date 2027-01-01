/***************************************************************************
 *   Copyright (C) 2010 by Santiago González                               *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <QSplitter>
#include <QToolButton>
#include <QMessageBox>
#include <QFileDialog>
#include <QDesktopServices>
#include <QSettings>

#include "circuitwidget.h"
#include "clock.h"
#include "cronograma.h"
#include "panelelegido.h"
#include "editorwindow.h"
#include "mainwindow.h"
#include "simulator.h"
#include "circuit.h"
#include "appdialog.h"
#include "filebrowser.h"
#include "currentwidget.h"
#include "infowidget.h"
#include "thememanager.h"
#include "about.h"
#include "utils.h"

CircuitWidget* CircuitWidget::m_pSelf = 0l;

#include <functional>
#include <QTimer>
#include <QStandardPaths>
#include <QStyle>

CircuitWidget::CircuitWidget( QWidget *parent  )
             : QWidget( parent )
             , m_verticalLayout( this )
             , m_circView( this )
             , m_outPane( this )
             , m_circToolBar( *new QToolBar( this ) )
             , m_fileMenu( this )
             , m_infoMenu( this )
{
    setObjectName( "CircuitWidget" );
    m_pSelf = this;

    m_hideGui = false;

    m_appPropW = nullptr;
    m_about = nullptr;

    m_verticalLayout.setObjectName( "verticalLayout" );
    m_verticalLayout.setContentsMargins(0, 0, 0, 0);
    m_verticalLayout.setSpacing(0);


    m_mainSplitter = new QSplitter( this );
    m_mainSplitter->setObjectName("CircuitSplitter");
    m_mainSplitter->setOrientation( Qt::Vertical );
    m_verticalLayout.addWidget( m_mainSplitter );

    m_currentWidget = new CurrentWidget( this );

    m_infoWidget = new InfoWidget( this );
    m_infoWidget->setTargetSpeed( 100 );


    QWidget* topWidget = new QWidget;
    QVBoxLayout* panelLayout = new QVBoxLayout( topWidget );
    panelLayout->setContentsMargins(0, 0, 0, 0);
    panelLayout->setSpacing(0);
    panelLayout->addWidget( m_currentWidget );
    panelLayout->addWidget( m_infoWidget );

    m_panelSplitter = new QSplitter( this );
    m_panelSplitter->setObjectName("Panelplitter");
    m_panelSplitter->setOrientation( Qt::Horizontal );
    //m_panelSplitter->addWidget( m_currentWidget );
    //m_panelSplitter->addWidget( m_infoWidget );
    m_panelSplitter->addWidget( topWidget );
    m_panelSplitter->addWidget( &m_outPane );
    m_panelSplitter->setSizes( { int( 270*MainWindow::self()->fontScale() ), 500 } );

    m_mainSplitter->addWidget( &m_circView );
    m_cronograma = new Cronograma( this );
    m_mainSplitter->addWidget( m_cronograma );
    m_mainSplitter->addWidget( m_panelSplitter );
    m_mainSplitter->setStretchFactor( 0, 1 );
    m_mainSplitter->setStretchFactor( 1, 0 );
    m_mainSplitter->setCollapsible( 1, false );
    m_mainSplitter->setSizes( { 500, m_cronograma->sizeHint().height(), 100 } );

    QFont font( MainWindow::self()->defaultFontName(), 10, QFont::Bold );
    double scale = MainWindow::self()->fontScale();
    font.setPixelSize( 14*scale );
    m_msgLabel = new QLabel( this );
    m_msgLabel->setFont( font );

    m_recentCount = MainWindow::self()->settings()->value("Circuit/recentCircuits", 20 ).toInt();
    m_recentCount = qBound( 0, m_recentCount, (int)MaxRecentFiles );

    createActions();
    updateRecentFileActions();
    createToolBars();

    m_lastCircDir = MainWindow::self()->settings()->value("lastCircDir").toByteArray();
    if( m_lastCircDir.isEmpty() )
    {
        m_lastCircDir = QStandardPaths::writableLocation( QStandardPaths::DocumentsLocation )+"/circuito.sim2";
    }
    m_infoWidget->setRate();
}
CircuitWidget::~CircuitWidget() { }

void CircuitWidget::hideGui()
{
    m_circToolBar.hide();
    m_outPane.hide();
    m_panelSplitter->hide();
    m_hideGui = true;
}

void CircuitWidget::clear()
{
    if( m_appPropW )
    {
        m_appPropW->setParent( nullptr );
        m_appPropW->close();
        m_appPropW->deleteLater();
        m_appPropW = nullptr;
    }
    m_cronograma->limpiar();
    MainWindow::self()->panelElegido()->limpiar();
    m_circView.clear();
    m_infoWidget->setCircTime( 0 );
}

void CircuitWidget::createActions()
{
    for( int i=0; i<MaxRecentFiles; i++ )
    {
        recentFileActs[i] = new QAction( this );
        recentFileActs[i]->setVisible( false );
        connect( recentFileActs[i], &QAction::triggered,
                 this,              &CircuitWidget::openRecentFile, Qt::UniqueConnection );
    }

    newCircAct = new QAction( QIcon(":/new.svg"), tr("New C&ircuit\tCtrl+N"), this);
    newCircAct->setStatusTip( tr("Create a new Circuit"));
    connect( newCircAct, &QAction::triggered,
                   this, &CircuitWidget::newCircuit, Qt::UniqueConnection );

    openCircAct = new QAction( QIcon(":/open.svg"), tr("&Open Circuit\tCtrl+O"), this);
    openCircAct->setStatusTip( tr("Open an existing Circuit"));
    connect( openCircAct, &QAction::triggered,
                    this, &CircuitWidget::openCirc, Qt::UniqueConnection );

    saveCircAct = new QAction( QIcon(":/save.svg"), tr("&Save Circuit\tCtrl+S"), this);
    saveCircAct->setStatusTip( tr("Save the Circuit to disk"));
    connect( saveCircAct, &QAction::triggered,
                    this, QOverload<>::of(&CircuitWidget::saveCirc), Qt::UniqueConnection );

    saveCircAsAct = new QAction( QIcon(":/saveas.svg"),tr("Save Circuit &As...\tCtrl+Shift+S"), this);
    saveCircAsAct->setStatusTip( tr("Save the Circuit under a new name"));
    connect( saveCircAsAct, &QAction::triggered,
                      this, &CircuitWidget::saveCircAs, Qt::UniqueConnection );

    zoomFitAct = new QAction( QIcon(":/zoomfit.svg"),tr("Zoom to fit"), this);
    zoomFitAct->setStatusTip( tr("Zoom Circuit to fit all components"));
    connect( zoomFitAct, &QAction::triggered,
            CircuitView::self(), &CircuitView::zoomToFit, Qt::UniqueConnection );

    zoomSelAct = new QAction( QIcon(":/zoomsel.svg"),tr("Zoom to selected"), this);
    zoomSelAct->setStatusTip( tr("Zoom Circuit to fit all selected components"));
    connect( zoomSelAct, &QAction::triggered,
            CircuitView::self(), &CircuitView::zoomSelected, Qt::UniqueConnection );

    zoomOneAct = new QAction( QIcon(":/zoomone.svg"),tr("Zoom to Scale 1"), this);
    zoomOneAct->setStatusTip( tr("Zoom Circuit to Scale 1:1"));
    connect( zoomOneAct, &QAction::triggered,
             CircuitView::self(), &CircuitView::zoomOne, Qt::UniqueConnection );

    powerCircAct = new QAction( QIcon(":/poweroff.png"),tr("Start Simulation"), this);
    powerCircAct->setStatusTip(tr("Start Simulation"));
    powerCircAct->setIconText("Off");
    connect( powerCircAct, &QAction::triggered,
                     this, &CircuitWidget::powerCirc, Qt::UniqueConnection );

    pauseSimAct = new QAction( QIcon(":/pausesim.png"),tr("Pause Simulation"), this);
    pauseSimAct->setStatusTip(tr("Pause Simulation"));
    connect( pauseSimAct, &QAction::triggered,
             this, &CircuitWidget::pauseCirc, Qt::UniqueConnection );

    settAppAct = new QAction( QIcon(":/config.svg"),tr("Settings"), this);
    settAppAct->setStatusTip(tr("Settings"));
    connect( settAppAct, &QAction::triggered,
                   this, &CircuitWidget::settApp, Qt::UniqueConnection );

    infoAct = new QAction( QIcon(":/help.svg"),tr("SimulIDE Website"), this);
    infoAct->setStatusTip(tr("SimulIDE Website"));
    connect( infoAct, &QAction::triggered,
                this, &CircuitWidget::openInfo, Qt::UniqueConnection );
    
    aboutAct = new QAction( QIcon(":/about.svg"),tr("About SimulIDE"), this);
    aboutAct->setStatusTip(tr("About SimulIDE"));
    connect( aboutAct, &QAction::triggered,
                 this, &CircuitWidget::about, Qt::UniqueConnection );
    
    aboutQtAct = new QAction( QIcon(":/about.svg"),tr("About Qt"), this);
    aboutQtAct->setStatusTip(tr("About Qt"));
    connect( aboutQtAct, &QAction::triggered,
                   qApp, &QApplication::aboutQt, Qt::UniqueConnection );
}

void CircuitWidget::createToolBars()
{
    m_circToolBar.setObjectName( "m_circToolBar" );
    m_circToolBar.setMovable( false );

    auto addSpace = [this]( int width ){
        QWidget* spacer = new QWidget();
        if( width ) spacer->setFixedWidth( width );
        else        spacer->setSizePolicy( QSizePolicy::Expanding, QSizePolicy::Preferred );
        m_circToolBar.addWidget( spacer );
    };
    auto addButton = [this]( QString text, QString tip, std::function<void()> f ){
        QToolButton* button = new QToolButton();
        button->setText( text );
        button->setToolTip( tip );
        button->setCursor( Qt::PointingHandCursor );
        connect( button, &QToolButton::clicked, this, [f](){ f(); } );
        m_circToolBar.addWidget( button );
        return button;
    };

    QLabel* title = new QLabel( "Simulador" );
    title->setObjectName( "titulo" );
    m_circToolBar.addWidget( title );
    addSpace( 12 );

    m_simButton = addButton( "", "Arranca o detiene la simulación (F5)", [this](){ powerCirc(); } );
    m_simButton->setObjectName( "simular" );
    m_pauseButton = addButton( "Pausa", "Congela la simulación donde está", [this](){ pauseCirc(); } );
    m_stepButton = addButton( "Paso a paso", "Avanza hasta el próximo cambio del reloj y se detiene (F6)", [this](){ paso(); } );
    addSpace( 6 );
    m_circToolBar.addWidget( m_msgLabel );
    m_msgLabel->setObjectName( "estado" );
    m_msgLabel->setMaximumSize( QWIDGETSIZE_MAX, QWIDGETSIZE_MAX );
    addSpace( 0 );

    addButton( "Nuevo"  , "Circuito nuevo (Ctrl+N)"    , [this](){ newCircuit(); } );
    addButton( "Abrir"  , "Abrir un circuito (Ctrl+O)" , [this](){ openCirc(); } );
    addButton( "Guardar", "Guardar el circuito (Ctrl+S)", [this](){ saveCirc(); } );
    addSpace( 6 );
    addButton( "Centrar", "Muestra todo el circuito", [](){ CircuitView::self()->ajustar(); } );

    QToolButton* marks = addButton( "0/1", "Muestra u oculta los números sobre los cables", [](){} );
    marks->setCheckable( true );
    marks->setChecked( ThemeManager::self()->numeros() );
    connect( marks, &QToolButton::toggled, this, []( bool on ){
        ThemeManager::self()->setNumeros( on );
        MainWindow::self()->settings()->setValue( "numeros", on ); } );

    m_themeButton = addButton( "", "Cambia entre tema claro y oscuro", [](){
        ThemeManager* tm = ThemeManager::self();
        tm->setTheme( tm->isDark() ? Theme::Light : Theme::Dark ); } );

    // Everything else -------------------------------------
    QMenu* menu = new QMenu( this );
    menu->addAction( saveCircAsAct );
    m_fileMenu.setTitle( tr("Last Circuits") );
    for( int i=0; i<MaxRecentFiles; i++ ) m_fileMenu.addAction( recentFileActs[i] );
    menu->addMenu( &m_fileMenu );
    menu->addSeparator();
    menu->addAction( zoomSelAct );
    menu->addAction( zoomOneAct );
    menu->addSeparator();

    auto addToggle = [&]( QString text, bool on, std::function<void(bool)> f ){
        QAction* act = menu->addAction( text );
        act->setCheckable( true );
        act->setChecked( on );
        connect( act, &QAction::toggled, this, [f]( bool on ){ f( on ); } );
        return act;
    };
    addToggle( "Cables que se encienden", MainWindow::self()->settings()->value( "animar", true ).toBool()
             , []( bool on ){ Circuit::self()->setAnimateLogic( on ); Circuit::self()->update(); } );
    auto addPanel = [&]( QString text, QString key, QWidget* widget ){
        bool on = MainWindow::self()->settings()->value( key, true ).toBool();
        widget->setVisible( on );
        addToggle( text, on, [key, widget]( bool on ){
            widget->setVisible( on );
            MainWindow::self()->settings()->setValue( key, on ); } );
    };
    addPanel( "Diagrama de tiempos", "cronograma", m_cronograma );
    addPanel( "Componente elegido", "elegido", MainWindow::self()->panelElegido() );
    addToggle( "Detalles de la simulación", false, [this]( bool on ){ m_panelSplitter->setVisible( on ); } );
    m_editorAct = addToggle( "Editor de código", false, []( bool on ){ MainWindow::self()->mostrarEditor( on ); } );
    addToggle( "Archivos y bibliotecas", false, []( bool on ){ MainWindow::self()->mostrarPestanias( on ); } );
    menu->addSeparator();
    menu->addAction( settAppAct );
    m_infoMenu.setTitle( tr("Info") );
    m_infoMenu.addAction( infoAct );
    m_infoMenu.addAction( aboutAct );
    m_infoMenu.addAction( aboutQtAct );
    menu->addMenu( &m_infoMenu );

    QToolButton* more = addButton( "Más", "Más opciones", [](){} );
    more->setObjectName( "mas" );
    more->setMenu( menu );
    more->setPopupMode( QToolButton::InstantPopup );

    m_panelSplitter->setVisible( false );
    ThemeManager::self()->onThemeChange( this, [this](){ updateStyle(); } );
    updateButtons();
}

void CircuitWidget::updateStyle()
{
    ThemeManager* tm = ThemeManager::self();
    auto c = [tm]( Tono t ){ return tm->tono( t ).name(); };
    double s = MainWindow::self()->fontScale();
    auto px = [s]( double v ){ return QString::number( qRound( v*s ) )+"px"; };

    m_circToolBar.setStyleSheet(
        "QToolBar{ background:"+c( Tono::Panel )+"; border:0; border-bottom:1px solid "+c( Tono::Borde )
            +"; padding:"+px( 5 )+" "+px( 10 )+"; spacing:"+px( 5 )+"; }"
        "QLabel{ background:transparent; color:"+c( Tono::Texto )+"; font-size:"+px( 13 )+"; }"
        "QLabel#titulo{ font-size:"+px( 18 )+"; font-weight:bold; }"
        "QToolButton{ background:"+c( Tono::Ficha )+"; color:"+c( Tono::Texto )+"; border:1px solid "+c( Tono::Ficha )
            +"; border-radius:"+px( 8 )+"; padding:"+px( 6 )+" "+px( 11 )+"; font-size:"+px( 13 )+"; }"
        "QToolButton:hover, QToolButton:focus{ border-color:"+c( Tono::Azul )+"; }"
        "QToolButton:checked{ background:"+c( Tono::AltoFicha )+"; color:"+c( Tono::AltoTexto )+"; font-weight:bold; }"
        "QToolButton:disabled{ color:"+c( Tono::Cable )+"; }"
        "QToolButton#mas::menu-indicator{ image:none; }"
        "QToolButton#simular{ background:"+c( Tono::Accion )+"; color:"+c( Tono::AccionTexto )+"; border-color:"
            +c( Tono::Accion )+"; font-weight:bold; }"
        "QToolButton#simular[corriendo=\"true\"]{ background:"+c( Tono::Coral )+"; border-color:"+c( Tono::Coral )+"; color:#3A0D04; }"
        "QToolButton#simular:hover{ border-color:"+c( Tono::Texto )+"; }" );

    if( m_themeButton ) m_themeButton->setText( tm->isDark() ? "Tema claro" : "Tema oscuro" );
}

void CircuitWidget::updateButtons() // Follow the simulation state
{
    if( !m_simButton ) return;
    bool active = Simulator::self() && ( Simulator::self()->isRunning() || Simulator::self()->isPaused() );
    bool paused = Simulator::self() && Simulator::self()->isPaused();

    if( !active ) m_speed = "";
    m_simButton->setText( active ? "■  Detener" : "▶  Simular" );
    m_simButton->setEnabled( powerCircAct->isEnabled() );
    m_simButton->setProperty( "corriendo", active );
    m_simButton->style()->unpolish( m_simButton );
    m_simButton->style()->polish( m_simButton );
    m_pauseButton->setText( paused ? "Seguir" : "Pausa" );
    m_pauseButton->setEnabled( active && pauseSimAct->isEnabled() );
    m_stepButton->setEnabled( powerCircAct->isEnabled() );
}

void CircuitWidget::showSpeed( double percent )
{
    if( !m_simButton ) return;
    m_speed = "   Velocidad: "+QString::number( qRound( percent ) )+" %";
    if( Simulator::self() && Simulator::self()->isRunning() && m_msgType == 0 ) m_msgLabel->setText( m_msg+m_speed );
}

bool CircuitWidget::newCircuit()
{
    if( EditorWindow::self() && EditorWindow::self()->debugStarted() ) EditorWindow::self()->stop();
    else if( Simulator::self() ) powerCircOff();
    
    if( MainWindow::self()->windowTitle().endsWith('*') )
    {
        const QMessageBox::StandardButton ret
        = QMessageBox::warning(this, "CircuitWidget::newCircuit",
                               tr("\nCircuit has been modified.\n"
                                  "Do you want to save your changes?\n"),
          QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
                               
        if     ( ret == QMessageBox::Save )   saveCirc();
        else if( ret == QMessageBox::Cancel ) return false;
    }
    clear();

    Circuit::self()->setAutoBck( MainWindow::self()->autoBck() );

    m_curCirc = "";
    Simulator::self()->addToUpdateList( &m_outPane );

    MainWindow::self()->setFile( tr("New Circuit"));
    MainWindow::self()->settings()->setValue( "lastCircDir", m_lastCircDir );
    
    return true;
}

void CircuitWidget::openRecentFile()
{
    QAction* action = qobject_cast<QAction*>( sender() );
    if( !action ) return;

    QString file = action->data().toString();
    QFile pfile( file );
    if( pfile.exists() ) loadCirc( file );
    else{
        const QMessageBox::StandardButton ret
        = QMessageBox::warning( this, "CircuitWidget::openRecentFile",
                               tr("\nCan't find file:\n")+
                               file+"\n\n"+
                               tr("Do you want to remove it from Recent Circuits?\n"),
          QMessageBox::Yes | QMessageBox::No );

        if( ret != QMessageBox::Yes ) return;

        QSettings* settings = MainWindow::self()->settings();
        QStringList files = settings->value("recentCircList").toStringList();
        files.removeAll( file );
        settings->setValue("recentCircList", files );
        updateRecentFileActions();
    }
}

void CircuitWidget::openCirc()
{
    QString dir = m_lastCircDir;
    QString fileName = QFileDialog::getOpenFileName( MainWindow::self(), tr("Load Circuit"), dir,
                                        tr("Circuits (*.sim*);;All files (*.*)"));
    loadCirc( fileName );
}

void CircuitWidget::loadCirc( QString path )
{
    if( path.isEmpty() || !(path.endsWith(".sim2") || path.endsWith(".sim1") || path.endsWith(".simu")) )
        return;

    if( !newCircuit() ) return;
    Circuit::self()->loadCircuit( path );

    m_curCirc = path;
    m_lastCircDir = path;
    MainWindow::self()->setFile(path.split("/").last());

    if( m_hideGui ) return;
    m_circView.ajustar();

    QSettings* settings = MainWindow::self()->settings();
    settings->setValue( "lastCircDir", m_lastCircDir );

    updateRecentFiles();

    m_infoWidget->setCircTime( 0 );
}

void CircuitWidget::saveCirc()
{
    if( m_curCirc.isEmpty() || m_curCirc.endsWith(".simu") ) saveCircAs(); // Don't overwrite old .simu files
    else                      saveCirc( m_curCirc );
}

void CircuitWidget::saveCircAs()
{
    QString dir = m_lastCircDir;
    if( dir.endsWith(".simu") ) dir.replace( dir.size()-5, 5, ".sim2" ); // Old files are saved in current format
    QString fileName = QFileDialog::getSaveFileName( MainWindow::self(), tr("Save Circuit"), dir,
                                                     tr("Circuits (*.sim2);;All files (*.*)") );
    if( fileName.isEmpty() ) return;

    saveCirc( fileName );
}

void CircuitWidget::saveCirc( QString file )
{
    if     (  file.endsWith(".sim1") ) file.replace(".sim1",".sim2");
    else if(  file.endsWith(".simu") ) file.replace( file.size()-5, 5, ".sim2" );
    else if( !file.endsWith(".sim2") ) file.append(".sim2");

    if( Circuit::self()->saveCircuit( file ) )
    {
        m_curCirc = file;
        m_lastCircDir = file;
        MainWindow::self()->setFile( file.split("/").last() );
        MainWindow::self()->settings()->setValue( "lastCircDir", m_lastCircDir );
        updateRecentFiles();
    }
    else qDebug() << "\nError Saving Circuit:\n" << file;
}

void CircuitWidget::powerCirc()
{
    if( Simulator::self()->isPaused() || Simulator::self()->enPaso() ) powerCircOff();
    else if( powerCircAct->iconText() == "Off" ) powerCircOn();
    else if( powerCircAct->iconText() == "On" )  powerCircOff();
}

void CircuitWidget::powerCircOn()
{
    Circuit::self()->saveBackup(); // No backups are made while the simulation is running
    m_pasos = 0;

    powerCircAct->setIcon( QIcon(":/poweron.png") );
    powerCircAct->setText(tr("Stop Simulation"));
    powerCircAct->setEnabled( true );
    powerCircAct->setIconText("On");
    pauseSimAct->setIcon( QIcon(":/pausesim.png") );
    pauseSimAct->setEnabled( true );
    MainWindow::self()->setState("▶");
    setMsg( " "+tr("Running")+" ", 0 );

    Simulator::self()->startSim();
}

void CircuitWidget::powerCircOff()
{
    if( Simulator::self()->isRunning() ) Simulator::self()->stopSim();

    powerCircAct->setIcon( QIcon(":/poweroff.png") );
    powerCircAct->setText(tr("Start Simulation"));
    powerCircAct->setIconText("Off");
    powerCircAct->setEnabled( true );
    pauseSimAct->setEnabled( false );
    pauseSimAct->setText(tr("Pause Simulation"));
    MainWindow::self()->setState("■");
    setMsg( " "+tr("Stopped")+" ", 1 );

    m_infoWidget->setRate( 0, 0 );
    Circuit::self()->update();
}

void CircuitWidget::powerCircDebug()
{
    if( Simulator::self()->isRunning() ) Simulator::self()->stopSim();

    powerCircAct->setIcon( QIcon(":/powerdeb.png") );
    powerCircAct->setIconText("Debug");
    powerCircAct->setEnabled( false );
    pauseSimAct->setEnabled( false );
    MainWindow::self()->setState("❚❚");
    setMsg( " "+tr("Debug")+"❚❚", 3 );

    m_infoWidget->setRate(-1 );  //m_rateLabel->setText( tr("Speed: Debugger") );

    Simulator::self()->startSim( true );
}

void CircuitWidget::pauseDebug()
{
    m_paused = false;
    Simulator::self()->pauseSim();
}

void CircuitWidget::debugPaused()
{
    if( m_paused ) return;
    m_paused = true;

    setMsg( " "+tr("Debug")+"❚❚", 3 );
    MainWindow::self()->setState("❚❚");
}

void CircuitWidget::resumeDebug()
{
    setMsg( " "+tr("Debug")+"  ▶ ", 4 );
    MainWindow::self()->setState("▶");
    Simulator::self()->resumeSim();
}

void CircuitWidget::pauseCirc()
{
    if( Simulator::self()->simState() > SIM_PAUSED )
    {
        Simulator::self()->pauseSim();
        setMsg( " "+tr("Paused")+" ", 1 );
        MainWindow::self()->setState("❚❚");
        pauseSimAct->setText(tr("Resume Simulation"));
        pauseSimAct->setIcon( QIcon(":/simpaused.png") );
        powerCircAct->setIcon( QIcon(":/poweroff.png") );
        powerCircAct->setIconText("Off");
    }
    else if( Simulator::self()->isPaused() )
    {
        Simulator::self()->resumeSim();
        setMsg( " "+tr("Running")+" ", 0 );
        MainWindow::self()->setState("▶");
        pauseSimAct->setText(tr("Pause Simulation"));
        pauseSimAct->setIcon( QIcon(":/pausesim.png") );
        powerCircAct->setIcon( QIcon(":/poweron.png") );
        powerCircAct->setIconText("On");
    }
}

void CircuitWidget::paso()
{
    Simulator* sim = Simulator::self();
    if( !powerCircAct->isEnabled() || sim->enPaso() ) return;

    double fastest = 0;
    for( Component* comp : *Circuit::self()->compList() )
        if( Clock* clock = dynamic_cast<Clock*>( comp ) )
            if( clock->running() ) fastest = qMax( fastest, clock->freq() );

    // Stop a bit after the edge: outputs are settled and the change can be seen in the timing diagram
    uint64_t settle = fastest > 0 ? qMin( 250e9, 1e12/fastest/8 ) : 250e9;

    if( !sim->isRunning() )
    {
        sim->pedirPaso( settle, fastest > 0 );
        powerCircOn();
        return;
    }
    if( !sim->isPaused() ) sim->pauseSim();
    sim->pedirPaso( settle, fastest > 0 );
    sim->resumeSim();
}

void CircuitWidget::pasoListo( bool edge, bool rising )
{
    if( !Simulator::self()->isPaused() ) pauseCirc();
    m_pasos++;
    setMsg( "Paso "+QString::number( m_pasos )+( !edge ? "" : rising ? ": el reloj sube" : ": el reloj baja" ), 3 );
}

void CircuitWidget::updtAppDialog()
{
    if( m_appPropW ) m_appPropW->updtValues();
}

void CircuitWidget::settApp()
{
    if( !m_appPropW )
    {
        m_appPropW = new AppDialog( this );
        QPoint p = mapToGlobal( QPoint(50, 50) );
        m_appPropW->move( p.x(), p.y() );
    }
    m_appPropW->show();
}

void CircuitWidget::openInfo()
{ QDesktopServices::openUrl(QUrl("http://simulide.com")); }

void CircuitWidget::about()
{
    if( !m_about ) m_about = new AboutDialog( this );
    m_about->show();
}

void CircuitWidget::setError( QString error )
{
    setMsg( error, 2 );
    m_infoWidget->setRate( -1 );
}

void CircuitWidget::setMsg( QString msg, int type )
{
    static const Tono colors[] = { Tono::Accion, Tono::Suave, Tono::Coral, Tono::Azul, Tono::Azul }; // Ok, warning, error, debug, debug
    m_msg     = msg.trimmed();
    m_msgType = type;
    m_msgLabel->setToolTip( m_msg );
    m_msgLabel->setText( m_msg );
    m_msgLabel->setStyleSheet( type == 0 ? "" : "color:"+ThemeManager::self()->tono( colors[qBound( 0, type, 4 )] ).name()+"; font-weight:bold;" );
    QTimer::singleShot( 0, this, [this](){ updateButtons(); } ); // Once the simulation state has changed
}

void CircuitWidget::updateRecentFiles()
{
    QSettings* settings = MainWindow::self()->settings();
    QStringList files = settings->value("recentCircList").toStringList();
    files.removeAll( m_curCirc );
    files.prepend( m_curCirc );
    while( files.size() > MaxRecentFiles ) files.removeLast();

    settings->setValue("recentCircList", files );
    updateRecentFileActions();
}

void CircuitWidget::updateRecentFileActions()
{
    QSettings* settings = MainWindow::self()->settings();
    QStringList files = settings->value("recentCircList").toStringList();

    int numRecentFiles = qMin( files.size(), m_recentCount );

    for( int i=0; i<numRecentFiles; i++ )
    {
        QString text = QString::number(i + 1)+"- "+ getFileName( files[i] );
        recentFileActs[i]->setText(text);
        recentFileActs[i]->setData( files[i] );
        recentFileActs[i]->setVisible( true );
    }
    for( int i=numRecentFiles; i<MaxRecentFiles; i++ ) recentFileActs[i]->setVisible(false);
}

void CircuitWidget::setRecentCount( int n )
{
    m_recentCount = qBound( 0, n, (int)MaxRecentFiles );
    MainWindow::self()->settings()->setValue("Circuit/recentCircuits", m_recentCount );
    updateRecentFileActions();
}

void CircuitWidget::updateIcons()
{
    newCircAct->setIcon(    ThemeManager::self()->icon(":/new.svg") );
    openCircAct->setIcon(   ThemeManager::self()->icon(":/open.svg") );
    saveCircAct->setIcon(   ThemeManager::self()->icon(":/save.svg") );
    saveCircAsAct->setIcon( ThemeManager::self()->icon(":/saveas.svg") );
    zoomFitAct->setIcon(    ThemeManager::self()->icon(":/zoomfit.svg") );
    zoomSelAct->setIcon(    ThemeManager::self()->icon(":/zoomsel.svg") );
    zoomOneAct->setIcon(    ThemeManager::self()->icon(":/zoomone.svg") );
    settAppAct->setIcon(    ThemeManager::self()->icon(":/config.svg") );
    infoAct->setIcon(       ThemeManager::self()->icon(":/help.svg") );
    aboutAct->setIcon(      ThemeManager::self()->icon(":/about.svg") );
    aboutQtAct->setIcon(    ThemeManager::self()->icon(":/about.svg") );


    // Restore power/pause icons based on current simulation state
    ///QString state = powerCircAct->iconText();
    ///if     ( state == "On"    ) powerCircAct->setIcon( ThemeManager::self()->icon("/:poweron.png") );
    ///else if( state == "Debug" ) powerCircAct->setIcon( ThemeManager::self()->icon("/:powerdeb.png") );
    ///else                        powerCircAct->setIcon( ThemeManager::self()->icon("/:poweroff.png") );
    ///
    ///if( Simulator::self()->isPaused() )
    ///    pauseSimAct->setIcon( ThemeManager::self()->icon("simpaused.png") );
    ///else pauseSimAct->setIcon( ThemeManager::self()->icon("pausesim.png") );
}
