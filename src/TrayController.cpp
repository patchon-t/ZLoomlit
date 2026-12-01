#include "TrayController.h"

#include <QAction>
#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QIcon>
#include <QMenu>
#include <QStandardPaths>
#include <QStyle>
#include <QSystemTrayIcon>
#include <QTextStream>

TrayController::TrayController(QObject *parent) : QObject(parent)
{
    QIcon icon = QIcon::fromTheme(QStringLiteral("zoom-in"));
    if (icon.isNull()) {
        icon = QApplication::style()->standardIcon(QStyle::SP_ComputerIcon);
    }

    auto *menu = new QMenu();
    QAction *zoom = menu->addAction(tr("Static zoom  (Ctrl+1)"));
    connect(zoom, &QAction::triggered, this, &TrayController::staticZoomRequested);

    QAction *draw = menu->addAction(tr("Draw  (Ctrl+2)"));
    connect(draw, &QAction::triggered, this, &TrayController::drawRequested);

    QAction *snip = menu->addAction(tr("Snip  (Ctrl+3)"));
    connect(snip, &QAction::triggered, this, &TrayController::snipRequested);

    QAction *live = menu->addAction(tr("Live zoom  (Ctrl+4)"));
    connect(live, &QAction::triggered, this, &TrayController::liveZoomRequested);

    m_recordAction = menu->addAction(tr("Start recording  (Ctrl+5)"));
    connect(m_recordAction, &QAction::triggered, this, &TrayController::recordToggleRequested);

    menu->addSeparator();
    m_autostartAction = menu->addAction(tr("Start on login"));
    m_autostartAction->setCheckable(true);
    m_autostartAction->setChecked(isAutostartEnabled());
    connect(m_autostartAction, &QAction::toggled, this, [this](bool checked) {
        if (!setAutostartEnabled(checked, QCoreApplication::applicationFilePath())) {
            m_autostartAction->setChecked(!checked);
        }
    });

    menu->addSeparator();
    QAction *quit = menu->addAction(tr("Quit"));
    connect(quit, &QAction::triggered, this, &TrayController::quitRequested);

    m_tray = new QSystemTrayIcon(icon, this);
    m_tray->setContextMenu(menu);
    m_tray->setToolTip(tr("ZLoomlit"));
    connect(m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason r) {
        if (r == QSystemTrayIcon::Trigger) {
            emit staticZoomRequested();
        }
    });
}

void TrayController::show()
{
    m_tray->show();
}

void TrayController::setRecording(bool recording)
{
    if (m_recordAction) {
        m_recordAction->setText(recording ? tr("Stop recording  (Ctrl+5)")
                                          : tr("Start recording  (Ctrl+5)"));
    }
    if (m_tray) {
        m_tray->setToolTip(recording ? tr("ZLoomlit (Recording)") : tr("ZLoomlit"));
    }
}

void TrayController::showMessage(const QString &title, const QString &body)
{
    if (m_tray && QSystemTrayIcon::supportsMessages()) {
        m_tray->showMessage(title, body, QSystemTrayIcon::Information, 3000);
    }
}

QString TrayController::autostartFilePath()
{
    QString configDir = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
    if (configDir.isEmpty()) {
        configDir = QDir::homePath() + QStringLiteral("/.config");
    }
    return QDir(configDir).filePath(QStringLiteral("autostart/zloomlit.desktop"));
}

bool TrayController::isAutostartEnabled()
{
    return QFileInfo::exists(autostartFilePath());
}

QString TrayController::buildDesktopEntry(const QString &execPath)
{
    return QStringLiteral(
               "[Desktop Entry]\n"
               "Type=Application\n"
               "Name=ZLoomlit\n"
               "Comment=Screen zoom, annotation, snip, and recording utility\n"
               "Exec=%1\n"
               "Icon=zoom-in\n"
               "Terminal=false\n"
               "Categories=Utility;Graphics;\n"
               "X-GNOME-Autostart-enabled=true\n")
        .arg(execPath);
}

bool TrayController::setAutostartEnabled(bool enabled, const QString &execPath)
{
    const QString path = autostartFilePath();
    if (!enabled) {
        return !QFile::exists(path) || QFile::remove(path);
    }
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        return false;
    }
    QTextStream out(&file);
    out << buildDesktopEntry(execPath);
    return true;
}
