#pragma once

#include <QColor>
#include <QPointF>
#include <QString>
#include <QVector>

#include <optional>

class QPainter;

// Pure annotation model and renderer in snapshot pixel coordinates.
class AnnotationModel
{
public:
    enum class ShapeType {
        Freehand,
        Line,
        Rect,
        Ellipse,
        Arrow
    };

    enum class BoardMode {
        None,
        Whiteboard,
        Blackboard
    };

    struct Stroke {
        ShapeType type = ShapeType::Freehand;
        QColor color = QColor(0xFF, 0x3B, 0x30);
        double width = 4.0;
        QVector<QPointF> points;
    };

    struct TextItem {
        QPointF pos;
        QString text;
        QColor color = QColor(0xFF, 0x3B, 0x30);
        double fontSize = 28.0;
    };

    struct Item {
        bool isText = false;
        Stroke stroke;
        TextItem text;
    };

    static constexpr double kMinPenWidth = 1.0;
    static constexpr double kMaxPenWidth = 40.0;
    static constexpr double kMinFontSize = 10.0;
    static constexpr double kMaxFontSize = 120.0;

    static double clampPenWidth(double width);
    static double clampFontSize(double size);
    static ShapeType shapeForModifiers(Qt::KeyboardModifiers mods, bool tabHeld);
    static std::optional<QColor> colorForKey(int qtKey);

    void beginStroke(ShapeType type, const QColor &color, double width, const QPointF &startPos);
    void updateStroke(const QPointF &pos);
    void commitStroke();
    bool hasActiveStroke() const { return m_activeStroke.has_value(); }

    void beginText(const QColor &color, double fontSize, const QPointF &pos);
    void appendText(const QString &str);
    void backspaceText();
    void setActiveTextFontSize(double fontSize);
    void commitText();
    void cancelText();
    bool isTyping() const { return m_activeText.has_value(); }
    const std::optional<TextItem> &activeText() const { return m_activeText; }

    bool undo();
    void clear();
    int itemCount() const { return m_items.size(); }
    const QVector<Item> &items() const { return m_items; }

    // Paint all committed items and any active stroke/text in snapshot coords.
    void paint(QPainter &painter, bool drawTextCaret = false) const;

private:
    static void paintStroke(QPainter &painter, const Stroke &stroke);
    static void paintArrow(QPainter &painter, const QPointF &start, const QPointF &end, double width);
    static void paintText(QPainter &painter, const TextItem &item, bool drawCaret);

    QVector<Item> m_items;
    std::optional<Stroke> m_activeStroke;
    std::optional<TextItem> m_activeText;
};
