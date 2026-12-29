/***************************************************************************
 *   Copyright (C) 2023 by Santiago González                               *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <QToolButton>

class CustomButton : public QToolButton
{
    Q_OBJECT
    public:
        CustomButton( QWidget* parent=nullptr );

        void setRound( bool r ) { m_round = r; update(); }
        bool isRound() { return m_round; }
        void setLlave( bool l ) { m_llave = l; update(); } // Drawn as a sliding switch

    private:
        virtual void paintEvent( QPaintEvent* ) override;

        bool m_round;
        bool m_llave = false;
};
