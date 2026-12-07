// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "tools/capturetool.h"

#include <QColor>

// Each drawing tool remembers its own color, alpha included, so the pencil,
// the marker and the arrow can keep different colors between captures.
namespace ToolColors {

bool usesColor(CaptureTool::Type type);
QColor color(CaptureTool::Type type);
void setColor(CaptureTool::Type type, const QColor& color);
void setAll(const QColor& color);

}
