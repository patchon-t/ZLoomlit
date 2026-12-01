#pragma once

#include <QPixmap>
#include <QPointF>
#include <QRectF>
#include <QWidget>

// Fullscreen region-snip overlay: drag to select, copy to clipboard or save to PNG.
class SnipOverlay : public QWidget
{
    Q_OBJECT
public:
    explicit SnipOverlay(const QPixmap &snapshot, QWidget *parent = nullptr);

signals:
    void snippedToClipboard();
    void snippedToFile(const QString &path);
    void finished();

protected:
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    QRectF currentSelection() const;
    QPixmap croppedSelection() const;
    void copyAndClose();
    void saveAndClose();
    void exitOverlay();

    QPixmap m_snapshot;
    QPointF m_startPos;
    QPointF m_endPos;
    bool m_dragging = false;
    bool m_hasSelection = false;
};
