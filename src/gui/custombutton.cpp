/***************************************************************************
 *   Copyright (C) 2023 by Santiago González                               *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include "custombutton.h"
#include "mainwindow.h"
#include "thememanager.h"

#include <QPainter>
#include <QColor>

CustomButton::CustomButton( QWidget* parent )
            : QToolButton( parent )
{
    m_round = false;

    QFont f = this->font();
    f.setFamily( MainWindow::self()->defaultFontName() );
    f.setPixelSize(11);
    setFont( f );

    setCursor( Qt::PointingHandCursor );
    setAttribute( Qt::WA_TranslucentBackground );
}

void CustomButton::paintEvent( QPaintEvent* )
{
    QPainter painter(this);
    painter.setRenderHint( QPainter::Antialiasing ); // Smooth out the circle
    QPen pen = painter.pen();

    if( m_round )                       // SMD tact switch cap: round black button
    {
        bool down = this->isDown() || isChecked();
        double w = width();
        double h = height();
        double d = qMin( w, h )-1;
        double off = down ? 0.7 : 0.25;
        QRectF rect( (w-d)/2+off, (h-d)/2+off, d-off*2, d-off*2 );

        QRadialGradient grad( rect.center()-QPointF( d/5, d/5 ), d*0.7 );
        if( down ){
            grad.setColorAt( 0, QColor( 45, 45, 45 ) );
            grad.setColorAt( 1, QColor( 10, 10, 10 ) );
        }else{
            grad.setColorAt( 0, QColor( 80, 80, 80 ) );
            grad.setColorAt( 1, QColor( 25, 25, 25 ) );
        }
        painter.setPen( QPen( QColor( 0, 0, 0 ), 0.8 ) );
        painter.setBrush( grad );
        painter.drawEllipse( rect );

        pen.setColor( QColor( 200, 200, 200 ) );
        painter.setPen( pen );
        painter.drawText( rect, Qt::AlignCenter, text() );
        return;
    }

    ThemeManager* tm = ThemeManager::self();
    bool down = isDown() || isChecked();
    QRectF rect( 0.6, 0.6, width()-1.2, height()-1.2 );
    painter.setPen( Qt::NoPen );

    if( m_llave )
    {
        double d = rect.height();
        painter.setBrush( tm->tono( down ? Tono::Azul : Tono::Cable ) );
        painter.drawRoundedRect( rect, d/2, d/2 );
        painter.setBrush( Qt::white );
        double x = down ? rect.right()-d : rect.left();
        painter.drawEllipse( QRectF( x, rect.top(), d, d ).adjusted( 1.8, 1.8,-1.8,-1.8 ) );
        return;
    }
    if( width() > height()*1.4 || !text().isEmpty() ) // Buttons with text
    {
        painter.setBrush( tm->tono( down ? Tono::Azul : Tono::Ficha ) );
        painter.setPen( QPen( tm->tono( down ? Tono::Azul : Tono::Cable ), 0.8 ) );
        painter.drawRoundedRect( rect, 3, 3 );
        painter.setPen( down ? QColor( Qt::white ) : tm->tono( Tono::Texto ) );
        painter.drawText( rect, Qt::AlignCenter, text() );
        return;
    }
    painter.setBrush( tm->tono( Tono::Cable ) );      // Push button: cap that goes down when pressed
    painter.drawRoundedRect( rect, 3.5, 3.5 );
    QRectF cap = rect.adjusted( 1.8, 1.8,-1.8,-1.8 );
    if( !down )
    {
        painter.setBrush( tm->tono( Tono::Azul ).darker( 150 ) );
        painter.drawEllipse( cap );
        cap.translate( 0,-1 );
    }
    painter.setBrush( down ? tm->tono( Tono::Azul ).lighter( 125 ) : tm->tono( Tono::Azul ) );
    painter.drawEllipse( cap );
}
