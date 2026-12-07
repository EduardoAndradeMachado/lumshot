// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#include "colorpicker.h"

#include <QConicalGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QtMath>

#include <cmath>

namespace {
constexpr qreal kOuterRadius = 90;
constexpr qreal kInnerRadius = 62;
constexpr int kMargin = 6;
// Red at the top; Qt angles grow counterclockwise from 3 o'clock, and so
// does the conical gradient, so the hue grows counterclockwise too.
constexpr qreal kStartAngle = 90;
constexpr int kGradientStops = 12;

QColor hueColor(qreal hue)
{
    return QColor::fromHsvF(hue, 1.0, 1.0);
}
}

ColorPicker::ColorPicker(QWidget* parent)
  : QWidget(parent)
{
    setMouseTracking(true);
    const int side = 2 * (kOuterRadius + kMargin);
    setFixedSize(side, side);
    m_center = QPointF(side / 2.0, side / 2.0);
}

qreal ColorPicker::hueAt(const QPoint& pos) const
{
    const qreal dx = pos.x() - m_center.x();
    const qreal dy = m_center.y() - pos.y();
    const qreal distance = qSqrt(dx * dx + dy * dy);
    if (distance < kInnerRadius || distance >= kOuterRadius) {
        return -1;
    }
    qreal angle = qRadiansToDegrees(qAtan2(dy, dx)) - kStartAngle;
    while (angle < 0) {
        angle += 360;
    }
    return std::fmod(angle, 360.0) / 360.0;
}

QPointF ColorPicker::pointOnRing(qreal hue) const
{
    const qreal radius = (kInnerRadius + kOuterRadius) / 2;
    const qreal angle = qDegreesToRadians(kStartAngle + hue * 360);
    return { m_center.x() + radius * qCos(angle),
             m_center.y() - radius * qSin(angle) };
}

void ColorPicker::setNewColor()
{
    if (m_hoveredHue >= 0) {
        emit colorSelected(hueColor(m_hoveredHue));
    }
}

void ColorPicker::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    QConicalGradient gradient(m_center, kStartAngle);
    for (int i = 0; i <= kGradientStops; ++i) {
        const qreal position = qreal(i) / kGradientStops;
        gradient.setColorAt(position, hueColor(std::fmod(position, 1.0)));
    }

    QPainterPath ring;
    ring.addEllipse(m_center, kOuterRadius, kOuterRadius);
    ring.addEllipse(m_center, kInnerRadius, kInnerRadius);
    ring.setFillRule(Qt::OddEvenFill);

    painter.setPen(QPen(QColor(0, 0, 0, 120), 1));
    painter.setBrush(gradient);
    painter.drawPath(ring);

    if (m_hoveredHue >= 0) {
        const qreal markerRadius = (kOuterRadius - kInnerRadius) / 2 + 3;
        const QPointF marker = pointOnRing(m_hoveredHue);
        painter.setBrush(hueColor(m_hoveredHue));
        painter.setPen(QPen(Qt::black, 3));
        painter.drawEllipse(marker, markerRadius, markerRadius);
        painter.setPen(QPen(Qt::white, 1.5));
        painter.drawEllipse(marker, markerRadius, markerRadius);
    }
}

void ColorPicker::mouseMoveEvent(QMouseEvent* e)
{
    const qreal hue = hueAt(e->pos());
    if (hue != m_hoveredHue) {
        m_hoveredHue = hue;
        update();
    }
}

void ColorPicker::showEvent(QShowEvent* event)
{
    Q_UNUSED(event)
    m_hoveredHue = -1;
    grabMouse();
}

void ColorPicker::hideEvent(QHideEvent* event)
{
    Q_UNUSED(event)
    releaseMouse();
}
