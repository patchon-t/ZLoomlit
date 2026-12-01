#include "AnnotationModel.h"

#include <QFont>
#include <QFontMetricsF>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPolygonF>
#include <QRectF>

#include <algorithm>
#include <cmath>

double AnnotationModel::clampPenWidth(double width)
{
    return std::clamp(width, kMinPenWidth, kMaxPenWidth);
}

double AnnotationModel::clampFontSize(double size)
{
    return std::clamp(size, kMinFontSize, kMaxFontSize);
}

AnnotationModel::ShapeType AnnotationModel::shapeForModifiers(Qt::KeyboardModifiers mods, bool tabHeld)
{
    const bool shift = mods.testFlag(Qt::ShiftModifier);
    const bool ctrl = mods.testFlag(Qt::ControlModifier);
    if (ctrl && shift) {
        return ShapeType::Arrow;
    }
    if (tabHeld) {
        return ShapeType::Ellipse;
    }
    if (ctrl) {
        return ShapeType::Rect;
    }
    if (shift) {
        return ShapeType::Line;
    }
    return ShapeType::Freehand;
}

std::optional<QColor> AnnotationModel::colorForKey(int qtKey)
{
    switch (qtKey) {
    case Qt::Key_R:
        return QColor(0xFF, 0x3B, 0x30); // Red
    case Qt::Key_G:
        return QColor(0x34, 0xC7, 0x59); // Green
    case Qt::Key_B:
        return QColor(0x00, 0x7A, 0xFF); // Blue
    case Qt::Key_O:
        return QColor(0xFF, 0x95, 0x00); // Orange
    case Qt::Key_Y:
        return QColor(0xFF, 0xCC, 0x00); // Yellow
    case Qt::Key_P:
        return QColor(0xFF, 0x2D, 0x55); // Pink
    default:
        return std::nullopt;
    }
}

void AnnotationModel::beginStroke(ShapeType type, const QColor &color, double width, const QPointF &startPos)
{
    Stroke stroke;
    stroke.type = type;
    stroke.color = color;
    stroke.width = clampPenWidth(width);
    stroke.points.append(startPos);
    if (type != ShapeType::Freehand) {
        stroke.points.append(startPos);
    }
    m_activeStroke = std::move(stroke);
}

void AnnotationModel::updateStroke(const QPointF &pos)
{
    if (!m_activeStroke) {
        return;
    }
    if (m_activeStroke->type == ShapeType::Freehand) {
        if (m_activeStroke->points.isEmpty() || m_activeStroke->points.last() != pos) {
            m_activeStroke->points.append(pos);
        }
    } else if (m_activeStroke->points.size() >= 2) {
        m_activeStroke->points[1] = pos;
    }
}

void AnnotationModel::commitStroke()
{
    if (!m_activeStroke) {
        return;
    }
    if (!m_activeStroke->points.isEmpty()) {
        Item item;
        item.isText = false;
        item.stroke = std::move(*m_activeStroke);
        m_items.append(std::move(item));
    }
    m_activeStroke.reset();
}

void AnnotationModel::beginText(const QColor &color, double fontSize, const QPointF &pos)
{
    if (m_activeText) {
        commitText();
    }
    TextItem text;
    text.pos = pos;
    text.color = color;
    text.fontSize = clampFontSize(fontSize);
    m_activeText = std::move(text);
}

void AnnotationModel::appendText(const QString &str)
{
    if (!m_activeText || str.isEmpty()) {
        return;
    }
    m_activeText->text.append(str);
}

void AnnotationModel::backspaceText()
{
    if (!m_activeText || m_activeText->text.isEmpty()) {
        return;
    }
    m_activeText->text.chop(1);
}

void AnnotationModel::setActiveTextFontSize(double fontSize)
{
    if (m_activeText) {
        m_activeText->fontSize = clampFontSize(fontSize);
    }
}

void AnnotationModel::commitText()
{
    if (!m_activeText) {
        return;
    }
    if (!m_activeText->text.isEmpty()) {
        Item item;
        item.isText = true;
        item.text = std::move(*m_activeText);
        m_items.append(std::move(item));
    }
    m_activeText.reset();
}

void AnnotationModel::cancelText()
{
    m_activeText.reset();
}

bool AnnotationModel::undo()
{
    if (m_items.isEmpty()) {
        return false;
    }
    m_items.removeLast();
    return true;
}

void AnnotationModel::clear()
{
    m_items.clear();
    m_activeStroke.reset();
    m_activeText.reset();
}

void AnnotationModel::paint(QPainter &painter, bool drawTextCaret) const
{
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);

    for (const Item &item : m_items) {
        if (item.isText) {
            paintText(painter, item.text, false);
        } else {
            paintStroke(painter, item.stroke);
        }
    }
    if (m_activeStroke) {
        paintStroke(painter, *m_activeStroke);
    }
    if (m_activeText) {
        paintText(painter, *m_activeText, drawTextCaret);
    }

    painter.restore();
}

void AnnotationModel::paintStroke(QPainter &painter, const Stroke &stroke)
{
    if (stroke.points.isEmpty()) {
        return;
    }

    QPen pen(stroke.color, stroke.width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);

    switch (stroke.type) {
    case ShapeType::Freehand:
        if (stroke.points.size() == 1) {
            painter.drawPoint(stroke.points.first());
        } else {
            QPainterPath path(stroke.points.first());
            for (int i = 1; i < stroke.points.size(); ++i) {
                path.lineTo(stroke.points.at(i));
            }
            painter.drawPath(path);
        }
        break;
    case ShapeType::Line:
        if (stroke.points.size() >= 2) {
            painter.drawLine(stroke.points.first(), stroke.points.last());
        }
        break;
    case ShapeType::Rect:
        if (stroke.points.size() >= 2) {
            painter.drawRect(QRectF(stroke.points.first(), stroke.points.last()).normalized());
        }
        break;
    case ShapeType::Ellipse:
        if (stroke.points.size() >= 2) {
            painter.drawEllipse(QRectF(stroke.points.first(), stroke.points.last()).normalized());
        }
        break;
    case ShapeType::Arrow:
        if (stroke.points.size() >= 2) {
            paintArrow(painter, stroke.points.first(), stroke.points.last(), stroke.width);
        }
        break;
    }
}

void AnnotationModel::paintArrow(QPainter &painter, const QPointF &start, const QPointF &end, double width)
{
    painter.drawLine(start, end);

    const double dx = end.x() - start.x();
    const double dy = end.y() - start.y();
    const double len = std::hypot(dx, dy);
    if (len < 1e-3) {
        return;
    }

    const double headLen = std::clamp(width * 4.0, 12.0, len * 0.5);
    const double angle = std::atan2(dy, dx);
    constexpr double kArrowSpread = 0.45; // ~26 degrees

    const QPointF p1(end.x() - headLen * std::cos(angle - kArrowSpread),
                     end.y() - headLen * std::sin(angle - kArrowSpread));
    const QPointF p2(end.x() - headLen * std::cos(angle + kArrowSpread),
                     end.y() - headLen * std::sin(angle + kArrowSpread));

    painter.save();
    painter.setBrush(painter.pen().color());
    painter.drawPolygon(QPolygonF({end, p1, p2}));
    painter.restore();
}

void AnnotationModel::paintText(QPainter &painter, const TextItem &item, bool drawCaret)
{
    QFont font;
    font.setPixelSize(static_cast<int>(std::round(item.fontSize)));
    font.setBold(true);
    painter.setFont(font);
    painter.setPen(item.color);

    const QFontMetricsF fm(font);
    const QStringList lines = item.text.split(QLatin1Char('\n'));
    const double lineHeight = fm.height();

    for (int i = 0; i < lines.size(); ++i) {
        const QPointF baseline(item.pos.x(), item.pos.y() + i * lineHeight);
        painter.drawText(baseline, lines.at(i));
    }

    if (drawCaret) {
        const int lastIdx = lines.size() - 1;
        const double caretX = item.pos.x() + fm.horizontalAdvance(lines.at(lastIdx));
        const double baselineY = item.pos.y() + lastIdx * lineHeight;
        painter.drawLine(QPointF(caretX + 1.0, baselineY - fm.ascent()),
                         QPointF(caretX + 1.0, baselineY + fm.descent()));
    }
}
