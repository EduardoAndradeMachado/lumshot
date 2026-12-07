// SPDX-License-Identifier: GPL-3.0-or-later

#include "colortool.h"
#include "utils/confighandler.h"

#include <QPainter>
#include <QPixmap>

ColorTool::ColorTool(QObject* parent)
  : AbstractActionTool(parent)
  , m_color(ConfigHandler().drawColor())
{}

bool ColorTool::closeOnButtonPressed() const
{
    return false;
}

QIcon ColorTool::icon(const QColor& background, bool inEditor) const
{
    Q_UNUSED(background)
    Q_UNUSED(inEditor)
    const int side = 64;
    QPixmap pixmap(side, side);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(QColor(0, 0, 0, 110), 3));
    painter.setBrush(m_color);
    painter.drawRoundedRect(QRectF(6, 6, side - 12, side - 12), 6, 6);
    return QIcon(pixmap);
}

QString ColorTool::name() const
{
    return QStringLiteral("Cor");
}

CaptureTool::Type ColorTool::type() const
{
    return CaptureTool::TYPE_COLOR;
}

QString ColorTool::description() const
{
    return QStringLiteral("Escolher a cor e a opacidade da ferramenta");
}

CaptureTool* ColorTool::copy(QObject* parent)
{
    return new ColorTool(parent);
}

void ColorTool::pressed(CaptureContext& context)
{
    Q_UNUSED(context)
    emit requestAction(REQ_SHOW_COLOR_PICKER);
}

void ColorTool::onColorChanged(const QColor& c)
{
    m_color = c;
}
