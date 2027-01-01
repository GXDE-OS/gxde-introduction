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

#include "dapplication.h"
#include "normalmodule.h"
#include "../widgets/navigationbutton.h"
#include "desktopmodemodule.h"
#include "iconmodule.h"
#include "wmmodemodule.h"
#include "support.h"
#include "about.h"
#include "photoslide.h"
#include "../widgets/bottomnavigation.h"

NormalModule::NormalModule(QWidget *parent)
    : QWidget(parent)
    , m_leftNavigationLayout(new QVBoxLayout)
    , m_contentArea(new QWidget)
    , m_buttonGrp(new QButtonGroup)
    , m_currentWidget(nullptr)
    , m_lastWidget(nullptr)
    , m_currentAni(new QPropertyAnimation(this))
    , m_lastAni(new QPropertyAnimation(this))
    , m_wmSwitcher(new WMSwitcher("com.deepin.WMSwitcher", "/com/deepin/WMSwitcher", QDBusConnection::sessionBus(), this))
    , m_index(-1)
{
    QHBoxLayout *layout = new QHBoxLayout;
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_leftNavigationLayout->setContentsMargins(0, 0, 0, 0);
    m_leftNavigationLayout->setSpacing(10);

    m_contentArea->setObjectName("ContentArea");

    QLabel *logo = new QLabel(this);
    QIcon::setThemeName("hicolor");
    const qreal dpr = qApp->devicePixelRatio();
    QPixmap pixmap = QIcon::fromTheme("gxde-introduction", QIcon(":/resources/gxde-introduction.svg")).pixmap(QSize(24, 24) * dpr);
    pixmap.setDevicePixelRatio(dpr);
    logo->setPixmap(pixmap);
    logo->move(rect().topLeft() + QPoint(12, 8));
    logo->show();

    QWidget *content = m_contentArea;
    content->setObjectName("ContentArea");
    content->setFixedWidth(580);

    QWidget *leftWidget = new QWidget;
    leftWidget->setObjectName("LeftWidget");
    leftWidget->setLayout(m_leftNavigationLayout);
    leftWidget->setStyleSheet("#LeftWidget {"
                              "border: solid #eee;"
                              "border-right-width: 1px;"
                              "}"
                              ""
                              "#LeftWidget > QPushButton {"
                              "margin: 0;"
                              "text-align: left;"
                              "padding: 0px 15px;"
                              "border: none;"
                              "}"
                              ""
                              "#LeftWidget > QPushButton:checked {"
                              "color: #2ca7f8;"
                              "font-weight: 500;"
                              "background-color: rgba(44, 167, 248, 0.15);"
                              "border: 1px solid rgba(44, 167, 248, .1);"
                              "border-left: none;"
                              "border-right: none;"
                              "}");

    layout->addWidget(leftWidget);
    layout->addWidget(content);

    // bottom navigation
    BottomNavigation *bottomNavigation = new BottomNavigation;

    QLabel *titleLabel = new QLabel;
    titleLabel->setStyleSheet("font-size: 20px;"
                              "font-weight: medium;");

    QVBoxLayout *mainLayout = new QVBoxLayout;
    mainLayout->setSpacing(0);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->addSpacing(15);
    mainLayout->addWidget(titleLabel, 0, Qt::AlignCenter);
    mainLayout->addLayout(layout);
    mainLayout->addWidget(bottomNavigation);

    setLayout(mainLayout);

    setFixedSize(700, 450);
    content->setFixedWidth(580);
    content->setFixedHeight(363);

    int moduleCount = 0;
    bool allow_switch_wm = m_wmSwitcher->AllowSwitch() && !DApplication::isWayland();

    // slide button
    NavigationButton *slideBtn = new NavigationButton;
    m_buttonMap[slideBtn] = ++moduleCount;
    slideBtn->setText(tr("Introduction"));
    m_titleMap[slideBtn] = tr("Welcome");
    m_buttonGrp->addButton(slideBtn);
    PhotoSlide *slideModule = new PhotoSlide(m_contentArea);
    slideModule->hide();
    slideModule->start(false, false, 2000);
    m_modules[moduleCount] = slideModule;

    // desktop button
    NavigationButton * desktopBtn = new NavigationButton;
    m_buttonMap[desktopBtn] = ++moduleCount;
    desktopBtn->setText(tr("Desktop mode"));
    m_titleMap[desktopBtn] = tr("Please select desktop mode");
    m_buttonGrp->addButton(desktopBtn);
    DesktopModeModule *desktopModeModule = new DesktopModeModule(m_contentArea);
    desktopModeModule->hide();
    m_modules[moduleCount] = desktopModeModule;

    // icon button
    NavigationButton * iconBtn = new NavigationButton;
    m_buttonMap[iconBtn]    = ++moduleCount;
    iconBtn->setText(tr("Icon theme"));
    m_titleMap[iconBtn] = tr("Please select icon theme");
    m_buttonGrp->addButton(iconBtn);
    IconModule *iconModule = new IconModule(m_contentArea);
    iconModule->hide();
    m_modules[moduleCount] = iconModule;

    // wm button
    NavigationButton * wmBtn = nullptr;
    if (allow_switch_wm) {
        wmBtn = new NavigationButton;
        m_buttonMap[wmBtn]      = ++moduleCount;
        wmBtn->setText(tr("Window effect"));
        m_titleMap[wmBtn] = tr("Please select to enable window effect or not");
        m_buttonGrp->addButton(wmBtn);
        WMModeModule *wmModeModule = new WMModeModule(m_contentArea);
        wmModeModule->hide();
        m_modules[moduleCount] = wmModeModule;
    }

#ifndef PROFESSIONAL
    // support button
    NavigationButton * supportBtn = new NavigationButton;
    m_buttonMap[supportBtn] = ++moduleCount;
    supportBtn->setText(tr("Get Support"));
    m_titleMap[supportBtn] = tr("Get Support");
    m_buttonGrp->addButton(supportBtn);
    Support *support = new Support(m_contentArea);
    support->hide();
    m_modules[moduleCount] = support;
#endif

    // about button
    NavigationButton * aboutBtn = new NavigationButton;
    m_buttonMap[aboutBtn]   = ++moduleCount;
    aboutBtn->setText(tr("About us"));
    m_titleMap[aboutBtn] = tr("About us");
    m_buttonGrp->addButton(aboutBtn);
    About *about = new About(m_contentArea);
    about->hide();
    m_modules[moduleCount] = about;

    slideBtn->setChecked(true);
    titleLabel->setText(m_titleMap[slideBtn]);

    m_buttonGrp->setExclusive(true);

    m_leftNavigationLayout->addStretch();

    for (QWidget * w : m_buttonGrp->buttons()) {
        w->setFixedSize(120, 30);
        m_leftNavigationLayout->addWidget(w, 0, Qt::AlignLeft | Qt::AlignVCenter);
        w->installEventFilter(this);
    }

    m_leftNavigationLayout->addStretch();

    connect(m_buttonGrp, static_cast<void (QButtonGroup::*)(QAbstractButton *)>(&QButtonGroup::buttonClicked), this, [=] (QAbstractButton *btn) {
        updateCurrentWidget(m_buttonMap[btn]);
        titleLabel->setText(m_titleMap[btn]);
    });

    connect(m_currentAni, &QPropertyAnimation::finished, this, &NormalModule::onSlideFinished);

    updateCurrentWidget(m_buttonMap[slideBtn]);
}

void NormalModule::onSlideFinished()
{
    // 页面 widget 常驻于 m_modules 中重复使用，动画结束后仅隐藏旧页面，
    // 不可 delete，否则 m_modules 中对应条目将成为悬空指针并在下次切换时崩溃
    if (m_lastWidget) {
        m_lastWidget->hide();
        m_lastWidget = nullptr;
    }
}

bool NormalModule::eventFilter(QObject *watched, QEvent *event)
{
    if (qobject_cast<NavigationButton*>(watched) && event->type() == QEvent::KeyPress) {
        return true;
    }

    return false;
}

void NormalModule::updateCurrentWidget(const int index)
{
    if (index == m_index) return;

    // 动画进行中时忽略重复点击，避免布局错乱
    if (m_currentAni->state() == QPropertyAnimation::Running) {
        return;
    }

    QWidget *widget = m_modules[index];
    ModuleInterface *module = qobject_cast<ModuleInterface*>(widget);
    if (module) {
        module->updateSmallIcon();
        module->updateSelectBtnPos();
    }

    // 目标页索引小于当前页 -> 往下点（第1页→第2页）：新页向上滑入
    // 目标页索引大于当前页 -> 往上点（第2页→第1页）：新页向下滑入
    const bool slideDown = index < m_index;
    m_index = index;

    m_lastWidget = m_currentWidget;
    m_currentWidget = widget;

    slideInWidget(widget, slideDown);
}

void NormalModule::slideInWidget(QWidget *widget, const bool slideDown)
{
    const int contentHeight = m_contentArea->height();
    const int contentWidth = m_contentArea->width();

    widget->setParent(m_contentArea);
    // 先固定宽度并强制按内容完成布局，确保后续居中定位读取到的是真实几何。
    // 否则隐藏状态下首次读取的 width()/height() 偏小，会将页面定位到右下角，
    // 需多切一次（布局已生效）才能恢复正常位置。
    widget->setFixedWidth(580);
    widget->adjustSize();

    const int targetX = (contentWidth - widget->width()) / 2;
    const int targetY = (contentHeight - widget->height()) / 2;
    // 新页面起始位置：向下滑入从上方进入，向上滑入从下方进入
    const int startY = slideDown ? targetY - contentHeight : targetY + contentHeight;

    // 先将新页面定位到起始偏移位置，避免 reparent 后短暂闪现于原点
    widget->move(targetX, startY);
    widget->show();

    m_currentAni->setTargetObject(widget);
    m_currentAni->setPropertyName("pos");
    m_currentAni->setDuration(300);
    m_currentAni->setEasingCurve(QEasingCurve::InOutCubic);
    m_currentAni->setStartValue(QPoint(targetX, startY));
    m_currentAni->setEndValue(QPoint(targetX, targetY));

    if (m_lastWidget) {
        m_lastAni->setTargetObject(m_lastWidget);
        m_lastAni->setPropertyName("pos");
        m_lastAni->setDuration(300);
        m_lastAni->setEasingCurve(QEasingCurve::InOutCubic);
        // 旧页面朝相反方向滑出
        const int lastEndY = slideDown ? targetY + contentHeight : targetY - contentHeight;
        const int lastX = (contentWidth - m_lastWidget->width()) / 2;
        m_lastAni->setStartValue(QPoint(lastX, (contentHeight - m_lastWidget->height()) / 2));
        m_lastAni->setEndValue(QPoint(lastX, lastEndY));
    }

    m_currentAni->start();
    if (m_lastWidget) {
        m_lastAni->start();
    }
}
