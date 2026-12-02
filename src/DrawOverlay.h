#pragma once

#include "Canvas.h"

#include <QPixmap>
#include <QWidget>

// Draw-on-screen mode (Ctrl+2): the frozen screen at 1x with annotations on top.
//   drag            pen
//   Shift + drag    line       Ctrl + drag   rectangle       Tab + drag   ellipse
//   R G B O Y P W K colors     Ctrl+Z undo    E clear         wheel        pen width
//   Esc / right click exit
class DrawOverlay : public QWidget
{
    Q_OBJECT
public:
    explicit DrawOverlay(const QPixmap &snapshot, QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;

private:
    void setColor(QColor color);
    void exitOverlay();
    static void paintStroke(QPainter &p, const Stroke &s);

    QPixmap m_snapshot;
    Canvas m_canvas;
    QColor m_color = Qt::red;
    int m_width = 4;
    bool m_tabHeld = false;
};
