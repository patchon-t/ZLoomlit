#include "AnnotationModel.h"

#include <QImage>
#include <QPainter>

#include <cmath>
#include <cstdio>

static int failures = 0;

static void check(bool ok, const char *what)
{
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) ++failures;
}

static bool near(double a, double b) { return std::fabs(a - b) < 1e-6; }

int main()
{
    check(near(AnnotationModel::clampPenWidth(0.1), AnnotationModel::kMinPenWidth), "clamp pen width min");
    check(near(AnnotationModel::clampPenWidth(999.0), AnnotationModel::kMaxPenWidth), "clamp pen width max");
    check(near(AnnotationModel::clampFontSize(1.0), AnnotationModel::kMinFontSize), "clamp font size min");
    check(near(AnnotationModel::clampFontSize(999.0), AnnotationModel::kMaxFontSize), "clamp font size max");

    check(AnnotationModel::shapeForModifiers(Qt::NoModifier, false) == AnnotationModel::ShapeType::Freehand,
          "no modifier -> freehand");
    check(AnnotationModel::shapeForModifiers(Qt::ShiftModifier, false) == AnnotationModel::ShapeType::Line,
          "shift -> line");
    check(AnnotationModel::shapeForModifiers(Qt::ControlModifier, false) == AnnotationModel::ShapeType::Rect,
          "ctrl -> rect");
    check(AnnotationModel::shapeForModifiers(Qt::NoModifier, true) == AnnotationModel::ShapeType::Ellipse,
          "tab -> ellipse");
    check(AnnotationModel::shapeForModifiers(Qt::ControlModifier | Qt::ShiftModifier, false) ==
              AnnotationModel::ShapeType::Arrow,
          "ctrl+shift -> arrow");

    check(AnnotationModel::colorForKey(Qt::Key_R).has_value(), "R maps to color");
    check(AnnotationModel::colorForKey(Qt::Key_G).has_value(), "G maps to color");
    check(AnnotationModel::colorForKey(Qt::Key_B).has_value(), "B maps to color");
    check(AnnotationModel::colorForKey(Qt::Key_O).has_value(), "O maps to color");
    check(AnnotationModel::colorForKey(Qt::Key_Y).has_value(), "Y maps to color");
    check(AnnotationModel::colorForKey(Qt::Key_P).has_value(), "P maps to color");
    check(!AnnotationModel::colorForKey(Qt::Key_Q).has_value(), "Q has no color");

    AnnotationModel model;
    model.beginStroke(AnnotationModel::ShapeType::Freehand, Qt::red, 4.0, QPointF(10, 10));
    check(model.hasActiveStroke(), "active stroke started");
    model.updateStroke(QPointF(20, 20));
    model.updateStroke(QPointF(30, 30));
    model.commitStroke();
    check(!model.hasActiveStroke(), "stroke committed");
    check(model.itemCount() == 1, "one committed item");
    check(model.items().at(0).stroke.points.size() == 3, "freehand keeps all points");

    model.beginStroke(AnnotationModel::ShapeType::Line, Qt::blue, 5.0, QPointF(0, 0));
    model.updateStroke(QPointF(50, 50));
    model.updateStroke(QPointF(100, 100));
    model.commitStroke();
    check(model.itemCount() == 2, "second committed item");
    check(model.items().at(1).stroke.points.size() == 2, "shape keeps start and end");
    check(model.items().at(1).stroke.points.last() == QPointF(100, 100), "shape updates end point");

    // Paint strokes onto an offscreen QImage to verify rendering doesn't crash.
    QImage img(200, 200, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);
    {
        QPainter painter(&img);
        model.paint(painter, false);
    }
    check(img.pixelColor(100, 100).alpha() > 0, "painted stroke pixels");

    model.beginText(Qt::green, 24.0, QPointF(10, 40));
    check(model.isTyping(), "typing started");
    model.appendText(QStringLiteral("Hi!"));
    model.backspaceText();
    check(model.activeText()->text == QStringLiteral("Hi"), "backspace removes last char");
    model.setActiveTextFontSize(36.0);
    check(near(model.activeText()->fontSize, 36.0), "font size updated");
    model.commitText();
    check(!model.isTyping(), "typing committed");
    check(model.itemCount() == 3, "text added to items");

    model.beginText(Qt::red, 24.0, QPointF(0, 0));
    model.commitText();
    check(model.itemCount() == 3, "empty text not committed");

    check(model.undo() && model.itemCount() == 2, "undo removes last item");
    model.clear();
    check(model.itemCount() == 0, "clear removes all items");
    check(!model.undo(), "undo on empty returns false");

    std::printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
