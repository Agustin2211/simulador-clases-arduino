/***************************************************************************
 *   Classroom tools: window with the table of the whole circuit           *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#include <QApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

#include "ventanatabla.h"
#include "mainwindow.h"
#include "senales.h"
#include "simulator.h"
#include "thememanager.h"

VentanaTabla::VentanaTabla( QWidget* parent )
            : QDialog( parent )
{
    setWindowTitle( "Tabla de todo el circuito" );
    setWindowFlags( windowFlags() & ~Qt::WindowContextHelpButtonHint );
    const double s = MainWindow::self()->fontScale();

    QVBoxLayout* layout = new QVBoxLayout( this );
    layout->setContentsMargins( 14*s, 14*s, 14*s, 12*s );
    layout->setSpacing( 10*s );

    m_mensaje = new QLabel( this );
    m_mensaje->setWordWrap( true );
    QFont font = m_mensaje->font();
    font.setPixelSize( 14*s );
    m_mensaje->setFont( font );
    layout->addWidget( m_mensaje );

    m_tabla = new QTableWidget( this );
    m_tabla->setEditTriggers( QAbstractItemView::NoEditTriggers );
    m_tabla->setSelectionMode( QAbstractItemView::NoSelection );
    m_tabla->setFocusPolicy( Qt::NoFocus );
    m_tabla->setShowGrid( false );
    m_tabla->verticalHeader()->hide();
    m_tabla->verticalHeader()->setDefaultSectionSize( 28*s );
    m_tabla->horizontalHeader()->setSectionsClickable( false );
    m_tabla->horizontalHeader()->setStretchLastSection( false );
    m_tabla->horizontalHeader()->setMinimumSectionSize( 44*s );
    m_tabla->setFont( font );
    font.setBold( true );
    m_tabla->horizontalHeader()->setFont( font );
    layout->addWidget( m_tabla, 1 );

    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->addStretch();
    QPushButton* again = new QPushButton( "Calcular de nuevo", this );
    QPushButton* close = new QPushButton( "Cerrar", this );
    buttons->addWidget( again );
    buttons->addWidget( close );
    layout->addLayout( buttons );
    connect( again, &QPushButton::clicked, this, [this](){ calcular(); } );
    connect( close, &QPushButton::clicked, this, &QDialog::close );

    QTimer* timer = new QTimer( this );
    connect( timer, &QTimer::timeout, this, [this](){ seguir(); } );
    timer->start( 200 );
    ThemeManager::self()->onThemeChange( this, [this](){ colorear(); } );
}

void VentanaTabla::calcular()
{
    QApplication::setOverrideCursor( Qt::WaitCursor );
    m_datos = Tablas::delCircuito();
    QApplication::restoreOverrideCursor();
    m_actual = -1;

    const double s = MainWindow::self()->fontScale();
    const int inputs  = m_datos.entradas.size();
    const int columns = inputs+m_datos.salidas.size();
    const bool ok = m_datos.motivo.isEmpty();

    m_mensaje->setText( ok ? "Entradas a la izquierda y salidas a la derecha. Mientras simulás, se marca la fila que está pasando."
                           : m_datos.motivo );
    m_tabla->setVisible( ok );
    m_tabla->clear();
    m_tabla->setRowCount( m_datos.filas.size() );
    m_tabla->setColumnCount( columns );
    m_tabla->setHorizontalHeaderLabels( m_datos.entradas+m_datos.salidas );

    for( int row=0; row<m_datos.filas.size(); ++row )
        for( int col=0; col<columns; ++col )
        {
            int value = col < inputs ? row>>(inputs-1-col) & 1 : m_datos.filas.at( row ).at( col-inputs );
            QTableWidgetItem* item = new QTableWidgetItem( QString::number( value ) );
            item->setTextAlignment( Qt::AlignCenter );
            m_tabla->setItem( row, col, item );
        }
    m_tabla->resizeColumnsToContents();
    colorear();

    int width = 0;
    for( int col=0; col<columns; ++col ) width += m_tabla->columnWidth( col )+12*s;
    for( int col=0; col<columns; ++col ) m_tabla->setColumnWidth( col, m_tabla->columnWidth( col )+12*s );
    int height = 130*s + ( ok ? 34*s+qMin( m_datos.filas.size(), 16 )*28*s : 70*s );
    resize( qBound( int( 360*s ), int( width+54*s ), int( 900*s ) ), qMin( height, int( 620*s ) ) );
    m_tabla->horizontalHeader()->setSectionResizeMode( width < 320*s ? QHeaderView::Stretch : QHeaderView::Interactive );
    show();
    raise();
    activateWindow();
}

void VentanaTabla::colorear()
{
    ThemeManager* tm = ThemeManager::self();
    const int inputs = m_datos.entradas.size();
    for( int row=0; row<m_tabla->rowCount(); ++row )
        for( int col=0; col<m_tabla->columnCount(); ++col )
        {
            QTableWidgetItem* item = m_tabla->item( row, col );
            if( !item ) continue;
            bool present = row == m_actual;
            bool output  = col >= inputs;
            QFont font = m_tabla->font();
            font.setBold( present || ( output && item->text() == "1" ) );
            item->setFont( font );
            item->setBackground( tm->tono( present ? Tono::AltoFicha : output ? Tono::Ficha : Tono::Fondo ) );
            item->setForeground( tm->tono( present ? Tono::AltoTexto
                                         : output && item->text() == "1" ? Tono::Alto : Tono::Texto ) );
        }
}

void VentanaTabla::seguir()
{
    if( !isVisible() || !m_datos.motivo.isEmpty() || !Simulator::self() ) return;

    int present = -1;
    if( Simulator::self()->isRunning() )
    {
        QList<Senal> signalList = Senales::entradas();
        QStringList uids;
        present = 0;
        for( const Senal& input : signalList )
        {
            uids << input.uid;
            present = present*2+( input.nivel() ? 1 : 0 );
        }
        if( uids != m_datos.uids ) present = -1;    // Circuit was changed
    }
    if( present == m_actual ) return;
    m_actual = present;
    colorear();
    if( present >= 0 ) m_tabla->scrollToItem( m_tabla->item( present, 0 ) );
}
