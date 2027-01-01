/***************************************************************************
 *   Classroom tools: automatic test                                       *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <cstdio>

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>

#include "explicartest.h"
#include "circuit.h"
#include "circuitwidget.h"
#include "panelelegido.h"
#include "registro.h"
#include "senales.h"
#include "simulator.h"
#include "tablas.h"

static void escribir( const QJsonObject& object )
{
    fprintf( stdout, "@%s\n", QJsonDocument( object ).toJson( QJsonDocument::Compact ).constData() );
    fflush( stdout );
}

void ExplicarTest::correr( QString file, int steps )
{
    CircuitWidget::self()->loadCirc( file );
    const QString before = Circuit::self()->circuitToString();

    TablaCircuito table = Tablas::delCircuito();
    QJsonArray rows;
    for( const QVector<int>& row : table.filas )
    {
        QString text;
        for( int value : row ) text += QString::number( value );
        rows.append( text );
    }
    escribir( { { "tabla", rows }, { "entradas", QJsonArray::fromStringList( table.entradas ) }
              , { "salidas", QJsonArray::fromStringList( table.salidas ) }, { "motivo", table.motivo }
              , { "intacto", before == Circuit::self()->circuitToString() } } );

    if( steps > 0 ) CircuitWidget::self()->paso();
    esperar( 1, steps );
}

void ExplicarTest::esperar( int step, int steps )
{
    if( step > steps )
    {
        historia();
        Circuit::self()->clearCircuit();
        QCoreApplication::exit( 0 );
        return;
    }
    if( Simulator::self()->isPaused() && !Simulator::self()->enPaso() )
    {
        estado( step );
        if( step < steps ) CircuitWidget::self()->paso();
        ++step;
    }
    QTimer::singleShot( 5, [=](){ esperar( step, steps ); } );
}

void ExplicarTest::estado( int step )
{
    QJsonObject signalsNow, rows;
    for( const Registro::Canal& channel : Registro::self()->canales() )
        signalsNow[channel.senal.nombre] = channel.senal.nivel() ? 1 : 0;

    for( Component* comp : *Circuit::self()->compList() )
    {
        PanelElegido::texto( comp );                // Must work with any component
        TablaComp table = Tablas::de( comp );
        if( table.actual >= 0 ) rows[Senales::nombre( comp )] = table.filas.at( table.actual ).q;
    }
    escribir( { { "paso", step }, { "t", double( Simulator::self()->circTime() ) }, { "senales", signalsNow }, { "filas", rows } } );
}

void ExplicarTest::historia()
{
    for( const Registro::Canal& channel : Registro::self()->canales() )
    {
        QJsonArray marks;
        for( const Registro::Marca& mark : channel.historia )
            marks.append( QJsonArray( { double( mark.t ), int( mark.valor ) } ) );
        escribir( { { "historia", channel.senal.nombre }, { "marcas", marks } } );
    }
}
