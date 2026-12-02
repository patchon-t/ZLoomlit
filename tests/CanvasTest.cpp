#include "Canvas.h"

#include <cstdio>

static int failures = 0;

static void check(bool ok, const char *what)
{
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) ++failures;
}

int main()
{
    Canvas c;

    c.begin(Stroke::Kind::Pen, Qt::red, 4, QPointF(0, 0));
    c.extend(QPointF(5, 5));
    c.extend(QPointF(10, 0));
    c.commit();
    check(c.strokes().size() == 1, "pen stroke is committed");
    check(c.strokes().first().points.size() == 4, "pen keeps start plus each sample");

    c.begin(Stroke::Kind::Line, Qt::blue, 2, QPointF(1, 1));
    c.extend(QPointF(9, 9));
    c.commit();
    check(c.strokes().size() == 2, "line shape is committed");
    check(c.strokes().last().points.last() == QPointF(9, 9), "shape end point follows extend");

    c.begin(Stroke::Kind::Rect, Qt::green, 2, QPointF(3, 3));
    c.commit();
    check(c.strokes().size() == 2, "zero-size shape from a click is dropped");

    c.undo();
    check(c.strokes().size() == 1, "undo removes the last stroke");
    c.undo();
    c.undo();
    check(c.strokes().isEmpty(), "undo on empty canvas is a no-op");

    c.begin(Stroke::Kind::Pen, Qt::black, 3, QPointF(0, 0));
    c.extend(QPointF(1, 1));
    c.commit();
    c.clear();
    check(c.strokes().isEmpty() && !c.isDrawing(), "clear empties strokes");

    c.extend(QPointF(2, 2));
    check(c.current() == nullptr, "extend with no active stroke is ignored");

    std::printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
