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

    QAction *draw = menu->addAction(tr("Draw  (Ctrl+2)"));
    connect(draw, &QAction::triggered, this, &TrayController::drawRequested);

    QAction *snip = menu->addAction(tr("Snip  (Ctrl+3)"));
    connect(snip, &QAction::triggered, this, &TrayController::snipRequested);

    QAction *live = menu->addAction(tr("Live zoom  (Ctrl+4)"));
    connect(live, &QAction::triggered, this, &TrayController::liveZoomRequested);

    m_recordAction = menu->addAction(tr("Start recording  (Ctrl+5)"));
    connect(m_recordAction, &QAction::triggered, this, &TrayController::recordToggleRequested);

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
