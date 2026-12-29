/***************************************************************************
 *   Copyright (C) 2025 by Santiago González                               *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <algorithm>
#include <QApplication>
#include <QToolTip>

#include <QApplication>
#include "thememanager.h"
#include "mainwindow.h"
#include "componentlist.h"
#include "circuitwidget.h"
#include "editorwindow.h"
#include "circuit.h"

ThemeManager* ThemeManager::m_pSelf = nullptr;

static QColor tonoDe( Tono t, bool dark )
{
    static const QRgb colors[][2] = { // Light, dark
        { 0xF3F6F4, 0x10202A }, // Fondo
        { 0xCCD7D3, 0x25404E }, // Punto
        { 0xFFFFFF, 0x172B37 }, // Panel
        { 0xE6EDEA, 0x203947 }, // Ficha
        { 0xD5DEDB, 0x29424F }, // Borde
        { 0x16252E, 0xEEF6F4 }, // Texto
        { 0x52666F, 0xA3B8C0 }, // Suave
        { 0x93A6AE, 0x5F7E8E }, // Cable
        { 0xE08A00, 0xFFC53D }, // Alto
        { 0xFFC53D, 0xFFC53D }, // AltoFicha
        { 0x3A2500, 0x3A2500 }, // AltoTexto
        { 0x3AA0FF, 0x3AA0FF }, // Eleccion
        { 0xFFE7C2, 0x4A3516 }, // CompuertaFondo
        { 0xC46F00, 0xFFAB3D }, // CompuertaBorde
        { 0xD3F1E8, 0x13483F }, // FlipFondo
        { 0x0B8A6B, 0x35D0A5 }, // FlipBorde
        { 0x21B88F, 0x21B88F }, // Accion
        { 0x04231B, 0x04231B }, // AccionTexto
        { 0xFF6B4A, 0xFF6B4A }, // Coral
        { 0x3AA0FF, 0x3AA0FF }, // Azul
        { 0xC77DDA, 0xC77DDA }, // Violeta
    };
    return QColor( colors[(int)t][dark ? 1 : 0] );
}

static QPalette paleta( bool dark )
{
    QPalette p( tonoDe( Tono::Ficha, dark ), tonoDe( Tono::Panel, dark ) );
    QColor text = tonoDe( Tono::Texto, dark );
    QColor off  = tonoDe( Tono::Cable, dark );
    for( QPalette::ColorRole r : { QPalette::WindowText, QPalette::Text, QPalette::ButtonText } )
    {
        p.setColor( r, text );
        p.setColor( QPalette::Disabled, r, off );
    }
    p.setColor( QPalette::Base           , dark ? tonoDe( Tono::Fondo, dark ) : QColor( Qt::white ) );
    p.setColor( QPalette::AlternateBase  , tonoDe( Tono::Ficha, dark ) );
    p.setColor( QPalette::Highlight      , tonoDe( Tono::Accion, dark ) );
    p.setColor( QPalette::HighlightedText, tonoDe( Tono::AccionTexto, dark ) );
    p.setColor( QPalette::ToolTipBase    , tonoDe( Tono::Ficha, dark ) );
    p.setColor( QPalette::ToolTipText    , text );
    p.setColor( QPalette::PlaceholderText, tonoDe( Tono::Suave, dark ) );
    p.setColor( QPalette::Link           , tonoDe( Tono::Azul, dark ) );
    return p;
}

static QString hojaDe( bool dark )
{
    auto c = [dark]( Tono t ){ return tonoDe( t, dark ).name(); };
    return
    "QScrollBar:vertical{ background:transparent; width:10px; margin:0; }"
    "QScrollBar:horizontal{ background:transparent; height:10px; margin:0; }"
    "QScrollBar::handle{ background:"+c( Tono::Cable )+"; border-radius:3px; margin:2px; }"
    "QScrollBar::handle:vertical{ min-height:30px; } QScrollBar::handle:horizontal{ min-width:30px; }"
    "QScrollBar::handle:hover{ background:"+c( Tono::Suave )+"; }"
    "QScrollBar::add-line, QScrollBar::sub-line{ width:0; height:0; }"
    "QScrollBar::add-page, QScrollBar::sub-page{ background:transparent; }"
    "QPushButton{ background:"+c( Tono::Ficha )+"; color:"+c( Tono::Texto )+"; border:1px solid "+c( Tono::Borde )
        +"; border-radius:6px; padding:4px 12px; }"
    "QPushButton:hover, QPushButton:focus{ border-color:"+c( Tono::Azul )+"; }"
    "QPushButton:pressed{ background:"+c( Tono::Borde )+"; }"
    "QPushButton:disabled{ color:"+c( Tono::Cable )+"; }"
    "QMenu{ background:"+c( Tono::Panel )+"; color:"+c( Tono::Texto )+"; border:1px solid "+c( Tono::Borde )+"; padding:4px; }"
    "QMenu::item{ padding:6px 24px 6px 28px; border-radius:4px; }"
    "QMenu::item:selected{ background:"+c( Tono::Accion )+"; color:"+c( Tono::AccionTexto )+"; }"
    "QMenu::item:disabled{ color:"+c( Tono::Cable )+"; background:transparent; }"
    "QMenu::separator{ height:1px; background:"+c( Tono::Borde )+"; margin:4px 8px; }"
    "QTabWidget#m_sidepanel::pane{ border:0; }"
    "QSplitter::handle{ background:"+c( Tono::Panel )+"; }";
}

QString ThemeManager::hojaEstilo() { return hojaDe( m_isDark ); }

QColor ThemeManager::tono( Tono t ) { return tonoDe( t, m_isDark ); }

void ThemeManager::setNumeros( bool n )
{
    m_numeros = n;
    if( Circuit::self() ) Circuit::self()->update();
}

ThemeManager::ThemeManager()
{
    m_pSelf = this;

    m_darkColors.resize( 4 );
    m_lightColors.resize( 4 );
    m_colors.resize( 4 );

    m_darkColors[0] = 0xFF10202A;  // Circuit back, Comp back
    m_darkColors[1] = 0xFF25404E;  // Circuit fore
    m_darkColors[2] = 0xFF203947;  // Comp back
    m_darkColors[3] = 0xFFC3D3D9;  // Comp fore, Pin, Conn

    m_lightColors[0] = 0xFFF3F6F4;
    m_lightColors[1] = 0xFFCCD7D3;
    m_lightColors[2] = 0xFFFFFFFF;
    m_lightColors[3] = 0xFF33464F;

    for( uint i=0; i<m_colors.size(); ++i )
        m_colors[i] = m_lightColors[i];


    m_darkPalette  = paleta( true );
    m_lightPalette = paleta( false );
    const QPalette& palette = m_darkPalette;

    m_lightToolTip = QToolTip::palette();    // Tooltips have their own palette
    m_darkToolTip  = m_lightToolTip;
    m_darkToolTip.setColor( QPalette::ToolTipBase, palette.color( QPalette::ToolTipBase ) );
    m_darkToolTip.setColor( QPalette::ToolTipText, palette.color( QPalette::ToolTipText ) );
}
ThemeManager::~ThemeManager(){}

void ThemeManager::setTheme( Theme theme )
{
    if( m_applied && m_currentTheme == theme ) return;
    m_applied = true;
    m_currentTheme = theme;
    m_isDark = m_currentTheme == Theme::Dark;

    QApplication::setPalette( m_isDark ? m_darkPalette : m_lightPalette );
    QToolTip::setPalette( m_isDark ? m_darkToolTip : m_lightToolTip );
    qApp->setStyleSheet( hojaEstilo() );

    ComponentList::self()->setTheme( m_isDark );
    for( uint i=0; i<m_colors.size(); ++i )
        m_colors[i] = m_isDark? m_darkColors[i] : m_lightColors[i];

    CircuitWidget::self()->updateIcons();
    EditorWindow::self()->updateIcons();
    MainWindow::self()->updateIcons();

    for( auto it = m_themeCallbacks.begin(); it != m_themeCallbacks.end(); )
    {
        if( it->first.isNull() ) { it = m_themeCallbacks.erase( it ); continue; } // Owner deleted
        it->second();
        ++it;
    }
    Circuit::self()->update();
}

void ThemeManager::setTextColor( QWidget* w, QColor light, QColor dark )
{
    QColor c = color( light, dark );
    QPalette p = w->palette();
    for( QPalette::ColorGroup g : { QPalette::Active, QPalette::Inactive } )
    {
        p.setColor( g, QPalette::WindowText, c );
        p.setColor( g, QPalette::Text      , c );
    }
    w->setPalette( p );
}

QString ThemeManager::backStyle( QColor back )
{
    int luma = ( 299*back.red() + 587*back.green() + 114*back.blue() )/1000; // Perceived brightness
    QColor text = luma > 140 ? QColor( Qt::black ) : QColor( Qt::white );
    return "background-color:"+back.name()+"; color:"+text.name()+";";
}

void ThemeManager::onThemeChange( QObject* owner, std::function<void()> f )
{
    // Remove callbacks of deleted owners
    auto isDead = []( const ThemeCallback& cb ){ return cb.first.isNull(); };
    m_themeCallbacks.erase( std::remove_if( m_themeCallbacks.begin(), m_themeCallbacks.end(), isDead ),
                            m_themeCallbacks.end() );

    m_themeCallbacks.push_back( { QPointer<QObject>( owner ), f } );
    f();
}

uint32_t* ThemeManager::getColorPtr( uint index )
{
    if( index >= m_colors.size() ) index = 0;
    return &m_colors[index];
}

QIcon ThemeManager::icon( QString iconFile )
{
    if( m_isDark ) return invertPixmap( QPixmap(iconFile) );
    else           return QIcon( iconFile );
}

QPixmap ThemeManager::invertPixmap( QPixmap pixmap )
{
    QImage image = pixmap.toImage();
    image = image.convertToFormat( QImage::Format_ARGB32 );

    bool ok = true;
    for( int y=0; y<image.height(); ++y ) {
        for( int x=0; x<image.width(); ++x ) {
            QRgb pixel = image.pixel( x, y );
            if( qAlpha( pixel ) == 0) continue;
            if( !qIsGray( pixel ) ) { ok = false; break; }

            int gray = 255-qBlue( pixel );
            if( gray > 235 ) gray = 235;
            image.setPixel( x, y, qRgba(gray, gray, gray*.9, qAlpha(pixel)) );
        }
    }
    if( ok ) return QPixmap::fromImage( image ) ;
    else     return pixmap;
}
