/***************************************************************************
 *   Classroom tools: signals of the circuit with readable names           *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <algorithm>

#include <QRegularExpression>

#include "senales.h"
#include "circuit.h"
#include "component.h"
#include "e-led.h"
#include "flipflopbase.h"
#include "gate.h"
#include "iopin.h"
#include "switch_base.h"

static QString corto( Component* comp ) // Short name of the type
{
    const QString type = comp->itemType();
    if( Gate* gate = dynamic_cast<Gate*>( comp ) )
    {
        Pin* out = nullptr;
        for( Pin* pin : comp->getPins() ) if( pin->pinId().endsWith("-out") ) out = pin;
        bool inv = out && out->inverted();

        if( type == "And Gate" ) return inv ? "NAND" : "AND";
        if( type == "Or Gate"  ) return inv ? "NOR"  : "OR";
        if( type == "Xor Gate" ) return inv ? "XNOR" : "XOR";
        if( type == "Buffer"   ) return gate->salidaPara( 1 ) ? "Buffer" : "NOT";
    }
    if( type.startsWith("FlipFlop") ) return type.mid( 8 );

    static const QMap<QString, QString> names = {
        { "Fixed Voltage", "Llave" }, { "Switch", "Interruptor" }, { "Push", "Pulsador" }, { "Clock", "Reloj" },
        { "7 Seg BCD", "Display" }, { "Seven Segment", "Display" }, { "AudioOut", "Parlante" }, { "Resistor", "Resistencia" },
        { "Rail", "+5 V" }, { "Ground", "Tierra" }, { "Probe", "Punta de prueba" }, { "LatchD", "Latch D" },
        { "MCU", "Micro" } };

    if( type == "Led" ) return comp->getPropStr("Grounded") == "true" ? "Luz" : "LED";
    return names.value( type, type );
}

QString Senales::tipo( Component* comp )
{
    QString name = corto( comp );
    const QString type = comp->itemType();
    if( type.startsWith("FlipFlop") ) return "Flip-flop "+name;
    if( dynamic_cast<Gate*>( comp ) ) return name == "Buffer" ? name : "Compuerta "+name;
    if( type == "MCU" ) return "Microcontrolador";
    return name;
}

static bool antes( Component* a, Component* b ) // Reading order
{
    QPointF pa = a->scenePos(), pb = b->scenePos();
    return pa.y() != pb.y() ? pa.y() < pb.y() : pa.x() < pb.x();
}

QString Senales::nombre( Component* comp )
{
    static const QRegularExpression automatic("^.+-\\d+$");  // Id given by the program
    QString label = comp->idLabel().trimmed();
    if( !label.isEmpty() && !( automatic.match( label ).hasMatch() && label.startsWith( comp->itemType() ) ) )
        return label;

    QString name = corto( comp );
    int total = 0, number = 1;
    for( Component* other : *Circuit::self()->compList() )
    {
        if( corto( other ) != name ) continue;
        total++;
        if( other != comp && antes( other, comp ) ) number++;
    }
    return total > 1 ? name+" "+QString::number( number ) : name;
}

QString Senales::nombrePin( Pin* pin )
{
    QString label = pin->getLabelText().trimmed();
    if( label == ">" ) return "Reloj";
    if( label == "IE") return "Permiso";
    if( !label.isEmpty() ) return label;
    if( pin->pinId().endsWith("-out") ) return "Salida";

    static const QRegularExpression input("-in(\\d+)$");
    QRegularExpressionMatch match = input.match( pin->pinId() );
    if( match.hasMatch() ) return QString( QChar('A'+match.captured( 1 ).toInt()%26 ) );
    return "";
}

bool Senales::nivel( Pin* pin ) { return pin && pin->getVoltage() > 2.5; }

bool Senal::nivel() const
{
    if( led )   return led->conduce();
    if( llave ) return llave->apretado();
    return Senales::nivel( pin );
}

static QList<Component*> ordenados()
{
    QList<Component*> list = *Circuit::self()->compList();
    std::stable_sort( list.begin(), list.end(), antes );
    return list;
}

static bool conectado( Component* comp )
{
    for( Pin* pin : comp->getPins() ) if( pin && pin->conPin() ) return true;
    return false;
}

QList<Senal> Senales::entradas()
{
    QList<Senal> list;
    for( Component* comp : ordenados() )
    {
        Senal signal;
        const QString type = comp->itemType();
        if( type == "Fixed Voltage" || type == "Clock" ) signal.pin = comp->getPins().at( 0 );
        else if( type == "Push" || type == "Switch" )    signal.llave = dynamic_cast<SwitchBase*>( comp );
        if( ( !signal.pin && !signal.llave ) || !conectado( comp ) ) continue;

        signal.clase  = type == "Clock" ? Senal::Reloj : Senal::Entrada;
        signal.uid    = comp->getUid();
        signal.nombre = nombre( comp );
        list.append( signal );
    }
    return list;
}

QList<Senal> Senales::salidas()
{
    QList<Senal> lights, memories, gates;
    for( Component* comp : ordenados() )
    {
        if( !conectado( comp ) ) continue;
        const QString type = comp->itemType();
        Senal signal;
        signal.clase  = Senal::Salida;
        signal.uid    = comp->getUid();
        signal.nombre = nombre( comp );

        if( type == "Led" )
        {
            signal.led = dynamic_cast<eLed*>( comp );
            lights.append( signal );
        }
        else if( type == "Probe" )
        {
            signal.pin = comp->getPins().at( 0 );
            lights.append( signal );
        }
        else if( type == "7 Seg BCD" )
        {
            std::vector<Pin*> pins = comp->getPins();
            QString name = signal.nombre;
            for( int i=3; i>=0; --i )       // Binary weight of each input
            {
                signal.pin = pins.at( i );
                signal.nombre = name+" ("+QString::number( 1<<i )+")";
                lights.append( signal );
            }
        }
        else if( dynamic_cast<FlipFlopBase*>( comp ) )
        {
            for( Pin* pin : comp->getPins() ) if( pin->pinId().endsWith("-out0") ) signal.pin = pin;
            signal.nombre = nombre( comp )+": Q";
            if( signal.pin ) memories.append( signal );
        }
        else if( dynamic_cast<Gate*>( comp ) )
        {
            for( Pin* pin : comp->getPins() ) if( pin->pinId().endsWith("-out") ) signal.pin = pin;
            if( signal.pin ) gates.append( signal );
        }
    }
    return !lights.isEmpty() ? lights : !memories.isEmpty() ? memories : gates;
}
