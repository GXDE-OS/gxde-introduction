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

#include "worker.h"
#include <QDebug>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusVariant>
#include <QJsonDocument>
#include <QProcess>

namespace {

constexpr const char* GXDE_DOCK_SERVICE = "top.gxde.daemon.dock";
constexpr const char* GXDE_DOCK_PATH = "/top/gxde/daemon/dock";
constexpr const char* GXDE_DOCK_INTERFACE = "top.gxde.daemon.dock";
constexpr const char* LEGACY_DOCK_SERVICE = "com.deepin.dde.daemon.Dock";
constexpr const char* LEGACY_DOCK_PATH = "/com/deepin/dde/daemon/Dock";
constexpr const char* LEGACY_DOCK_INTERFACE = "com.deepin.dde.daemon.Dock";

bool gxdeDockAvailable()
{
    QDBusConnectionInterface* bus = QDBusConnection::sessionBus().interface();
    if (!bus) {
        return false;
    }

    const QString service = QString::fromLatin1(GXDE_DOCK_SERVICE);
    return bus->isServiceRegistered(service).value() ||
            bus->activatableServiceNames().value().contains(service);
}

QDBusInterface* createDockInterface(QObject* parent)
{
    const bool gxdeDock = gxdeDockAvailable();
    return new QDBusInterface(
            QString::fromLatin1(gxdeDock ? GXDE_DOCK_SERVICE : LEGACY_DOCK_SERVICE),
            QString::fromLatin1(gxdeDock ? GXDE_DOCK_PATH : LEGACY_DOCK_PATH),
            QString::fromLatin1(gxdeDock ? GXDE_DOCK_INTERFACE : LEGACY_DOCK_INTERFACE),
            QDBusConnection::sessionBus(), parent);
}

}

Worker *Worker::Instance()
{
    static Worker * instance = new Worker;
    return instance;
}

void Worker::setDesktopMode(Model::DesktopMode mode)
{
    QStringList args;
    switch (mode) {
    case Model::EfficientMode:
        args << "--print-reply"
             << "--dest=com.deepin.dde.daemon.Launcher"
             << "/com/deepin/dde/daemon/Launcher"
             << "org.freedesktop.DBus.Properties.Set"
             << "string:com.deepin.dde.daemon.Launcher"
             << "string:Fullscreen"
             << "variant:boolean:false";
        break;
    case Model::FashionMode:
        args << "--print-reply"
             << "--dest=com.deepin.dde.daemon.Launcher"
             << "/com/deepin/dde/daemon/Launcher"
             << "org.freedesktop.DBus.Properties.Set"
             << "string:com.deepin.dde.daemon.Launcher"
             << "string:Fullscreen"
             << "variant:boolean:true";
        break;
    default:
        break;
    }

    QProcess::startDetached("dbus-send", args);

    QDBusMessage setDockMode = QDBusMessage::createMethodCall(
            m_dockInter->service(), m_dockInter->path(),
            QStringLiteral("org.freedesktop.DBus.Properties"),
            QStringLiteral("Set"));
    setDockMode << m_dockInter->interface()
                << QStringLiteral("DisplayMode")
                << QVariant::fromValue(QDBusVariant(QVariant(static_cast<int>(mode))));
    QDBusConnection::sessionBus().asyncCall(setDockMode);
}

void Worker::setWMMode(Model::WMType type)
{
    if (m_model->wmType() != type) {
        m_wmInter->RequestSwitchWM();
    }
}

void Worker::setIcon(const IconStruct &icon)
{
    m_iconInter->Set("icon", icon.Id);
}

void Worker::onWMChanged(const QString &wm)
{
    m_model->setWmType(wm == "deepin wm" ? Model::WM_3D : Model::WM_2D);
}

void Worker::onDisplayModeChanged(int mode)
{
    m_model->setDesktopMode((Model::DesktopMode)mode);
}

void Worker::onDockPropertiesChanged(const QString &interfaceName,
                                     const QVariantMap &changedProperties,
                                     const QStringList &invalidatedProperties)
{
    Q_UNUSED(invalidatedProperties);
    if (interfaceName != m_dockInter->interface()) {
        return;
    }

    const auto mode = changedProperties.constFind(QStringLiteral("DisplayMode"));
    if (mode != changedProperties.constEnd()) {
        onDisplayModeChanged(mode->toInt());
    }
}

void Worker::onIconRefreshed(const QString &name)
{
    if (name == "icon") {
        QDBusPendingReply<QString> icon = m_iconInter->List("icon");
        QDBusPendingCallWatcher* watcher = new QDBusPendingCallWatcher(icon, this);
        connect(watcher, &QDBusPendingCallWatcher::finished, this, [=] (QDBusPendingCallWatcher *w) {
            if (w->isError()) {
                qDebug() << w->error().message();
            } else {
               QDBusPendingReply<QString> reply = *w;
               onIconListChanged(reply.value());
            }

            watcher->deleteLater();
        });
    }
}

void Worker::onIconListChanged(const QString &value)
{
    const QJsonArray &array = QJsonDocument::fromJson(value.toUtf8()).array();

    QStringList currentIconIdList;
    for (const QJsonValue &value : array) {
        QDBusPendingReply<QString> icon = m_iconInter->Thumbnail("icon", value.toObject()["Id"].toString());
        const QJsonObject &obj = value.toObject();

        currentIconIdList << obj["Id"].toString();

        QDBusPendingCallWatcher* watcher = new QDBusPendingCallWatcher(icon, this);
        watcher->setProperty("Json", obj);
        connect(watcher, &QDBusPendingCallWatcher::finished, this, &Worker::onIconPixmapFinished);
    }

    for (const IconStruct &icon : m_model->iconList()) {
        if (!currentIconIdList.contains(icon.Id)) {
            m_model->removeIcon(icon);
        }
    }
}

void Worker::onIconPixmapFinished(QDBusPendingCallWatcher *w)
{
    QDBusPendingReply<QString> reply = *w;
    if (!reply.isError()) {
        QJsonObject obj = w->property("Json").toJsonObject();
        obj["Pixmap"] = reply.value();
        m_model->addIcon(IconStruct::fromJson(obj));
    }
    w->deleteLater();
}

Worker::Worker(QObject *parent)
    : QObject(parent)
    , m_model(Model::Instance())
    , m_iconInter(new Icon("com.deepin.daemon.Appearance",
                           "/com/deepin/daemon/Appearance",
                           QDBusConnection::sessionBus(), this))
    , m_wmInter(new WMSwitcher("com.deepin.WMSwitcher",
                               "/com/deepin/WMSwitcher",
                               QDBusConnection::sessionBus(), this))
    , m_dockInter(createDockInterface(this))
{
    connect(m_iconInter, &Icon::Refreshed, this, &Worker::onIconRefreshed);
    connect(m_iconInter, &Icon::IconThemeChanged, m_model, &Model::setCurrentIcon);
    connect(m_wmInter, &WMSwitcher::WMChanged, this, &Worker::onWMChanged);
    QDBusConnection::sessionBus().connect(
            m_dockInter->service(), m_dockInter->path(),
            QStringLiteral("org.freedesktop.DBus.Properties"),
            QStringLiteral("PropertiesChanged"), this,
            SLOT(onDockPropertiesChanged(QString,QVariantMap,QStringList)));

    m_iconInter->setSync(false);
    m_wmInter->setSync(false);

    m_model->setCurrentIcon(m_iconInter->iconTheme());

    onWMChanged(m_wmInter->CurrentWM());
    const QVariant displayMode = m_dockInter->property("DisplayMode");
    if (displayMode.isValid()) {
        onDisplayModeChanged(displayMode.toInt());
    }

    onIconRefreshed("icon");
}
