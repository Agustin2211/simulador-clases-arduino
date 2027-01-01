/***************************************************************************
 *   Classroom tools: chosen component, at the right                       *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <QPointer>
#include <QWidget>

class Component;
class QLabel;
class VentanaTabla;

class PanelElegido : public QWidget
{
    public:
        PanelElegido( QWidget* parent );

        void limpiar();                     // Another circuit

 static QString texto( Component* comp );   // Rich text

    private:
        void refrescar();
        void mostrarTabla();

        QLabel* m_label;
        QString m_texto;
        QPointer<VentanaTabla> m_tabla;
};
