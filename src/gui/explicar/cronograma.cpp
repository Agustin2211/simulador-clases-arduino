/***************************************************************************
 *   Classroom tools: timing diagram, always at the bottom                 *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <cmath>

#include <QMouseEvent>
#include <QPainter>
#include <QToolButton>
#include <QWheelEvent>

#include "cronograma.h"
#include "circuit.h"
#include "mainwindow.h"
#include "simulator.h"
#include "thememanager.h"

static double escala() { return MainWindow::self()->fontScale(); }

static int anchoNombres()  { return 120*escala(); }
static int margenDerecho() { return 84*escala(); }
static int altoTiempo()    { return 18*escala(); }

static QString tiempo( double ps )
{
    static const struct { double ps; const char* name; } units[] =
        { { 1e12, "s" }, { 1e9, "ms" }, { 1e6, "µs" }, { 1e3, "ns" } };
    if( ps == 0 ) return "0";
    for( const auto& unit : units )
        if( ps >= unit.ps*0.9999 ) return QLocale( QLocale::Spanish ).toString( ps/unit.ps, 'g', 6 )+" "+unit.name;
    return QString::number( ps )+" ps";
}

Cronograma::Cronograma( QWidget* parent )
          : QWidget( parent )
{
    setObjectName( "cronograma" );
    setMinimumHeight( 70*escala() );
    setMouseTracking( true );

    auto button = [this]( QString text, QString tip, double factor ){
        QToolButton* b = new QToolButton( this );
        b->setText( text );
        b->setToolTip( tip );
        b->setAccessibleName( tip );
        b->setCursor( Qt::PointingHandCursor );
        b->resize( 26*escala(), 24*escala() );
        connect( b, &QToolButton::clicked, this, [=](){ zoom( factor ); } );
        return b;
    };
    m_mas   = button( "+", "Ver menos tiempo, más grande", 0.5 );
    m_menos = button( "−", "Ver más tiempo, más chico"   , 2 );

    ThemeManager::self()->onThemeChange( this, [this](){
        auto c = []( Tono t ){ return ThemeManager::self()->tono( t ).name(); };
        QString style = "QToolButton{ background:"+c( Tono::Ficha )+"; color:"+c( Tono::Texto )+"; border:1px solid "
                      +c( Tono::Ficha )+"; border-radius:6px; font-weight:bold; }"
                        "QToolButton:hover, QToolButton:focus{ border-color:"+c( Tono::Azul )+"; }";
        m_mas->setStyleSheet( style );
        m_menos->setStyleSheet( style );
        update();
    } );
    m_registro.setAviso( [this](){ avisado(); } );
}

QSize Cronograma::sizeHint() const { return QSize( 600, 130*escala() ); }

void Cronograma::avisado() // Every frame, with the simulation stopped
{
    if( m_circuito != Circuit::self() )                     // Another circuit: automatic scale again
    {
        m_circuito = Circuit::self();
        m_manual   = false;
    }
    if( !m_manual ) m_ventana = m_registro.ventana();

    bool running = Simulator::self() && Simulator::self()->simState() > SIM_PAUSED;
    if( running && ++m_salto < 2 ) return;                  // 10 times per second is enough
    m_salto = 0;
    if( !running && m_ultimo == m_registro.ahora() && m_registro.ahora() ) // Paused: only switches can change
    {
        static int idle = 0;
        if( ++idle%4 ) return;
    }
    m_ultimo = m_registro.ahora();
    update();
}

void Cronograma::zoom( double factor )
{
    m_manual  = true;
    m_ventana = qBound( 1e5, m_ventana*factor, 600e12 );
    update();
}

void Cronograma::wheelEvent( QWheelEvent* event )
{
    if( event->angleDelta().y() ) zoom( event->angleDelta().y() > 0 ? 0.5 : 2 );
    event->accept();
}

void Cronograma::resizeEvent( QResizeEvent* )
{
    int x = width()-6*escala()-m_mas->width();
    m_mas->move( x, 6*escala() );
    m_menos->move( x, 10*escala()+m_mas->height() );
}

int Cronograma::filaEn( QPoint pos )
{
    int row = ( pos.y()-4*escala() )/m_alto;
    return ( pos.x() < width()-margenDerecho() && pos.y() > 4 && row < m_visibles ) ? row : -1;
}

void Cronograma::mouseMoveEvent( QMouseEvent* event )
{
    setCursor( filaEn( event->pos() ) >= 0 ? Qt::PointingHandCursor : Qt::ArrowCursor );
}

void Cronograma::mousePressEvent( QMouseEvent* event ) // Show which component it is
{
    int row = filaEn( event->pos() );
    if( row < 0 ) return;
    Component* comp = Circuit::self()->getCompById( m_registro.canales().at( row ).senal.uid );
    if( !comp ) return;
    Circuit::self()->clearSelection();
    comp->setSelected( true );
}

void Cronograma::paintEvent( QPaintEvent* )
{
    ThemeManager* tm = ThemeManager::self();
    QPainter p( this );
    p.fillRect( rect(), tm->tono( Tono::Panel ) );
    p.setPen( tm->tono( Tono::Borde ) );
    p.drawLine( 0, 0, width(), 0 );

    const double s = escala();
    QFont font = this->font();
    font.setPixelSize( 12*s );
    p.setFont( font );

    const QList<Registro::Canal>& channels = m_registro.canales();
    if( channels.isEmpty() || !m_registro.ahora() )
    {
        m_visibles = 0;
        p.setPen( tm->tono( Tono::Suave ) );
        bool running = Simulator::self() && Simulator::self()->isRunning();
        p.drawText( rect().adjusted( 12*s, 0,-margenDerecho(), 0 ), Qt::AlignCenter | Qt::TextWordWrap
                  , running ? "Conectá llaves, relojes o luces para ver acá cómo cambian en el tiempo"
                            : "Diagrama de tiempos: apretá Simular para ver cómo cambian las señales" );
        return;
    }

    const int top   = 4*s;
    const int areaH = height()-top-altoTiempo();
    m_alto     = qBound( int( 17*s ), areaH/channels.size(), int( 30*s ) );
    m_visibles = qMin( channels.size(), qMax( 1, areaH/m_alto ) );
    const int left   = anchoNombres();
    const int right  = width()-margenDerecho();
    const int bottom = top+m_visibles*m_alto;
    if( right-left < 50 ) return;

    const double now   = m_registro.ahora();
    const double begin = qMax( 0., now-m_ventana );         // Starts from the left, then scrolls
    const double k     = (right-left)/m_ventana;
    auto toX = [&]( double t ){ return left+(t-begin)*k; };

    // Time grid ---------------------------
    double step = std::pow( 10, std::floor( std::log10( m_ventana/4 ) ) );
    for( double m : { 5., 2. } ) if( step*m <= m_ventana/4 ) { step *= m; break; }
    QPen grid( tm->tono( Tono::Borde ), 1, Qt::DashLine );
    for( double t = std::ceil( begin/step )*step; t<=begin+m_ventana; t+=step )
    {
        int x = toX( t );
        p.setPen( grid );
        p.drawLine( x, top, x, bottom );
        p.setPen( tm->tono( Tono::Suave ) );
        QString text = tiempo( std::round( t/step )*step );
        int half = p.fontMetrics().horizontalAdvance( text )/2;
        if( x+half < right+margenDerecho()/2 ) p.drawText( qMax( left, x-half ), bottom+altoTiempo()-5*s, text );
    }

    // Signals -----------------------------
    for( int row=0; row<m_visibles; ++row )
    {
        const Registro::Canal& channel = channels.at( row );
        const QVector<Registro::Marca>& marks = channel.historia;
        const int y     = top+row*m_alto;
        const int yHigh = y+m_alto*0.2;
        const int yLow  = y+m_alto*0.82;

        p.setPen( tm->tono( Tono::Texto ) );
        p.drawText( QRect( 12*s, y, left-20*s, m_alto ), Qt::AlignVCenter | Qt::AlignLeft
                  , p.fontMetrics().elidedText( channel.senal.nombre, Qt::ElideRight, left-20*s ) );
        if( marks.isEmpty() ) continue;

        QColor color = tm->tono( channel.senal.clase == Senal::Reloj  ? Tono::Violeta
                               : channel.senal.clase == Senal::Salida ? Tono::Alto : Tono::Azul );
        QColor fill = color;
        fill.setAlpha( 110 );

        int i = marks.size()-1;                             // First mark seen
        while( i > 0 && marks.at( i ).t > begin ) --i;

        p.setPen( QPen( color, 2*s ) );
        int  lastX = -1;                                    // Last vertical line
        for( ; i<marks.size(); ++i )
        {
            const char value = marks.at( i ).valor;
            int x0 = qMax( left, int( toX( marks.at( i ).t ) ) );
            int x1 = i+1 < marks.size() ? qMax( left, int( toX( marks.at( i+1 ).t ) ) ) : int( toX( now ) );

            if( value == Registro::Denso ) { p.fillRect( x0, yHigh, qMax( 1, x1-x0 ), yLow-yHigh, fill ); continue; }

            bool edge = i > 0 && marks.at( i-1 ).valor != value && marks.at( i ).t >= begin;
            if( edge && x0 != lastX ) { p.drawLine( x0, yHigh, x0, yLow ); lastX = x0; }
            if( x1 > x0 ) { int yy = value ? yHigh : yLow; p.drawLine( x0, yy, x1, yy ); }
        }

        // Present value, as in the wires ----
        bool high = channel.ultimo == Registro::Alto;
        QRectF badge( right+8*s, y+m_alto*0.5-8*s, 18*s, 16*s );
        p.save();
        p.setRenderHint( QPainter::Antialiasing );
        p.setPen( high ? QPen( Qt::NoPen ) : QPen( tm->tono( Tono::Cable ), 1 ) );
        p.setBrush( tm->tono( high ? Tono::AltoFicha : Tono::Ficha ) );
        p.drawRoundedRect( badge, 4*s, 4*s );
        p.setPen( tm->tono( high ? Tono::AltoTexto : Tono::Texto ) );
        font.setBold( true );
        p.setFont( font );
        p.drawText( badge, Qt::AlignCenter, high ? "1" : "0" );
        font.setBold( false );
        p.restore();
    }
    p.setPen( QPen( tm->tono( Tono::Texto ), 1.5*s ) );     // Now
    int xNow = toX( now );
    p.drawLine( xNow, top, xNow, bottom );

    if( m_visibles < channels.size() )
    {
        p.setPen( tm->tono( Tono::Suave ) );
        p.drawText( QRect( 12*s, bottom, left-14*s, altoTiempo() ), Qt::AlignVCenter
                  , QString("+%1 señales").arg( channels.size()-m_visibles ) );
    }
}
