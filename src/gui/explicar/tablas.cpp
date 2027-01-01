/***************************************************************************
 *   Classroom tools: truth tables                                         *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <functional>
#include <random>

#include <QHash>
#include <QSet>

#include "tablas.h"
#include "senales.h"
#include "circuit.h"
#include "circuitwidget.h"
#include "component.h"
#include "fixedvolt.h"
#include "flipflopbase.h"
#include "gate.h"
#include "iopin.h"
#include "simulator.h"
#include "switch_base.h"

static const int MaxEntradas = 6;
static const int MaxSalidas  = 8;

static TablaComp deCompuerta( Gate* gate )
{
    TablaComp table;
    int inputs = gate->numInps();
    if( inputs > 4 )
    {
        table.nota = "Tiene "+QString::number( inputs )+" entradas: la tabla sería de "
                     +QString::number( 1<<inputs )+" filas.";
        return table;
    }
    std::vector<Pin*> pins;
    for( Pin* pin : gate->getPins() ) if( pin->pinId().contains("-in") ) pins.push_back( pin );

    table.actual = 0;
    for( int i=0; i<inputs; ++i )
    {
        table.columnas << QString( QChar('A'+i) );
        table.actual = table.actual*2 + ( Senales::nivel( pins.at( i ) ) ? 1 : 0 );
    }
    for( int row=0; row< 1<<inputs; ++row )
    {
        TablaComp::Fila line;
        uint levels = 0;
        for( int i=0; i<inputs; ++i )       // A is the most significant one
        {
            int value = row>>(inputs-1-i) & 1;
            line.entradas << value;
            levels |= value<<i;
        }
        line.q = gate->salidaPara( levels );
        table.filas << line;
    }
    return table;
}

static TablaComp deFlipFlop( FlipFlopBase* flip )
{
    TablaComp table;
    table.conAccion = true;
    const QString type = flip->itemType().mid( 8 );

    QVector<IoPin*> pins;
    if( type == "RS" ) pins << flip->pinS() << flip->pinR();
    else for( int i=0; flip->pinDato( i ); ++i ) pins << flip->pinDato( i );

    table.actual = 0;
    for( IoPin* pin : pins )
    {
        table.columnas << Senales::nombrePin( pin );
        table.actual = table.actual*2 + ( Senales::nivel( pin ) ? 1 : 0 );
    }
    for( int row=0; row< 1<<pins.size(); ++row )
    {
        TablaComp::Fila line;
        for( int i=0; i<pins.size(); ++i ) line.entradas << ( row>>(pins.size()-1-i) & 1 );
        auto active = [&]( int i ){ return bool( line.entradas.at( i ) ) != pins.at( i )->inverted(); };

        bool first = active( 0 );
        if     ( type == "D" ) line.q = first ? 1 : 0;
        else if( type == "T" ) line.q = first ? TablaComp::Invierte : TablaComp::Mantiene;
        else{
            bool second = active( 1 );
            line.q = first ? ( second ? ( type == "RS" ? TablaComp::Prohibido : TablaComp::Invierte ) : 1 )
                           : ( second ? 0 : TablaComp::Mantiene );
        }
        switch( line.q )
        {
            case TablaComp::Mantiene:  line.texto = "Mantiene";  break;
            case TablaComp::Invierte:  line.texto = "Invierte";  break;
            case TablaComp::Prohibido: line.texto = "Prohibido"; break;
            default:                   line.texto = line.q ? "Enciende" : "Apaga";
        }
        table.filas << line;
    }

    IoPin* clock = flip->pinReloj();
    if( !clock ) table.nota = "Sin reloj: cambia apenas cambian las entradas.";
    else if( flip->trigger() == InEnable )
        table.nota = QString("Obedece mientras el permiso está en %1.").arg( clock->inverted() ? 0 : 1 );
    else
        table.nota = QString("Cambia solo cuando el reloj %1. La fila marcada es lo que va a hacer en ese momento.")
                     .arg( clock->inverted() ? "baja (1 a 0)" : "sube (0 a 1)" );

    if( type != "RS" && flip->pinS() )
    {
        IoPin* set = flip->pinS();
        IoPin* rst = flip->pinR();
        table.nota += QString(" S=%1 lo enciende y R=%2 lo apaga sin esperar al reloj.")
                      .arg( set->inverted() ? 0 : 1 ).arg( rst->inverted() ? 0 : 1 );
        if( Simulator::self()->isRunning()
            && ( Senales::nivel( set ) != set->inverted() || Senales::nivel( rst ) != rst->inverted() ) )
        {
            table.actual = -1;              // Data inputs are ignored
            table.nota += " Ahora mandan S o R.";
        }
    }
    return table;
}

TablaComp Tablas::de( Component* comp )
{
    TablaComp table;
    if     ( Gate* gate = dynamic_cast<Gate*>( comp ) )                 table = deCompuerta( gate );
    else if( FlipFlopBase* flip = dynamic_cast<FlipFlopBase*>( comp ) ) table = deFlipFlop( flip );

    if( !Simulator::self()->isRunning() ) table.actual = -1;
    return table;
}

//---- Whole circuit ----------------------------------------------------------

static bool tieneMemoria( Component* comp )
{
    const QString type = comp->itemType();
    for( QString name : { "FlipFlop", "Latch", "Counter", "Shift", "Memory", "Ram" } )
        if( type.contains( name, Qt::CaseInsensitive ) ) return true;
    return false;
}

static bool hayRealimentacion() // Output of a gate going back to its inputs. Needs nodes of a running simulation
{
    QHash<eNode*, QSet<eNode*>> next;
    for( Component* comp : *Circuit::self()->compList() )
    {
        if( !dynamic_cast<Gate*>( comp ) ) continue;
        eNode* out = nullptr;
        for( Pin* pin : comp->getPins() ) if( pin->pinId().endsWith("-out") ) out = pin->getEnode();
        if( !out ) continue;
        for( Pin* pin : comp->getPins() )
            if( pin->getEnode() && pin->getEnode() != out ) next[pin->getEnode()].insert( out );
            else if( pin->getEnode() && !pin->pinId().endsWith("-out") ) return true;
    }
    QHash<eNode*, int> state;       // 1: visiting, 2: done
    std::function<bool(eNode*)> loop = [&]( eNode* node ){
        if( state.value( node ) ) return state.value( node ) == 1;
        state[node] = 1;
        for( eNode* other : next.value( node ) ) if( loop( other ) ) return true;
        state[node] = 2;
        return false;
    };
    for( eNode* node : next.keys() ) if( loop( node ) ) return true;
    return false;
}

TablaCircuito Tablas::delCircuito()
{
    TablaCircuito table;
    const QString memory = "Este circuito tiene memoria%1: la salida depende también de lo que pasó antes, "
                           "no solo de las entradas. Por eso no tiene una tabla única.\n\n"
                           "Usá el diagrama de tiempos y el botón Paso a paso.";

    for( Component* comp : *Circuit::self()->compList() )
    {
        if( tieneMemoria( comp ) ) table.motivo = memory.arg( " ("+Senales::nombre( comp )+")" );
        else if( comp->itemType() == "MCU" || comp->itemType() == "Subcircuit" )
            table.motivo = "Este circuito tiene un microcontrolador o un chip armado: lo que hace depende de su programa, "
                           "no solo de las entradas.";
        if( !table.motivo.isEmpty() ) return table;
    }
    QList<Senal> inputs  = Senales::entradas();
    QList<Senal> outputs = Senales::salidas();

    if( inputs.isEmpty() ) table.motivo = "Faltan entradas. Conectá al menos una Llave, un Pulsador o un Reloj.";
    else if( outputs.isEmpty() ) table.motivo = "Faltan salidas. Conectá al menos una Luz o una compuerta.";
    else if( inputs.size() > MaxEntradas )
        table.motivo = QString("Tiene %1 entradas: la tabla sería de %2 filas. El máximo es %3 entradas.")
                       .arg( inputs.size() ).arg( qulonglong( 1 ) << qMin( inputs.size(), 60 ) ).arg( MaxEntradas );
    else if( outputs.size() > MaxSalidas )
        table.motivo = QString("Tiene %1 salidas. El máximo es %2.").arg( outputs.size() ).arg( MaxSalidas );
    if( !table.motivo.isEmpty() ) return table;

    Simulator* sim = Simulator::self();
    const bool running = sim->isRunning();
    const bool paused  = sim->isPaused();
    if( running )
    {
        sim->waitThread();
        if( hayRealimentacion() ) { table.motivo = memory.arg(""); return table; } // Without stopping it
        CircuitWidget::self()->powerCircOff();
    }

    const int n = inputs.size();
    sim->startManual();
    for( const Senal& input : inputs )
        if( input.clase == Senal::Reloj )   // Moved by hand, like the others
            sim->cancelEvents( dynamic_cast<eElement*>( Circuit::self()->getCompById( input.uid ) ) );

    auto apply = [&]( int row ){
        for( int i=0; i<n; ++i )
        {
            bool value = row>>(n-1-i) & 1;
            if( inputs.at( i ).llave ) inputs.at( i ).llave->forzar( value );
            else static_cast<IoPin*>( inputs.at( i ).pin )->setOutState( value );
        }
        sim->runManual( 20e6 );             // 20 us: thousands of gates
    };
    auto read = [&](){
        QVector<int> values;
        for( const Senal& output : outputs ) values << ( output.nivel() ? 1 : 0 );
        return values;
    };

    bool stable = true, depends = false;
    for( int row=0; row< 1<<n && stable; ++row )
    {
        apply( row );
        table.filas << read();
        for( int i=0; i<4 && stable; ++i )
        {
            sim->runManual( 1300007+i*777013 );
            stable = read() == table.filas.last();
        }
    }
    if( stable )                            // Same inputs after another past: must give the same
    {
        std::mt19937 random( 1 );
        for( int i=0; i < 200+(16<<n) && !depends; ++i )
        {
            int row = random() & ( (1<<n)-1 );
            apply( row );
            depends = read() != table.filas.at( row );
        }
    }
    for( const Senal& input : inputs )      // Leave everything as the user had it
    {
        if( input.llave ) input.llave->forzar( input.llave->apretado() );
        else{
            FixedVolt* source = dynamic_cast<FixedVolt*>( Circuit::self()->getCompById( input.uid ) );
            static_cast<IoPin*>( input.pin )->setOutState( source && input.clase != Senal::Reloj && source->out() );
        }
    }
    sim->stopSim();
    if( running ) CircuitWidget::self()->powerCircOn();
    if( paused )  CircuitWidget::self()->pauseCirc();

    if     ( !stable ) table.motivo = "Las salidas de este circuito no se quedan quietas: cambian solas aunque no toques nada.";
    else if( depends ) table.motivo = memory.arg("");
    if( !table.motivo.isEmpty() ) { table.filas.clear(); return table; }

    for( const Senal& input  : inputs  ) { table.entradas << input.nombre; table.uids << input.uid; }
    for( const Senal& output : outputs ) table.salidas << output.nombre;
    return table;
}
