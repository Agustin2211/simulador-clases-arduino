/***************************************************************************
 *   Classroom tools: chosen component, at the right                       *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QTimer>
#include <QVBoxLayout>

#include "panelelegido.h"
#include "ventanatabla.h"
#include "circuit.h"
#include "clock-base.h"
#include "component.h"
#include "e-led.h"
#include "fixedvolt.h"
#include "flipflopbase.h"
#include "gate.h"
#include "iopin.h"
#include "mainwindow.h"
#include "senales.h"
#include "simulator.h"
#include "switch_base.h"
#include "tablas.h"
#include "thememanager.h"

PanelElegido::PanelElegido( QWidget* parent )
            : QWidget( parent )
{
    setObjectName( "panelElegido" );
    const double s = MainWindow::self()->fontScale();
    setMinimumWidth( 190*s );

    QVBoxLayout* layout = new QVBoxLayout( this );
    layout->setContentsMargins( 0, 0, 0, 10*s );
    layout->setSpacing( 6*s );

    m_label = new QLabel;
    m_label->setWordWrap( true );
    m_label->setTextFormat( Qt::RichText );
    m_label->setAlignment( Qt::AlignTop | Qt::AlignLeft );
    m_label->setContentsMargins( 12*s, 10*s, 12*s, 6*s );

    QScrollArea* scroll = new QScrollArea( this );
    scroll->setFrameShape( QFrame::NoFrame );
    scroll->setHorizontalScrollBarPolicy( Qt::ScrollBarAlwaysOff );
    scroll->setWidgetResizable( true );
    scroll->setWidget( m_label );
    layout->addWidget( scroll, 1 );

    QPushButton* button = new QPushButton( "Tabla de todo el circuito", this );
    button->setToolTip( "Prueba todas las combinaciones de las entradas y muestra qué da cada una" );
    button->setMinimumHeight( 34*s );
    connect( button, &QPushButton::clicked, this, [this](){ mostrarTabla(); } );
    QHBoxLayout* row = new QHBoxLayout;
    row->setContentsMargins( 12*s, 0, 12*s, 0 );
    row->addWidget( button );
    layout->addLayout( row );

    QTimer* timer = new QTimer( this );
    connect( timer, &QTimer::timeout, this, [this](){ refrescar(); } );
    timer->start( 150 );
    ThemeManager::self()->onThemeChange( this, [this](){ m_texto = ""; refrescar(); } );
}

void PanelElegido::refrescar()
{
    if( !isVisible() || !Circuit::self() || Circuit::self()->deleting() ) return;

    Component* comp = nullptr;
    for( QGraphicsItem* item : Circuit::self()->selectedItems() )
        if( ( comp = dynamic_cast<Component*>( item ) ) ) break;

    QString text = texto( comp );
    if( text == m_texto ) return;
    m_texto = text;
    m_label->setText( text );
}

void PanelElegido::limpiar() { if( m_tabla ) m_tabla->close(); }

void PanelElegido::mostrarTabla()
{
    if( !m_tabla ) m_tabla = new VentanaTabla( MainWindow::self() );
    m_tabla->calcular();
}

static QString ficha( const QList<QPair<QString, QString>>& data ) // Box with name: value
{
    ThemeManager* tm = ThemeManager::self();
    if( data.isEmpty() ) return "";
    QString html = "<table width='100%' cellspacing='0' cellpadding='6' bgcolor='"+tm->tono( Tono::Ficha ).name()+"'>";
    for( const auto& line : data )
        html += "<tr><td style='color:"+tm->tono( Tono::Suave ).name()+"'>"+line.first.toHtmlEscaped()
               +"</td><td><b>"+line.second.toHtmlEscaped()+"</b></td></tr>";
    return html+"</table>";
}

static QString tabla( const TablaComp& table )
{
    ThemeManager* tm = ThemeManager::self();
    auto c = [tm]( Tono t ){ return tm->tono( t ).name(); };
    const double s = MainWindow::self()->fontScale();
    QString html = QString("<p style='font-size:%1px; margin-top:12px; margin-bottom:4px'><b>Tabla de verdad</b></p>").arg( qRound( 15*s ) );
    if( table.vacia() ) return html+"<p>"+table.nota+"</p>";

    html += "<table width='100%' cellspacing='0' cellpadding='5'><tr>";
    for( const QString& name : table.columnas ) html += "<td style='color:"+c( Tono::Suave )+"'>"+name+"</td>";
    html += "<td style='color:"+c( Tono::Suave )+"'>"+QString( table.conAccion ? "Q</td><td>" : "Salida" )+"</td></tr>";

    for( int i=0; i<table.filas.size(); ++i )
    {
        const TablaComp::Fila& line = table.filas.at( i );
        bool present = i == table.actual;
        QString open = present ? "<td style='color:"+c( Tono::AltoTexto )+"'><b>" : "<td>";
        QString close = present ? "</b></td>" : "</td>";
        html += present ? "<tr bgcolor='"+c( Tono::AltoFicha )+"'>" : "<tr>";
        for( int value : line.entradas ) html += open+QString::number( value )+close;

        QString q = QString::number( line.q );
        if( line.q == TablaComp::Mantiene  ) q = "Q";
        if( line.q == TablaComp::Invierte  ) q = "<span style='text-decoration:overline'>Q</span>";
        if( line.q == TablaComp::Prohibido ) q = "–";
        html += open+q+close;
        if( table.conAccion ) html += open+line.texto+close;
        html += "</tr>";
    }
    html += "</table>";
    if( !table.nota.isEmpty() ) html += "<p style='color:"+c( Tono::Suave )+"; margin-top:8px'>"+table.nota+"</p>";
    return html;
}

QString PanelElegido::texto( Component* comp )
{
    ThemeManager* tm = ThemeManager::self();
    const double s = MainWindow::self()->fontScale();
    const QString soft = tm->tono( Tono::Suave ).name();
    QString html = QString("<div style='font-size:%1px; color:%2'>").arg( qRound( 13*s ) ).arg( tm->tono( Tono::Texto ).name() );

    if( !comp )
        return html+"<p style='color:"+soft+"'>Componente elegido</p>"
                    "<p>Hacé clic en una compuerta, un flip-flop o cualquier otro componente para ver su estado y su tabla de verdad.</p></div>";

    const QString name = Senales::nombre( comp );
    const QString type = Senales::tipo( comp );
    html += "<p style='color:"+soft+"; margin-bottom:0'>Componente elegido</p>";
    html += QString("<p style='font-size:%1px; margin-top:2px; margin-bottom:2px'><b>%2</b></p>").arg( qRound( 20*s ) ).arg( name.toHtmlEscaped() );
    html += "<p style='margin-top:0; margin-bottom:0'>"+type.toHtmlEscaped()+"</p><p style='margin:0; font-size:6px'>&nbsp;</p>";

    const bool running = Simulator::self()->isRunning();
    auto value = [running]( bool on ){ return QString( !running ? "sin simular" : on ? "1" : "0" ); };
    QList<QPair<QString, QString>> data;

    if( FlipFlopBase* flip = dynamic_cast<FlipFlopBase*>( comp ) )
    {
        IoPin* clock = flip->pinReloj();
        data << qMakePair( QString("Reloj"), !clock ? QString("No tiene") : value( Senales::nivel( clock ) ) );
        for( Pin* pin : comp->getPins() )
            if( pin->pinId().endsWith("-out0") )
                data << qMakePair( QString("Estado"), running ? "Q = "+value( Senales::nivel( pin ) ) : value( false ) );
    }
    else if( dynamic_cast<Gate*>( comp ) )
    {
        for( Pin* pin : comp->getPins() )
            if( pin->pinId().endsWith("-out") ) data << qMakePair( QString("Salida"), value( Senales::nivel( pin ) ) );
    }
    else if( ClockBase* clock = dynamic_cast<ClockBase*>( comp ) )
    {
        double freq = clock->freq();
        data << qMakePair( QString("Frecuencia"), freq >= 1e6 ? QString::number( freq/1e6 )+" MHz"
                                                : freq >= 1e3 ? QString::number( freq/1e3 )+" kHz"
                                                              : QString::number( freq )+" Hz" );
        data << qMakePair( QString("Ahora"), !clock->running() ? QString("apagado") : value( Senales::nivel( comp->getPins().at( 0 ) ) ) );
    }
    else if( FixedVolt* source = dynamic_cast<FixedVolt*>( comp ) )
        data << qMakePair( QString("Entrega"), QString( source->out() ? "1" : "0" ) );
    else if( SwitchBase* button = dynamic_cast<SwitchBase*>( comp ) )
        data << qMakePair( QString("Contacto"), QString( button->apretado() != button->nClose() ? "cerrado" : "abierto" ) );
    else if( eLed* led = dynamic_cast<eLed*>( comp ) )
        data << qMakePair( QString("Estado"), !running ? QString("sin simular") : led->conduce() ? QString("prendida") : QString("apagada") );
    else{
        for( Pin* pin : comp->getPins() )       // Others: level of each named pin
        {
            if( !pin || !pin->conPin() || data.size() >= 12 ) continue;
            QString label = Senales::nombrePin( pin );
            if( !label.isEmpty() ) data << qMakePair( label, value( Senales::nivel( pin ) ) );
        }
    }
    html += ficha( data );

    if( dynamic_cast<FlipFlopBase*>( comp ) || dynamic_cast<Gate*>( comp ) ) html += tabla( Tablas::de( comp ) );
    return html+"</div>";
}
