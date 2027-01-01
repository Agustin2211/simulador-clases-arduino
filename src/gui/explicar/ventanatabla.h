/***************************************************************************
 *   Classroom tools: window with the table of the whole circuit           *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <QDialog>

#include "tablas.h"

class QLabel;
class QTableWidget;

class VentanaTabla : public QDialog
{
    public:
        VentanaTabla( QWidget* parent );

        void calcular();

    private:
        void colorear();
        void seguir();                      // Mark the row of the present inputs

        TablaCircuito m_datos;
        int m_actual = -1;

        QLabel* m_mensaje;
        QTableWidget* m_tabla;
};
