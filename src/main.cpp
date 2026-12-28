/*
 * Copyright (C) 2017 ~ 2018 Deepin Technology Co., Ltd.
 *
 * Author:     kirigaya <kirigaya@mkacg.com>
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "mainwindow.h"
#include "normalwindow.h"
#include <DApplication>
#include <QDebug>
#include <DPlatformWindowHandle>
#include <QApplication>
#include <QCursor>
#include <QScreen>
#include <QWindow>

#include <bernese/window_effects.h>

DWIDGET_USE_NAMESPACE

namespace {

// Wayland 不允许客户端摆放自己的顶层窗口；GXDE 的合成器提供
// org_kde_plasma_shell，gxde-bernese 封装了它的 set_position。
// X11 下仍然直接 move。
void centerWindowOnScreen(QWidget *window)
{
    if (!window) {
        return;
    }

    QScreen *screen = QGuiApplication::screenAt(QCursor::pos());
    if (!screen) {
        screen = QGuiApplication::primaryScreen();
    }
    if (!screen) {
        return;
    }

    const QRect area = screen->availableGeometry();
    if (area.isEmpty()) {
        return;
    }

    const QPoint position = area.center()
            - QPoint(window->width() / 2, window->height() / 2);

    if (QGuiApplication::platformName().toLower().contains(QLatin1String("wayland"))) {
        if (!window->windowHandle()) {
            window->winId();
        }
        if (QWindow *handle = window->windowHandle()) {
            bernese::window_effects::SetWindowPosition(handle, position);
        }
        return;
    }

    window->move(position);
}

}

int main(int argc, char *argv[])
{
    DApplication::loadDXcbPlugin();
    DApplication a(argc, argv);
    a.setApplicationName("gxde-introduction");

#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    a.setAttribute(Qt::AA_ForceRasterWidgets, false);
#endif

    if (!a.setSingleInstance(a.applicationName(), DApplication::UserScope)) {
        qWarning() << QString("There is a %1 running!!").arg(a.applicationName());
        return -1;
    }

    a.setOrganizationName("deepin");
    a.setApplicationVersion(DApplication::buildVersion("1.0"));
    a.loadTranslator();

    MainWindow w;

    if (!DApplication::isWayland()) {
        DPlatformWindowHandle::enableDXcbForWindow(&w, true);
    } else {
        w.setWindowFlag(Qt::FramelessWindowHint);
    }

    w.show();
    centerWindowOnScreen(&w);

    return a.exec();
}
