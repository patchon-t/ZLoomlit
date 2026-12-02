#include "DrawOverlay.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QWheelEvent>

namespace {
constexpr int kMinWidth = 1;
constexpr int kMaxWidth = 40;
}

DrawOverlay::DrawOverlay(const QPixmap &snapshot, QWidget *parent)
    : QWidget(parent, Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool)
    , m_snapshot(snapshot)
{
    setAttribute(Qt::WA_DeleteOnClose);
    setMouseTracking(true);
}

void DrawOverlay::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.drawPixmap(rect(), m_snapshot);
    for (const Stroke &s : m_canvas.strokes()) {
        paintStroke(p, s);
    }
    if (const Stroke *s = m_canvas.current()) {
        paintStroke(p, *s);
    }
}

void DrawOverlay::paintStroke(QPainter &p, const Stroke &s)
{
    QPen pen(s.color, s.width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    const QPointF a = s.points.first();
    const QPointF b = s.points.last();
    switch (s.kind) {
    case Stroke::Kind::Pen: {
        QPainterPath path(a);
        for (int i = 1; i < s.points.size(); ++i) {
            path.lineTo(s.points[i]);
        }
        p.drawPath(path);
        break;
    }
    case Stroke::Kind::Line:
        p.drawLine(a, b);
        break;
    case Stroke::Kind::Rect:
        p.drawRect(QRectF(a, b).normalized());
        break;
    case Stroke::Kind::Ellipse:
        p.drawEllipse(QRectF(a, b).normalized());
        break;
    }
}

void DrawOverlay::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::RightButton) {
        exitOverlay();
        return;
    }
    if (event->button() != Qt::LeftButton) {
        return;
    }
    // Modifiers pick the shape at press time, like ZoomIt.
    Stroke::Kind kind = Stroke::Kind::Pen;
    if (m_tabHeld) {
        kind = Stroke::Kind::Ellipse;
    } else if (event->modifiers() & Qt::ShiftModifier) {
        kind = Stroke::Kind::Line;
    } else if (event->modifiers() & Qt::ControlModifier) {
        kind = Stroke::Kind::Rect;
    }
    m_canvas.begin(kind, m_color, m_width, event->position());
    update();
}

void DrawOverlay::mouseMoveEvent(QMouseEvent *event)
{
    if (m_canvas.isDrawing()) {
        m_canvas.extend(event->position());
        update();
    }
}

void DrawOverlay::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_canvas.commit();
        update();
    }
}

void DrawOverlay::wheelEvent(QWheelEvent *event)
{
    m_width += event->angleDelta().y() > 0 ? 1 : -1;
    m_width = qBound(kMinWidth, m_width, kMaxWidth);
    event->accept();
}

void DrawOverlay::setColor(QColor color)
{
    m_color = color;
}

void DrawOverlay::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Escape:
        exitOverlay();
        return;
    case Qt::Key_Tab:
        m_tabHeld = true;
        return;
    case Qt::Key_E:
        m_canvas.clear();
        update();
        return;
    case Qt::Key_Z:
        if (event->modifiers() & Qt::ControlModifier) {
            m_canvas.undo();
            update();
        }
        return;
    case Qt::Key_R: setColor(Qt::red); return;
    case Qt::Key_G: setColor(QColor(0, 200, 0)); return;
    case Qt::Key_B: setColor(QColor(30, 110, 255)); return;
    case Qt::Key_O: setColor(QColor(255, 140, 0)); return;
    case Qt::Key_Y: setColor(Qt::yellow); return;
    case Qt::Key_P: setColor(QColor(255, 105, 180)); return;
    case Qt::Key_W: setColor(Qt::white); return;
    case Qt::Key_K: setColor(Qt::black); return;
    default:
        QWidget::keyPressEvent(event);
    }
}

void DrawOverlay::keyReleaseEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Tab) {
        m_tabHeld = false;
    }
    QWidget::keyReleaseEvent(event);
}

void DrawOverlay::exitOverlay()
{
    close();
}
