// SPDX-License-Identifier: GPL-3.0-or-later

#include "toolcolors.h"
#include "utils/confighandler.h"

#include <QMap>
#include <QMetaEnum>

namespace {

const QList<CaptureTool::Type>& colorTools()
{
    static const QList<CaptureTool::Type> types = {
        CaptureTool::TYPE_PENCIL,    CaptureTool::TYPE_DRAWER,
        CaptureTool::TYPE_ARROW,     CaptureTool::TYPE_SELECTION,
        CaptureTool::TYPE_RECTANGLE, CaptureTool::TYPE_CIRCLE,
        CaptureTool::TYPE_MARKER,    CaptureTool::TYPE_TEXT,
        CaptureTool::TYPE_CIRCLECOUNT, CaptureTool::TYPE_CIRCLECOUNT_HIGHLIGHT,
    };
    return types;
}

QString typeName(CaptureTool::Type type)
{
    return QString::fromLatin1(
      QMetaEnum::fromType<CaptureTool::Type>().valueToKey(type));
}

// Stored as "TYPE_PENCIL=#ffff0000;TYPE_MARKER=#80ffd800"
QMap<QString, QColor> load()
{
    QMap<QString, QColor> colors;
    const QStringList entries =
      ConfigHandler().toolColors().split(';', Qt::SkipEmptyParts);
    for (const QString& entry : entries) {
        const QString name = entry.section('=', 0, 0);
        const QColor color(entry.section('=', 1));
        if (!name.isEmpty() && color.isValid()) {
            colors.insert(name, color);
        }
    }
    return colors;
}

void save(const QMap<QString, QColor>& colors)
{
    QStringList entries;
    for (auto it = colors.cbegin(); it != colors.cend(); ++it) {
        entries << it.key() + '=' + it.value().name(QColor::HexArgb);
    }
    ConfigHandler().setToolColors(entries.join(';'));
}

QColor defaultColor(CaptureTool::Type type)
{
    if (type == CaptureTool::TYPE_MARKER) {
        return { 255, 216, 0, 128 };
    }
    return ConfigHandler().drawColor();
}

}

namespace ToolColors {

bool usesColor(CaptureTool::Type type)
{
    return colorTools().contains(type);
}

QColor color(CaptureTool::Type type)
{
    return load().value(typeName(type), defaultColor(type));
}

void setColor(CaptureTool::Type type, const QColor& color)
{
    if (!usesColor(type)) {
        return;
    }
    QMap<QString, QColor> colors = load();
    colors.insert(typeName(type), color);
    save(colors);
}

void setAll(const QColor& color)
{
    QMap<QString, QColor> colors;
    for (CaptureTool::Type type : colorTools()) {
        colors.insert(typeName(type), color);
    }
    save(colors);
}

}
