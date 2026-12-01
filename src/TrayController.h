#pragma once

#include <QObject>
#include <QString>

class QAction;
class QSystemTrayIcon;

// Tray icon and menu. Emits requests; main() decides what they do.
class TrayController : public QObject
{
    Q_OBJECT
public:
    explicit TrayController(QObject *parent = nullptr);
    void show();
    void setRecording(bool recording);
    void showMessage(const QString &title, const QString &body);

    static QString autostartFilePath();
    static bool isAutostartEnabled();
    static bool setAutostartEnabled(bool enabled, const QString &execPath);
    static QString buildDesktopEntry(const QString &execPath);

signals:
    void staticZoomRequested();
    void drawRequested();
    void snipRequested();
    void liveZoomRequested();
    void recordToggleRequested();
    void quitRequested();

private:
    QSystemTrayIcon *m_tray = nullptr;
    QAction *m_recordAction = nullptr;
    QAction *m_autostartAction = nullptr;
};
