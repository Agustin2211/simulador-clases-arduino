/***************************************************************************
 *   Classroom palette: the most used components as big tiles, by family   *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <QApplication>
#include <QDrag>
#include <QGridLayout>
#include <QLabel>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QVBoxLayout>

#include "paleta.h"
#include "circuit.h"
#include "circuitview.h"
#include "component.h"
#include "mainwindow.h"
#include "pin.h"
#include "thememanager.h"

struct Pieza
{
    const char* key;
    const char* text;
    const char* tip;
    const char* type;                       // Component type
    const char* name;                       // Component name (device for micros)
    bool        negated;                    // Inverted output
    QList<QPair<QString,QString>> props;    // Properties different from default
};

struct Familia
{
    const char* title;
    int columns;
    QList<Pieza> pieces;
};

static const QList<Familia>& familias()
{
    static const QList<Familia> list = {
    { "Entradas", 3, {
        { "llave"   , "Llave"   , "Llave: entrega 0 o 1. Se cambia con un clic", "Fixed Voltage", "Fixed Voltage", false, {} },
        { "pulsador", "Pulsador", "Pulsador: une sus dos puntas mientras se aprieta", "Push", "Push", false, {} },
        { "reloj"   , "Reloj"   , "Reloj: alterna 0 y 1 una vez por segundo", "Clock", "Clock", false, {{"Freq","1 Hz"},{"Always_On","true"}} } } },
    { "Compuertas", 4, {
        { "and" , "AND" , "Compuerta AND" , "And Gate", "And Gate", false, {} },
        { "or"  , "OR"  , "Compuerta OR"  , "Or Gate" , "Or Gate" , false, {} },
        { "xor" , "XOR" , "Compuerta XOR" , "Xor Gate", "Xor Gate", false, {} },
        { "not" , "NOT" , "Compuerta NOT" , "Buffer"  , "Buffer"  , true , {} },
        { "nand", "NAND", "Compuerta NAND", "And Gate", "And Gate", true , {} },
        { "nor" , "NOR" , "Compuerta NOR" , "Or Gate" , "Or Gate" , true , {} },
        { "xnor", "XNOR", "Compuerta XNOR", "Xor Gate", "Xor Gate", true , {} } } },
    { "Flip-flops", 4, {
        { "rs", "RS", "Flip-flop RS sin reloj", "FlipFlopRS", "FlipFlopRS", false, {{"Trigger","None"}} },
        { "jk", "JK", "Flip-flop JK", "FlipFlopJK", "FlipFlopJK", false, {{"UseRS","false"}} },
        { "d" , "D", "Flip-flop D" , "FlipFlopD", "FlipFlopD", false, {{"UseRS","false"}} },
        { "t" , "T", "Flip-flop T" , "FlipFlopT", "FlipFlopT", false, {{"UseRS","false"}} } } },
    { "Salidas", 4, {
        { "luz"     , "Luz"     , "Luz para lógica: un solo cable, ya trae resistencia y tierra", "Led", "Led", false, {{"Color","Red"},{"Grounded","true"},{"Resistance","100 Ω"}} },
        { "led"     , "LED"     , "LED real: dos patas, necesita resistencia", "Led", "Led", false, {{"Color","Red"}} },
        { "display" , "Display" , "Display de 7 segmentos: muestra un número binario de 4 bits", "7 Seg BCD", "7-Seg BCD", false, {} },
        { "parlante", "Sonido"  , "Parlante", "AudioOut", "AudioOut", false, {} } } },
    { "Conexiones", 3, {
        { "resistencia", "Resist.", "Resistencia de 220 Ω", "Resistor", "Resistor", false, {{"Resistance","220 Ω"},{"ShowProp","Resistance"}} },
        { "mas"        , "+5 V"   , "Alimentación de 5 V", "Rail", "Rail", false, {} },
        { "tierra"     , "Tierra" , "Tierra (0 V)", "Ground", "Ground", false, {} } } },
    { "Micros", 2, {
        { "uno" , "Uno / Nano", "ATmega328: el chip del Arduino Uno y del Nano", "MCU", "mega328" , false, {} },
        { "mega", "Mega"      , "ATmega2560: el chip del Arduino Mega"         , "MCU", "mega2560", false, {} } } }
    };
    return list;
}

Component* Paleta::crear( QString key, QPoint scenePos )
{
    for( const Familia& family : familias() )
        for( const Pieza& piece : family.pieces )
        {
            if( key != piece.key ) continue;

            Component* comp = Circuit::self()->createComponent( piece.type, piece.name, scenePos );
            if( !comp ) return nullptr;

            for( const auto& prop : piece.props ) comp->setPropStr( prop.first, prop.second );
            // Set & Reset are inverted by default: with nothing connected both would be active
            if( key == "rs" )
                for( Pin* pin : comp->getPins() ) pin->setInverted( false );
            if( piece.negated )
                for( Pin* pin : comp->getPins() )
                    if( pin->pinId().endsWith("-out") ) pin->setInverted( true );
            return comp;
        }
    return nullptr;
}

Paleta::Paleta( QWidget* parent )
      : QScrollArea( parent )
{
    setFrameShape( QFrame::NoFrame );
    setHorizontalScrollBarPolicy( Qt::ScrollBarAlwaysOff );
    setWidgetResizable( true );

    QWidget* content = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout( content );
    layout->setContentsMargins( 10, 6, 10, 6 );
    layout->setSpacing( 4 );

    double scale = MainWindow::self()->fontScale();
    for( const Familia& family : familias() )
    {
        QLabel* title = new QLabel( family.title );
        QFont font = title->font();
        font.setPixelSize( 12*scale );
        font.setBold( true );
        title->setFont( font );
        ThemeManager::self()->onThemeChange( title, [title](){
            QColor c = ThemeManager::self()->tono( Tono::Suave );
            ThemeManager::self()->setTextColor( title, c, c ); } );
        layout->addWidget( title );

        QGridLayout* grid = new QGridLayout;
        grid->setSpacing( 5 );
        grid->setContentsMargins( 0, 0, 0, 3 );
        int i = 0;
        for( const Pieza& piece : family.pieces )
        {
            Ficha* tile = new Ficha( piece.key, piece.text, content );
            tile->setToolTip( piece.tip );
            grid->addWidget( tile, i/family.columns, i%family.columns );
            ++i;
        }
        for( int c=0; c<family.columns; ++c ) grid->setColumnStretch( c, 1 );
        layout->addLayout( grid );
    }
    layout->addStretch();
    setWidget( content );
}

//-----------------------------------------------------------------------------

Ficha::Ficha( QString key, QString text, QWidget* parent )
     : QToolButton( parent )
     , m_key( key )
{
    setText( text );
    setAccessibleName( text );
    setCursor( Qt::OpenHandCursor );
    setAttribute( Qt::WA_Hover );
    setSizePolicy( QSizePolicy::Expanding, QSizePolicy::Fixed );

    double scale = MainWindow::self()->fontScale();
    setFixedHeight( 50*scale );
    setMinimumWidth( 40*scale );
    QFont f = font();
    f.setPixelSize( 11*scale );
    setFont( f );
}

void Ficha::paintEvent( QPaintEvent* )
{
    ThemeManager* tm = ThemeManager::self();
    QPainter p( this );
    p.setRenderHint( QPainter::Antialiasing );

    QRectF rect = QRectF( this->rect() ).adjusted( 1, 1,-1,-1 );
    bool active = underMouse() || hasFocus();
    p.setPen( active ? QPen( tm->tono( Tono::Azul ), 1.5 ) : QPen( Qt::NoPen ) );
    p.setBrush( tm->tono( Tono::Ficha ) );
    p.drawRoundedRect( rect, 8, 8 );

    p.setPen( tm->tono( Tono::Texto ) );
    p.drawText( rect.adjusted( 0, rect.height()*0.58, 0,-2 ), Qt::AlignCenter, text() );

    p.translate( rect.center().x(), rect.top()+rect.height()*0.34 );
    double scale = MainWindow::self()->fontScale();
    p.scale( scale, scale );
    drawIcon( &p );
}

void Ficha::drawIcon( QPainter* p ) // Centered at 0,0: about 28x20
{
    ThemeManager* tm = ThemeManager::self();
    QColor blue  = tm->tono( Tono::Azul );
    QColor grey  = tm->tono( Tono::Cable );
    QColor coral = tm->tono( Tono::Coral );
    QColor gate( 0xFFAB3D );
    p->setPen( Qt::NoPen );

    auto stroke = [&]( QColor c, double w ){
        p->setBrush( Qt::NoBrush );
        p->setPen( QPen( c, w, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin ) ); };

    if( m_key == "llave" )
    {
        p->setBrush( grey );
        p->drawRoundedRect( QRectF(-13,-7, 26, 14 ), 7, 7 );
        p->setBrush( blue );
        p->drawEllipse( QPointF( 6, 0 ), 5.2, 5.2 );
    }
    else if( m_key == "pulsador" )
    {
        p->setBrush( blue );
        p->drawPie( QRectF(-7,-8, 14, 16 ), 0, 180*16 );
        p->setBrush( grey );
        p->drawRoundedRect( QRectF(-12, 1, 24, 6 ), 2.5, 2.5 );
    }
    else if( m_key == "reloj" )
    {
        stroke( blue, 2.2 );
        p->drawPolyline( QPolygonF() << QPointF(-14, 7 ) << QPointF(-8, 7 ) << QPointF(-8,-7 ) << QPointF( 0,-7 )
                                     << QPointF( 0, 7 ) << QPointF( 8, 7 ) << QPointF( 8,-7 ) << QPointF( 14,-7 ) );
    }
    else if( m_key == "and" || m_key == "nand" )
    {
        QPainterPath path;
        path.moveTo(-10,-9 );
        path.lineTo( 0,-9 );
        path.arcTo( QRectF(-9,-9, 18, 18 ), 90,-180 );
        path.lineTo(-10, 9 );
        path.closeSubpath();
        p->setBrush( gate );
        p->drawPath( path );
        if( m_key == "nand" ) p->drawEllipse( QPointF( 12, 0 ), 2.4, 2.4 );
    }
    else if( m_key == "not" )
    {
        p->setBrush( gate );
        p->drawPolygon( QPolygonF() << QPointF(-9,-9 ) << QPointF( 7, 0 ) << QPointF(-9, 9 ) );
        p->drawEllipse( QPointF( 10, 0 ), 2.4, 2.4 );
    }
    else if( m_key == "or" || m_key == "nor" || m_key == "xor" || m_key == "xnor" )
    {
        QPainterPath path;
        path.moveTo(-10,-9 );
        path.quadTo( 4,-9, 10, 0 );
        path.quadTo( 4, 9,-10, 9 );
        path.quadTo(-5, 0,-10,-9 );
        p->setBrush( gate );
        p->drawPath( path );
        if( m_key.startsWith("n") || m_key == "xnor" ) p->drawEllipse( QPointF( 13, 0 ), 2.4, 2.4 );
        if( m_key.startsWith("x") )
        {
            QPainterPath curve;
            curve.moveTo(-14,-9 );
            curve.quadTo(-9, 0,-14, 9 );
            stroke( gate, 1.8 );
            p->drawPath( curve );
        }
    }
    else if( m_key == "rs" || m_key == "jk" || m_key == "d" || m_key == "t" )
    {
        p->setBrush( tm->tono( Tono::Accion ) );
        p->drawRoundedRect( QRectF(-10,-10, 20, 20 ), 3, 3 );
        QFont f = p->font();
        f.setPixelSize( 11 );
        f.setBold( true );
        p->setFont( f );
        p->setPen( tm->tono( Tono::AccionTexto ) );
        p->drawText( QRectF(-12,-10, 24, 20 ), Qt::AlignCenter, m_key.toUpper() );
    }
    else if( m_key == "luz" )
    {
        QColor halo = coral;
        halo.setAlpha( 70 );
        p->setBrush( halo );
        p->drawEllipse( QPointF( 0, 0 ), 11, 11 );
        p->setBrush( coral );
        p->drawEllipse( QPointF( 0, 0 ), 6.5, 6.5 );
    }
    else if( m_key == "led" )
    {
        stroke( grey, 1.8 );
        p->drawLine( QPointF(-3, 4 ), QPointF(-3, 10 ) );
        p->drawLine( QPointF( 3, 4 ), QPointF( 3, 8 ) );
        p->setPen( Qt::NoPen );
        p->setBrush( coral );
        QPainterPath path;
        path.moveTo(-7, 5 );
        path.lineTo(-7,-3 );
        path.arcTo( QRectF(-7,-10, 14, 14 ), 180,-180 );
        path.lineTo( 7, 5 );
        path.closeSubpath();
        p->drawPath( path );
    }
    else if( m_key == "display" )
    {
        p->setBrush( grey );
        p->drawRoundedRect( QRectF(-8,-11, 16, 22 ), 3, 3 );
        stroke( coral, 2.2 );
        p->drawPolyline( QPolygonF() << QPointF(-3.5,-7 ) << QPointF( 3.5,-7 ) << QPointF( 3.5, 0 )
                                     << QPointF(-3.5, 0 ) << QPointF(-3.5, 7 ) << QPointF( 3.5, 7 ) );
    }
    else if( m_key == "parlante" )
    {
        p->setBrush( coral );
        p->drawPolygon( QPolygonF() << QPointF(-10,-4 ) << QPointF(-5,-4 ) << QPointF( 2,-9 )
                                    << QPointF( 2, 9 ) << QPointF(-5, 4 ) << QPointF(-10, 4 ) );
        stroke( coral, 1.8 );
        p->drawArc( QRectF(-2,-6, 10, 12 ),-60*16, 120*16 );
    }
    else if( m_key == "resistencia" )
    {
        stroke( grey, 1.8 );
        p->drawLine( QPointF(-15, 0 ), QPointF( 15, 0 ) );
        p->setPen( Qt::NoPen );
        p->setBrush( QColor( 0xE3B778 ) );
        p->drawRoundedRect( QRectF(-9,-4.5, 18, 9 ), 3, 3 );
        p->setBrush( QColor( 0xB5402A ) );
        p->drawRect( QRectF(-5,-4.5, 2.2, 9 ) );
        p->drawRect( QRectF(-1,-4.5, 2.2, 9 ) );
        p->setBrush( QColor( 0x6B4423 ) );
        p->drawRect( QRectF( 3,-4.5, 2.2, 9 ) );
    }
    else if( m_key == "mas" )
    {
        stroke( tm->tono( Tono::Alto ), 2.4 );
        p->drawLine( QPointF( 0, 9 ), QPointF( 0,-8 ) );
        p->drawPolyline( QPolygonF() << QPointF(-6,-2 ) << QPointF( 0,-9 ) << QPointF( 6,-2 ) );
    }
    else if( m_key == "tierra" )
    {
        stroke( grey, 2.2 );
        p->drawLine( QPointF( 0,-9 ), QPointF( 0, 0 ) );
        p->drawLine( QPointF(-9, 0 ), QPointF( 9, 0 ) );
        p->drawLine( QPointF(-5.5, 4 ), QPointF( 5.5, 4 ) );
        p->drawLine( QPointF(-2, 8 ), QPointF( 2, 8 ) );
    }
    else // Micros
    {
        QColor violet = tm->tono( Tono::Violeta );
        double w = m_key == "mega" ? 17 : 12;
        p->setBrush( violet );
        for( double x=-w+3; x<w-2; x+=5 )
        {
            p->drawRect( QRectF( x,-10, 2.4, 4 ) );
            p->drawRect( QRectF( x,  6, 2.4, 4 ) );
        }
        p->drawRoundedRect( QRectF(-w,-7, 2*w, 14 ), 2, 2 );
    }
}

void Ficha::mousePressEvent( QMouseEvent* event )
{
    m_pressPos = event->pos();
    m_dragging = false;
    QToolButton::mousePressEvent( event );
}

void Ficha::mouseMoveEvent( QMouseEvent* event )
{
    if( m_dragging || !( event->buttons() & Qt::LeftButton ) ) return;
    if( ( event->pos()-m_pressPos ).manhattanLength() < QApplication::startDragDistance() ) return;

    m_dragging = true;
    QMimeData* mimeData = new QMimeData;
    mimeData->setText( Paleta::prefijo()+m_key );

    QDrag* drag = new QDrag( this );
    drag->setMimeData( mimeData );
    drag->exec( Qt::CopyAction | Qt::MoveAction, Qt::MoveAction );
    setDown( false );
    update();
}

void Ficha::mouseReleaseEvent( QMouseEvent* event )
{
    bool click = !m_dragging && event->button() == Qt::LeftButton && rect().contains( event->pos() );
    QToolButton::mouseReleaseEvent( event );
    if( click ) CircuitView::self()->agregarAlCentro( m_key );
}
