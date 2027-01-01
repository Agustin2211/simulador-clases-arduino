/***************************************************************************
 *   Copyright (C) 2012 by Santiago González                               *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include "mech_contact.h"

class CustomButton;
class QGraphicsProxyWidget;

class SwitchBase : public MechContact
{
    public:
        SwitchBase( QString type, QString id );
        ~SwitchBase();

        virtual void updateStep() override;

        virtual void setAngle( double angle ) override;
        virtual void rotateAngle( double a ) override;
        void rotateText( double angle );

        virtual void setHidden( bool hid, bool hidArea=false, bool hidLabel=false ) override;

        QString key() { return m_key; }
        void setKey( QString key );
        
        CustomButton* button() { return m_button; }

        bool apretado();                 // State seen by the user
        void forzar( bool pressed );     // Act on the circuit without touching the button

        virtual void onbuttonclicked();
        virtual void keyEvent( QString key, bool pressed ){;}

    protected:
        //virtual void setflip() override;

        QString m_key;
        
        CustomButton* m_button;
        QGraphicsProxyWidget* m_proxy;

        QMetaObject::Connection m_keyEventConn;
};
