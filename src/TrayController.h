#pragma once

#include <QObject>

class QSystemTrayIcon;

// Tray icon and menu. Emits requests; main() decides what they do.
class TrayController : public QObject
{
    Q_OBJECT
public:
    explicit TrayController(QObject *parent = nullptr);
    void show();

signals:
    void staticZoomRequested();
    void quitRequested();

private:
    QSystemTrayIcon *m_tray = nullptr;
};
