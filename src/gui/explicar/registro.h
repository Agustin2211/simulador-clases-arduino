/***************************************************************************
 *   Classroom tools: history of the signals                               *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <functional>

#include <QVector>

#include "e-element.h"
#include "updatable.h"
#include "senales.h"

// Listens to the signals shown in the timing diagram. It only reads: never schedules events nor changes the circuit.
// voltChanged() runs in the simulation thread and the rest in the main one, with the simulation stopped.

class Registro : public eElement, public Updatable
{
    public:
        Registro();
        ~Registro();

 static Registro* self() { return m_pSelf; }

        enum { Bajo=0, Alto, Denso };           // Denso: changes too fast to keep each one

        struct Marca { uint64_t t; char valor; };
        struct Canal
        {
            Senal  senal;
            QVector<Marca> historia;            // Main thread

            QVector<Marca> nuevas;              // Simulation thread
            char     ultimo = -1;
            bool     perdidas = false;
            uint64_t desde = 0;
        };

        void enganchar();                       // At start of each simulation
        void borrar();

        void stamp() override;
        void voltChanged() override;
        void updateStep() override;

        const QList<Canal>& canales() { return m_canales; }
        uint64_t ahora() { return m_ahora; }
        uint64_t ventana() { return m_ventana; } // Time worth showing for the clocks in the circuit

        void setAviso( std::function<void()> f ) { m_aviso = f; }

    private:
        void muestrear();

        QList<Canal> m_canales;
        uint64_t m_ahora = 0;
        uint64_t m_ventana = 0;
        bool     m_activo = false;

        std::function<void()> m_aviso;

 static Registro* m_pSelf;
};
