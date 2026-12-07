// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#pragma once

#include <QColor>
#include <QPointF>
#include <QWidget>

// Right-click color wheel of the capture: a hollow ring with the whole hue
// spectrum. The angle of the mouse picks the hue; releasing off the ring
// keeps the current color.
class ColorPicker : public QWidget
{
    Q_OBJECT
public:
    explicit ColorPicker(QWidget* parent = nullptr);
    void setNewColor();
signals:
    void colorSelected(QColor c);

protected:
    void paintEvent(QPaintEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void mouseMoveEvent(QMouseEvent* e) override;

private:
    // Hue in [0, 1) under the mouse, or -1 when off the ring
    qreal hueAt(const QPoint& pos) const;
    QPointF pointOnRing(qreal hue) const;

    QPointF m_center;
    qreal m_hoveredHue = -1;
};
