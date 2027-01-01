/***************************************************************************
 *   Classroom tools: truth tables                                         *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <QStringList>
#include <QVector>

class Component;

struct TablaComp                            // Table of one gate or flip-flop
{
    enum Accion { Mantiene=-1, Invierte=-2, Prohibido=-3 }; // Or output value: 0, 1

    struct Fila { QVector<int> entradas; int q; QString texto; };

    QStringList columnas;                   // Inputs
    QVector<Fila> filas;
    int     actual = -1;                    // Row for the present inputs
    QString nota;
    bool    conAccion = false;              // Show description of each row

    bool vacia() const { return filas.isEmpty(); }
};

struct TablaCircuito                        // Table of the whole circuit
{
    QStringList entradas, salidas, uids;    // uids: components used as inputs
    QVector<QVector<int>> filas;            // Outputs in each row. First input is the most significant bit
    QString motivo;                         // Why there is no table
};

namespace Tablas
{
    TablaComp de( Component* comp );
    TablaCircuito delCircuito();            // Tries all the combinations in a private simulation
}
