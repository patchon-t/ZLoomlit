#pragma once

#include <QPixmap>
#include <QWidget>

// Fullscreen static zoom: shows a frozen screenshot magnified around the cursor.
class ZoomOverlay : public QWidget
{
    Q_OBJECT
public:
    // `snapshot` is a frozen capture of `screen`, in device pixels.
    explicit ZoomOverlay(const QPixmap &snapshot, QWidget *parent = nullptr);

signals:
    void finished();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void exitOverlay();

    QPixmap m_snapshot;
    double m_scale = 2.0;
    QPointF m_focus; // in widget coordinates
};
