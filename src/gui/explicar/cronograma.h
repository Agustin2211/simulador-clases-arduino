/***************************************************************************
 *   Classroom tools: timing diagram, always at the bottom                 *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <QPointer>
#include <QWidget>

#include "registro.h"

class Circuit;
class QToolButton;

class Cronograma : public QWidget
{
    public:
        Cronograma( QWidget* parent );

        QSize sizeHint() const override;
        void limpiar() { m_registro.borrar(); update(); }   // Another circuit

    protected:
        void paintEvent( QPaintEvent* ) override;
        void resizeEvent( QResizeEvent* ) override;
        void wheelEvent( QWheelEvent* event ) override;
        void mousePressEvent( QMouseEvent* event ) override;
        void mouseMoveEvent( QMouseEvent* event ) override;

    private:
        void zoom( double factor );
        void avisado();
        int  filaEn( QPoint pos );

        Registro m_registro;

        double m_ventana = 10e12;           // Visible time (ps)
        bool   m_manual  = false;           // Chosen by user
        QPointer<Circuit> m_circuito;
        uint64_t m_ultimo = 0;
        int    m_salto = 0;

        int    m_alto = 20;                 // Of each row
        int    m_visibles = 0;

        QToolButton* m_menos;
        QToolButton* m_mas;
};
