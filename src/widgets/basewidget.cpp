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

#include "basewidget.h"
#include <DHiDPIHelper>
#include <QDebug>

DWIDGET_USE_NAMESPACE

BaseWidget::BaseWidget(QWidget *parent)
    : QFrame(parent)
    , m_layout(new QVBoxLayout(this))
    , m_title(new QLabel(this))
    , m_borderWidget(new BorderWidget(this))
{
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(0);

    m_layout->addWidget(m_borderWidget, 0, Qt::AlignCenter);
    m_layout->addSpacing(5);
    m_layout->addWidget(m_title, 0, Qt::AlignCenter);

    setLayout(m_layout);
}

void BaseWidget::setPixmap(const QString &url) {
    // loadNxPixmap 用 QGuiApplication::devicePixelRatio()，Wayland 分数缩放下
    // 可能与 widget 的 devicePixelRatioF() 不一致；统一到 widget 的 DPR，
    // 使后续按 devicePixelRatioF() 计算的逻辑尺寸和绘制区域正确。
    const QPixmap loaded = DHiDPIHelper::loadNxPixmap(url);
    const QSize logicalSize = loaded.size() / loaded.devicePixelRatio();
    const qreal dpr = devicePixelRatioF();
    QPixmap pixmap = loaded.scaled(logicalSize * dpr, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    pixmap.setDevicePixelRatio(dpr);
    setPixmap(pixmap);
}

void BaseWidget::setPixmap(const QPixmap &pixmap)
{
    m_borderWidget->setFixedSize(pixmap.size() / pixmap.devicePixelRatio() + QSize(10, 10));
    m_borderWidget->setPixmap(pixmap);

    setFixedWidth(m_borderWidget->width());
}

void BaseWidget::setTitle(const QString &title)
{
    m_title->setText(title);
}

void BaseWidget::setChecked(bool checked)
{
    m_borderWidget->setChecked(checked);
}

void BaseWidget::mouseReleaseEvent(QMouseEvent *event)
{
    QFrame::mouseReleaseEvent(event);

    emit clicked();
}
