#pragma once

#include <QColor>
#include <QPointF>
#include <QVector>

// One annotation. Pen strokes keep every sampled point; shapes keep {start, end}.
struct Stroke {
    enum class Kind { Pen, Line, Rect, Ellipse };
    Kind kind = Kind::Pen;
    QColor color;
    int width = 4;
    QVector<QPointF> points;
};

// Annotation model with undo. No Qt widgets, so it is unit-testable.
class Canvas {
public:
    void begin(Stroke::Kind kind, QColor color, int width, QPointF start);
    void extend(QPointF p); // pen: append a sample; shape: move the end point
    void commit();          // finish the current stroke (dropped if empty shape)
    void undo();            // remove the last committed stroke
    void clear();

    bool isDrawing() const { return m_active; }
    const QVector<Stroke> &strokes() const { return m_strokes; }
    const Stroke *current() const { return m_active ? &m_current : nullptr; }

private:
    QVector<Stroke> m_strokes;
    Stroke m_current;
    bool m_active = false;
};
