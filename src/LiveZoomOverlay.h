#pragma once

#include <QPixmap>
#include <QTimer>
#include <QWidget>

// Floating, click-through live magnifier lens that follows the cursor at ~30fps.
class LiveZoomOverlay : public QWidget
{
    Q_OBJECT
public:
    explicit LiveZoomOverlay(QWidget *parent = nullptr);

    void adjustScale(bool zoomIn);
    double scale() const { return m_scale; }

signals:
    void finished();

protected:
    void paintEvent(QPaintEvent *event) override;

private slots:
    void refreshCapture();

private:
    QTimer m_timer;
    QPixmap m_frame;
    double m_scale = 2.0;
    QSize m_lensSize{420, 280};
};
