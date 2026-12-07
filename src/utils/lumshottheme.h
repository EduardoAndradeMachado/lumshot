// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QColor>
#include <QIcon>
#include <QString>

class QComboBox;

// Colors of the Lumshot windows (configuration, launcher), in the light and
// dark variants that follow the Windows theme
namespace LumshotTheme {

struct Palette
{
    QColor paper, side, card, line, ink, muted, field, hover, nav, keyFill,
      keyEdge, accent;
};

bool systemIsDark();
Palette palette(bool dark);

// The default combo box popup ignores style sheets for its items; a list
// view lets them get the theme (height, padding, hover)
void useStyledPopup(QComboBox* combo);

// Style sheet for combo boxes and their popup lists, in the theme colors
QString comboStyle(bool dark);

// The popup list is a separate window that does not inherit the style sheet
// of the dialog, so the theme goes on the combo box itself
void applyComboTheme(QComboBox* combo, bool dark);

// The L of the brand, in the color that reads on the title bar
QIcon windowIcon(bool dark);

// Style sheet shared by the small Lumshot dialogs (errors, questions,
// shortcut, about): object names title, hint, card, tile, keycap, primary
// and secondary
QString dialogStyle(bool dark);

}
