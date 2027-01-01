/***************************************************************************
 *   Classroom tools: signals of the circuit with readable names           *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <QList>
#include <QString>

class Component;
class Pin;
class eLed;
class SwitchBase;

struct Senal
{
    enum Clase { Entrada, Reloj, Salida };

    Clase   clase = Entrada;
    QString uid;                    // Component
    QString nombre;

    Pin*        pin   = nullptr;    // Valid while the circuit is not edited
    eLed*       led   = nullptr;
    SwitchBase* llave = nullptr;

    bool nivel() const;             // Doesn't modify anything in the simulation
};

namespace Senales
{
    QString tipo( Component* comp );        // "Compuerta NAND", "Flip-flop JK"...
    QString nombre( Component* comp );      // User label, or short type and number: "NAND 2"
    QString nombrePin( Pin* pin );          // "J", "Q", "Reloj"...
    bool nivel( Pin* pin );

    QList<Senal> entradas();                // Top to bottom
    QList<Senal> salidas();                 // Lights and displays, or flip-flops and gates if there are none
}
