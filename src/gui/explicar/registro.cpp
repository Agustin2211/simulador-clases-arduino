/***************************************************************************
 *   Classroom tools: history of the signals                               *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include "registro.h"
#include "circuit.h"
#include "clock-base.h"
#include "e-led.h"
#include "pin.h"
#include "simulator.h"

Registro* Registro::m_pSelf = nullptr;

static const int MaxCanales  = 14;
static const int MaxNuevas   = 400;    // Changes kept in each frame, per signal
static const int MaxHistoria = 20000;

Registro::Registro() : eElement( "Registro" ) { m_pSelf = this; }
Registro::~Registro() { m_pSelf = nullptr; }

void Registro::enganchar()
{
    Simulator::self()->addToElementList( this ); // There is a new Simulator for each circuit
    Simulator::self()->addToUpdateList( this );

    m_canales.clear();
    m_ahora  = 0;
    m_activo = true;

    QList<Senal> inputs  = Senales::entradas();
    QList<Senal> outputs = Senales::salidas();
    while( inputs.size()+outputs.size() > MaxCanales ) // Keep a bit of each
        ( inputs.size() > outputs.size() ? inputs : outputs ).removeLast();

    for( const Senal& signal : inputs+outputs )
    {
        Canal channel;
        channel.senal = signal;
        channel.nuevas.reserve( MaxNuevas );
        m_canales.append( channel );
    }

    double fastest = 0;
    for( Component* comp : *Circuit::self()->compList() )
        if( ClockBase* clock = dynamic_cast<ClockBase*>( comp ) )
            if( clock->running() ) fastest = qMax( fastest, clock->freq() );
    m_ventana = fastest > 0 ? qBound( 1e6, 10e12/fastest, 20e12 ) : 10e12;
}

void Registro::borrar()
{
    m_canales.clear();
    m_ahora = 0;
    if( m_aviso ) m_aviso();
}

void Registro::stamp()
{
    if( Simulator::self()->isManual() ) return; // Truth table: keep last diagram

    for( const Canal& channel : m_canales )
    {
        if( channel.senal.pin ) channel.senal.pin->changeCallBack( this );
        if( channel.senal.led )
            for( int i=0; i<2; ++i )
                if( ePin* pin = channel.senal.led->getEpin( i ) ) pin->changeCallBack( this );
    }
}

void Registro::voltChanged() { muestrear(); }

void Registro::muestrear()
{
    const uint64_t now = Simulator::self()->circTime();
    for( Canal& channel : m_canales )
    {
        char value = channel.senal.nivel() ? Alto : Bajo;
        if( value == channel.ultimo ) continue;
        channel.ultimo = value;

        QVector<Marca>& marks = channel.nuevas;
        if( !marks.isEmpty() && marks.last().t == now ) // Still settling: not a real change
        {
            marks.last().valor = value;
            if( marks.size() > 1 && marks.at( marks.size()-2 ).valor == value ) marks.removeLast();
            continue;
        }
        if( marks.size() >= MaxNuevas )                 // Too fast: keep the newest ones
        {
            if( !channel.perdidas ) { channel.perdidas = true; channel.desde = marks.first().t; }
            marks.remove( 0, MaxNuevas/2 );
        }
        marks.append( { now, value } );
    }
}

void Registro::updateStep()
{
    if( !m_activo || Simulator::self()->isManual() ) return;

    const bool running = Simulator::self()->isRunning();
    if( running ){
        muestrear();                                    // Switches have no voltage of their own
        m_ahora = Simulator::self()->circTime();
    }
    else m_activo = false;                              // Just stopped: voltages are not valid anymore

    for( Canal& channel : m_canales )
    {
        QVector<Marca>& marks = channel.historia;
        if( channel.perdidas ) marks.append( { channel.desde, Denso } );
        channel.perdidas = false;
        for( const Marca& mark : channel.nuevas )
        {
            if( !marks.isEmpty() && marks.last().t == mark.t ) marks.last().valor = mark.valor;
            else                                               marks.append( mark );
        }
        channel.nuevas.resize( 0 );                     // Keeps reserved memory
        if( marks.size() > MaxHistoria ) marks.remove( 0, MaxHistoria/4 );
    }
    if( m_aviso ) m_aviso();
}
