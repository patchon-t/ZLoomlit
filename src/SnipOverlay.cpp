#include "SnipOverlay.h"
#include "ZoomMath.h"

#include <QClipboard>
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QStandardPaths>

#include <cmath>

SnipOverlay::SnipOverlay(const QPixmap &snapshot, QWidget *parent)
    : QWidget(parent, Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::BypassWindowManagerHint)
    , m_snapshot(snapshot)
{
    setAttribute(Qt::WA_DeleteOnClose);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setCursor(Qt::CrossCursor);
}

void SnipOverlay::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    grabKeyboard();
    setFocus(Qt::ActiveWindowFocusReason);
}

void SnipOverlay::hideEvent(QHideEvent *event)
{
    releaseKeyboard();
    QWidget::hideEvent(event);
}

QRectF SnipOverlay::currentSelection() const
{
    return ZoomMath::normalizedSelection(m_startPos, m_endPos, size());
}

QPixmap SnipOverlay::croppedSelection() const
{
    const QRectF sel = currentSelection();
    if (sel.width() < 2.0 || sel.height() < 2.0 || width() <= 0 || height() <= 0) {
        return {};
    }
    const double sx = static_cast<double>(m_snapshot.width()) / width();
    const double sy = static_cast<double>(m_snapshot.height()) / height();
    const QRect snapRect(static_cast<int>(std::round(sel.x() * sx)),
                         static_cast<int>(std::round(sel.y() * sy)),
                         static_cast<int>(std::round(sel.width() * sx)),
                         static_cast<int>(std::round(sel.height() * sy)));
    return m_snapshot.copy(snapRect.intersected(m_snapshot.rect()));
}

void SnipOverlay::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.drawPixmap(rect(), m_snapshot);

    const QRectF sel = (m_dragging || m_hasSelection) ? currentSelection() : QRectF();
    QPainterPath scrim;
    scrim.addRect(rect());
    if (!sel.isEmpty()) {
        scrim.addRect(sel);
    }
    scrim.setFillRule(Qt::OddEvenFill);
    p.fillPath(scrim, QColor(0, 0, 0, 115));

    if (!sel.isEmpty()) {
        p.setPen(QPen(QColor(0x00, 0x7A, 0xFF), 2));
        p.drawRect(sel);

        const QString dims = QStringLiteral("%1 x %2")
                                 .arg(static_cast<int>(std::round(sel.width())))
                                 .arg(static_cast<int>(std::round(sel.height())));
        const QString hint = m_hasSelection
                                 ? dims + QStringLiteral("  |  Enter: Copy   S: Save PNG   Esc: Cancel")
                                 : dims;
        const QFontMetrics fm(p.font());
        const int padX = 8;
        const int badgeW = fm.horizontalAdvance(hint) + padX * 2;
        const int badgeH = fm.height() + 8;
        const double badgeY = (sel.top() - badgeH - 6 >= 0) ? (sel.top() - badgeH - 6) : (sel.top() + 6);
        const double badgeX = std::clamp(sel.left(), 4.0, std::max(4.0, width() - badgeW - 4.0));
        const QRectF badgeRect(badgeX, badgeY, badgeW, badgeH);
        p.fillRect(badgeRect, QColor(0, 0, 0, 190));
        p.setPen(Qt::white);
        p.drawText(badgeRect, Qt::AlignCenter, hint);
    }
}

void SnipOverlay::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::RightButton) {
        exitOverlay();
        return;
    }
    if (event->button() != Qt::LeftButton) {
        return;
    }
    m_startPos = event->position();
    m_endPos = m_startPos;
    m_dragging = true;
    m_hasSelection = false;
    update();
}

void SnipOverlay::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_dragging) {
        return;
    }
    m_endPos = event->position();
    update();
}

void SnipOverlay::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton || !m_dragging) {
        return;
    }
    m_endPos = event->position();
    m_dragging = false;
    const QRectF sel = currentSelection();
    m_hasSelection = (sel.width() >= 4.0 && sel.height() >= 4.0);
    update();
}

void SnipOverlay::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        exitOverlay();
        return;
    }
    if (!m_hasSelection) {
        QWidget::keyPressEvent(event);
        return;
    }

    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter
        || (event->key() == Qt::Key_C && event->modifiers().testFlag(Qt::ControlModifier))) {
        copyAndClose();
        return;
    }
    if (event->key() == Qt::Key_S) {
        saveAndClose();
        return;
    }
    QWidget::keyPressEvent(event);
}

void SnipOverlay::copyAndClose()
{
    const QPixmap cropped = croppedSelection();
    if (!cropped.isNull()) {
        QGuiApplication::clipboard()->setPixmap(cropped);
        emit snippedToClipboard();
    }
    exitOverlay();
}

void SnipOverlay::saveAndClose()
{
    const QPixmap cropped = croppedSelection();
    if (cropped.isNull()) {
        exitOverlay();
        return;
    }

    hide();
    QString picturesDir = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    if (picturesDir.isEmpty()) {
        picturesDir = QDir::homePath();
    }
    const QString defaultName = QDir(picturesDir).filePath(
        QStringLiteral("ZLoomlit_%1.png").arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"))));

    const QString path = QFileDialog::getSaveFileName(
        nullptr, tr("Save Snip"), defaultName, tr("PNG Images (*.png)"));
    if (!path.isEmpty() && cropped.save(path, "PNG")) {
        emit snippedToFile(path);
    }
    exitOverlay();
}

void SnipOverlay::exitOverlay()
{
    emit finished();
    close();
}
