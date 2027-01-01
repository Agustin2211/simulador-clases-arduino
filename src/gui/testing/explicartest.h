/***************************************************************************
 *   Classroom tools: automatic test                                       *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <QString>

// simulador -explicar file.sim2 steps
// Writes one JSON object per line: table of the circuit, state after each step, and history of each signal

class ExplicarTest
{
    public:
        static void correr( QString file, int steps );

    private:
        static void esperar( int step, int steps );
        static void estado( int step );
        static void historia();
};
