/***************************************************************************
 *   Copyright (C) 2010 by Santiago González                               *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include "logiccomponent.h"

#include "iopin.h"

class Gate : public LogicComponent
{
    public:
        Gate( QString type, QString id, int inputs );
        ~Gate();

        QList<ComProperty*> outputProps();

        bool propNotFound( QString prop, QString val ) override;

        void stamp() override;
        void voltChanged() override;
        void runEvent() override { IoComponent::runOutputs(); }

        bool initHigh() { return m_initState; }
        void setInitHigh( bool s) { m_initState = s; }

        void setNumInputs( int pins );

        bool salidaPara( uint inputs ); // Output level for these input levels (bit 0 = first input)

        QPainterPath shape() const override;

        void paint( QPainter* p, const QStyleOptionGraphicsItem* o, QWidget* w ) override;

    protected:
        virtual bool calcOutput( int inputs );
        virtual void updatePath(){;}

        bool m_initState;

        int m_minInputs;

        virtual QString nombre() { return ""; }                  // Text over the gate
        virtual QRectF zonaNombre() { return QRectF(-10,-5, 16, 10 ); }
        void pintarCuerpo( QPainter* p );
        bool salidaInvertida() { return m_outPin[0]->inverted(); }

        QPainterPath m_path;
};
