#pragma once

#include "AnnotationModel.h"

#include <QColor>
#include <QPixmap>
#include <QWidget>

// Fullscreen static zoom & annotation overlay: shows a frozen screenshot
// magnified around the cursor, with ZoomIt-style drawing and text annotations.
class ZoomOverlay : public QWidget
{
    Q_OBJECT
public:
    // `snapshot` is a frozen capture of `screen`, in device pixels.
    explicit ZoomOverlay(const QPixmap &snapshot, bool startInDrawMode = false, QWidget *parent = nullptr);

signals:
    void finished();

protected:
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    bool focusNextPrevChild(bool next) override;

private:
    QRectF currentVisibleRect() const;
    void updateCursor();
    void exitOverlay();

    QPixmap m_snapshot;
    double m_scale = 2.0;
    QPointF m_focus; // in widget coordinates
    bool m_drawMode = false;
    bool m_tabHeld = false;
    QColor m_penColor = QColor(0xFF, 0x3B, 0x30);
    double m_penWidth = 4.0;
    double m_fontSize = 28.0;
    AnnotationModel::BoardMode m_boardMode = AnnotationModel::BoardMode::None;
    AnnotationModel m_annotations;
};
