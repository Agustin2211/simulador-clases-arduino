/***************************************************************************
 *   Classroom palette: the most used components as big tiles, by family   *
 *                                                                         *
 *   License: AGPL-3.0                                                     *
 *                                                                         *
 ***( see copyright.txt file at root folder )*******************************/

#pragma once

#include <QScrollArea>
#include <QToolButton>

class Component;

class Paleta : public QScrollArea
{
    public:
        Paleta( QWidget* parent );

        // Create the component of a tile in the Circuit. Returns nullptr if it does not exist
 static Component* crear( QString key, QPoint scenePos );

 static QString prefijo() { return "paleta:"; } // Drag text: prefix+key
};

class Ficha : public QToolButton // Drag to the circuit, or click to add it to the center
{
    public:
        Ficha( QString key, QString text, QWidget* parent );

    protected:
        void paintEvent( QPaintEvent* ) override;
        void mousePressEvent( QMouseEvent* event ) override;
        void mouseMoveEvent( QMouseEvent* event ) override;
        void mouseReleaseEvent( QMouseEvent* event ) override;

    private:
        void drawIcon( QPainter* p );

        QString m_key;
        QPoint  m_pressPos;
        bool    m_dragging = false;
};
