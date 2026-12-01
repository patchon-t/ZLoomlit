#include "TrayController.h"

#include <QAction>
#include <QApplication>
#include <QIcon>
#include <QMenu>
#include <QStyle>
#include <QSystemTrayIcon>

TrayController::TrayController(QObject *parent) : QObject(parent)
{
    QIcon icon = QIcon::fromTheme(QStringLiteral("zoom-in"));
    if (icon.isNull()) {
        icon = QApplication::style()->standardIcon(QStyle::SP_ComputerIcon);
    }

    auto *menu = new QMenu();
    QAction *zoom = menu->addAction(tr("Static zoom  (Ctrl+1)"));
    connect(zoom, &QAction::triggered, this, &TrayController::staticZoomRequested);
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
