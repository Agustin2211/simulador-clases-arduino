/***************************************************************************
 *   Copyright (C) 2025 by Santiago González                               *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <functional>

#include <QIcon>
#include <QPalette>
#include <QPointer>
#include <QColor>

class QWidget;

enum class Theme { Light, Dark };

// Named colors of the classroom look, each with a light and a dark value
enum class Tono { Fondo, Punto, Panel, Ficha, Borde, Texto, Suave, Cable, Alto, AltoFicha, AltoTexto, Eleccion,
                  CompuertaFondo, CompuertaBorde, FlipFondo, FlipBorde, Accion, AccionTexto, Coral, Azul, Violeta };

class MAINMODULE_EXPORT ThemeManager
{
    public:
        ThemeManager();
        ~ThemeManager();

 static ThemeManager* self() { return m_pSelf; }

        void setTheme( Theme theme );
        Theme theme() { return m_currentTheme; }
        bool isDark() { return m_isDark; }

        uint32_t* getColorPtr( uint index );

        QColor tono( Tono t );

        bool numeros() { return m_numeros; }  // Show 0/1 on wires
        void setNumeros( bool n );

        // Pick a color for the current theme
        QColor color( QColor light, QColor dark ) { return m_isDark ? dark : light; }

        // Set text color of a widget (WindowText and Text roles)
        void setTextColor( QWidget* w, QColor light, QColor dark );

        // Style sheet with background color and a readable text color for it
 static QString backStyle( QColor back );

        // Call f now and every time the theme changes, while owner exists
        void onThemeChange( QObject* owner, std::function<void()> f );

        QIcon icon( QString iconFile );
        QPixmap invertPixmap( QPixmap pixmap );

    private:

        Theme m_currentTheme = Theme::Light;
        bool  m_isDark = false;
        QString hojaEstilo();

        bool  m_applied = false;
        bool  m_numeros = true;

        std::vector<uint32_t> m_darkColors;
        std::vector<uint32_t> m_lightColors;
        std::vector<uint32_t> m_colors;

        QPalette m_darkPalette;
        QPalette m_lightPalette;
        QPalette m_darkToolTip;
        QPalette m_lightToolTip;

        typedef std::pair<QPointer<QObject>, std::function<void()>> ThemeCallback;
        std::vector<ThemeCallback> m_themeCallbacks;

 static ThemeManager* m_pSelf;
};
