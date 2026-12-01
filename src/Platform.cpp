#include "Platform.h"

#include <QGuiApplication>

bool isWaylandSession()
{
    return QGuiApplication::platformName().startsWith(QLatin1String("wayland"));
}
