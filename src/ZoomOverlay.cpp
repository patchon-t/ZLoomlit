#include "ZoomOverlay.h"
#include "ZoomMath.h"

#include <QCursor>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>

ZoomOverlay::ZoomOverlay(const QPixmap &snapshot, bool startInDrawMode, QWidget *parent)
    : QWidget(parent, Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::BypassWindowManagerHint)
    , m_snapshot(snapshot)
    , m_scale(startInDrawMode ? 1.0 : 2.0)
    , m_drawMode(startInDrawMode)
{
    setAttribute(Qt::WA_DeleteOnClose);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    m_focus = mapFromGlobal(QCursor::pos());
    updateCursor();
}

void ZoomOverlay::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    grabKeyboard();
    setFocus(Qt::ActiveWindowFocusReason);
}

void ZoomOverlay::hideEvent(QHideEvent *event)
{
    releaseKeyboard();
    QWidget::hideEvent(event);
}

QRectF ZoomOverlay::currentVisibleRect() const
{
    const QPointF focusInSnap = ZoomMath::focusToSnapshot(m_focus, size(), m_snapshot.size());
    return ZoomMath::visibleRect(m_snapshot.size(), m_scale, focusInSnap);
}

void ZoomOverlay::updateCursor()
{
    if (!m_drawMode) {
        setCursor(Qt::BlankCursor);
        return;
    }
    if (m_annotations.isTyping()) {
        setCursor(Qt::IBeamCursor);
        return;
    }

    const int pixSize = 32;
    QPixmap pm(pixSize, pixSize);
    pm.fill(Qt::transparent);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    const double r = std::clamp(m_penWidth / 2.0, 2.5, 12.0);
    const QPointF center(pixSize / 2.0, pixSize / 2.0);
    p.setPen(QPen(Qt::white, 1.5));
    p.setBrush(m_penColor);
    p.drawEllipse(center, r, r);

    setCursor(QCursor(pm));
}

void ZoomOverlay::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);

    const QRectF src = currentVisibleRect();
    switch (m_boardMode) {
    case AnnotationModel::BoardMode::Whiteboard:
        p.fillRect(rect(), Qt::white);
        break;
    case AnnotationModel::BoardMode::Blackboard:
        p.fillRect(rect(), Qt::black);
        break;
    case AnnotationModel::BoardMode::None:
        p.drawPixmap(rect(), m_snapshot, src);
        break;
    }

    if (src.width() > 0.0 && src.height() > 0.0) {
        p.save();
        p.scale(rect().width() / src.width(), rect().height() / src.height());
        p.translate(-src.topLeft());
        m_annotations.paint(p, m_annotations.isTyping());
        p.restore();
    }
}

void ZoomOverlay::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_drawMode) {
        m_focus = event->position();
        update();
        return;
    }
    if (m_annotations.hasActiveStroke()) {
        const QPointF snapPos = ZoomMath::widgetToSnapshot(event->position(), size(), currentVisibleRect());
        m_annotations.updateStroke(snapPos);
        update();
    }
}

void ZoomOverlay::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::RightButton) {
        m_annotations.commitText();
        exitOverlay();
        return;
    }
    if (event->button() != Qt::LeftButton) {
        return;
    }

    if (m_annotations.isTyping()) {
        m_annotations.commitText();
        updateCursor();
        update();
        return;
    }

    if (!m_drawMode) {
        m_drawMode = true;
        updateCursor();
    }

    const QPointF snapPos = ZoomMath::widgetToSnapshot(event->position(), size(), currentVisibleRect());
    const auto shape = AnnotationModel::shapeForModifiers(event->modifiers(), m_tabHeld);
    m_annotations.beginStroke(shape, m_penColor, m_penWidth, snapPos);
    update();
}

void ZoomOverlay::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && m_annotations.hasActiveStroke()) {
        m_annotations.commitStroke();
        update();
    }
}

void ZoomOverlay::wheelEvent(QWheelEvent *event)
{
    const bool up = event->angleDelta().y() > 0;
    if (m_annotations.isTyping()) {
        m_fontSize = AnnotationModel::clampFontSize(m_fontSize + (up ? 2.0 : -2.0));
        m_annotations.setActiveTextFontSize(m_fontSize);
        update();
        event->accept();
        return;
    }

    if (m_drawMode && event->modifiers().testFlag(Qt::ControlModifier)) {
        m_penWidth = AnnotationModel::clampPenWidth(m_penWidth + (up ? 1.5 : -1.5));
        updateCursor();
        update();
        event->accept();
        return;
    }

    if (!m_drawMode) {
        m_scale = ZoomMath::stepScale(m_scale, up);
        update();
        event->accept();
    }
}

void ZoomOverlay::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Tab) {
        m_tabHeld = true;
        return;
    }

    if (m_annotations.isTyping()) {
        switch (event->key()) {
        case Qt::Key_Escape:
            m_annotations.commitText();
            updateCursor();
            update();
            return;
        case Qt::Key_Return:
        case Qt::Key_Enter:
            if (event->modifiers().testFlag(Qt::ShiftModifier)) {
                m_annotations.appendText(QStringLiteral("\n"));
            } else {
                m_annotations.commitText();
                updateCursor();
            }
            update();
            return;
        case Qt::Key_Backspace:
            m_annotations.backspaceText();
            update();
            return;
        case Qt::Key_Up:
        case Qt::Key_Down: {
            const bool up = event->key() == Qt::Key_Up;
            m_fontSize = AnnotationModel::clampFontSize(m_fontSize + (up ? 2.0 : -2.0));
            m_annotations.setActiveTextFontSize(m_fontSize);
            update();
            return;
        }
        default:
            if (!event->text().isEmpty() && !event->modifiers().testFlag(Qt::ControlModifier)) {
                m_annotations.appendText(event->text());
                update();
                return;
            }
            QWidget::keyPressEvent(event);
            return;
        }
    }

    if (event->key() == Qt::Key_Escape) {
        exitOverlay();
        return;
    }

    if (event->key() == Qt::Key_Up || event->key() == Qt::Key_Down) {
        const bool up = event->key() == Qt::Key_Up;
        if (m_drawMode && event->modifiers().testFlag(Qt::ControlModifier)) {
            m_penWidth = AnnotationModel::clampPenWidth(m_penWidth + (up ? 1.5 : -1.5));
            updateCursor();
            update();
        } else if (!m_drawMode) {
            m_scale = ZoomMath::stepScale(m_scale, up);
            update();
        }
        return;
    }

    if (event->key() == Qt::Key_Z && event->modifiers().testFlag(Qt::ControlModifier)) {
        if (m_annotations.undo()) {
            update();
        }
        return;
    }

    if (m_drawMode && !event->modifiers().testFlag(Qt::ControlModifier)) {
        if (auto color = AnnotationModel::colorForKey(event->key())) {
            m_penColor = *color;
            updateCursor();
            return;
        }
        switch (event->key()) {
        case Qt::Key_E:
            m_annotations.clear();
            update();
            return;
        case Qt::Key_W:
            m_boardMode = (m_boardMode == AnnotationModel::BoardMode::Whiteboard)
                              ? AnnotationModel::BoardMode::None
                              : AnnotationModel::BoardMode::Whiteboard;
            update();
            return;
        case Qt::Key_K:
            m_boardMode = (m_boardMode == AnnotationModel::BoardMode::Blackboard)
                              ? AnnotationModel::BoardMode::None
                              : AnnotationModel::BoardMode::Blackboard;
            update();
            return;
        case Qt::Key_T: {
            const QPointF cursorInWidget = mapFromGlobal(QCursor::pos());
            const QPointF snapPos = ZoomMath::widgetToSnapshot(cursorInWidget, size(), currentVisibleRect());
            m_annotations.beginText(m_penColor, m_fontSize, snapPos);
            updateCursor();
            update();
            return;
        }
        default:
            break;
        }
    }

    QWidget::keyPressEvent(event);
}

void ZoomOverlay::keyReleaseEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Tab) {
        m_tabHeld = false;
        return;
    }
    QWidget::keyReleaseEvent(event);
}

bool ZoomOverlay::focusNextPrevChild(bool)
{
    // Keep Tab key events for ellipse drawing instead of widget focus cycling.
    return false;
}

void ZoomOverlay::exitOverlay()
{
    emit finished();
    close();
}
