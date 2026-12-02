#include "Canvas.h"

void Canvas::begin(Stroke::Kind kind, QColor color, int width, QPointF start)
{
    m_current = Stroke{};
    m_current.kind = kind;
    m_current.color = color;
    m_current.width = width;
    m_current.points = {start, start};
    m_active = true;
}

void Canvas::extend(QPointF p)
{
    if (!m_active) {
        return;
    }
    if (m_current.kind == Stroke::Kind::Pen) {
        m_current.points.append(p);
    } else {
        m_current.points[1] = p;
    }
}

void Canvas::commit()
{
    if (!m_active) {
        return;
    }
    m_active = false;
    // A shape with no extent is an accidental click, not an annotation.
    const bool isShape = m_current.kind != Stroke::Kind::Pen;
    if (isShape && m_current.points.first() == m_current.points.last()) {
        return;
    }
    m_strokes.append(m_current);
}

void Canvas::undo()
{
    if (!m_strokes.isEmpty()) {
        m_strokes.removeLast();
    }
}

void Canvas::clear()
{
    m_strokes.clear();
    m_active = false;
}
