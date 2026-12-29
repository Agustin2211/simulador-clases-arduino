/***************************************************************************
 *   Copyright (C) 2012 by Santiago González                               *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <cmath>
#include <QPainter>
#include <QMenu>

#include "led.h"
#include "pin.h"
#include "itemlibrary.h"

#include "stringprop.h"

#define tr(str) simulideTr("Led",str)

Component* Led::construct( QString type, QString id )
{ return new Led( type, id ); }

LibraryItem* Led::libraryItem()
{
    return new LibraryItem(
        tr("Led"),
        "Leds",
        "led.png",
        "Led",
        Led::construct);
}

Led::Led( QString type, QString id )
   : LedBase( type, id )
{
    m_area = QRect(-8, -10, 20, 20 );

    m_isLinker = true;

    m_pin.resize( 2 );
    m_pin[0] = new Pin( 180, QPoint(-16, 0 ), m_id+"-lPin", 0, this);
    m_pin[1] = new Pin(   0, QPoint( 16, 0 ), m_id+"-rPin", 1, this);
    m_pin[0]->setLength( 10 );

    setEpin( 0, m_pin[0] );
    setEpin( 1, m_pin[1] );

    addPropGroup( { "Hidden", {
        new StrProp<Led>("Links", "Links",""
                        , this, &Led::getLinks , &Led::setLinks )
    }, groupHidden} );
}
Led::~Led(){}

void Led::voltChanged()
{
    eLed::voltChanged();
    if( !m_converged ) return;

    emitLinkedValue( m_current );
}

void Led::contextMenuEvent( QGraphicsSceneContextMenuEvent* event )
{
    if( !acceptedMouseButtons() ) { event->ignore(); return; }

    event->accept();
    QMenu* menu = new QMenu();

    if( !parentItem() )
    {
        QAction* linkCompAction = menu->addAction( m_theme->icon(":/subcl.png"),tr("Link to Component") );
        QObject::connect( linkCompAction, &QAction::triggered, [=](){ slotLinkComp(); } );

        menu->addSeparator();
    }
    Component::contextMenu( event, menu );
    menu->deleteLater();
}

void Led::drawBackground( QPainter* p )
{
    p->drawEllipse(-6,-8, 16, 16 );
}

void Led::drawForeground( QPainter* p )
{
    static const QPointF points[3] = {
        QPointF( 8, 0 ),
        QPointF(-3,-6 ),
        QPointF(-3, 6 ) };

    p->drawPolygon( points, 3 );
    p->drawLine( 8,-4, 8, 4 );
    p->drawLine(-6, 0, 10, 0 );
}

QPainterPath Led::shape() const
{
    QPainterPath path;
    path.addRect( marco() );
    return path;
}

void Led::paint( QPainter* p, const QStyleOptionGraphicsItem* o, QWidget* w )
{
    Component::paint( p, o, w );

    static const QRgb colors[] = { 0xFFD23D, 0xFF5A3C, 0x35D07A, 0x3AA0FF, 0xFF9030, 0xC77DDA, 0xF4F8FF }; // As ledColor_t
    QColor  color( colors[m_ledColor] );
    QPointF center( 2, 0 );
    double  level = std::sqrt( qBound( 0.0, m_intensity/255.0, 1.0 ) ); // Dim lights are still seen

    if( level > 0.02 )
    {
        QRadialGradient halo( center, 18 );
        QColor c = color;
        c.setAlphaF( 0.75*level );
        halo.setColorAt( 0.35, c );
        c.setAlphaF( 0.25*level );
        halo.setColorAt( 0.65, c );
        c.setAlpha( 0 );
        halo.setColorAt( 1, c );
        p->setPen( Qt::NoPen );
        p->setBrush( halo );
        p->drawEllipse( center, 18, 18 );
    }
    auto mix = []( QColor a, QColor b, double k ){ return QColor( a.red()  +(b.red()  -a.red()  )*k
                                                                , a.green()+(b.green()-a.green())*k
                                                                , a.blue() +(b.blue() -a.blue() )*k ); };
    QColor off = mix( m_theme->tono( Tono::Ficha ), color, 0.30 );
    p->setPen( QPen( mix( mix( m_theme->tono( Tono::Cable ), color, 0.35 ), color, level ), 1.6 ) );
    p->setBrush( mix( off, color.lighter( 135 ), level ) );
    p->drawEllipse( center, 8, 8 );

    if( !m_grounded )                          // Diode symbol: shows which side is positive
    {
        QColor ink = level > 0.4 ? QColor( 40, 25, 20, 170 ) : m_theme->tono( Tono::Texto );
        p->setPen( QPen( ink, 0.9, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin ) );
        p->setBrush( ink );
        static const QPointF points[3] = { QPointF( 5, 0 ), QPointF(-1,-3 ), QPointF(-1, 3 ) };
        p->drawPolygon( points, 3 );
        p->drawLine( QPointF( 5,-3 ), QPointF( 5, 3 ) );
    }
    Component::paintSelected( p );
}
