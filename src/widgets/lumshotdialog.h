// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>

class QDialog;
class QWidget;

// The small dialogs of Lumshot (errors, questions, shortcut, about), in the
// theme of the configuration window instead of the native message boxes
namespace LumshotDialog {

// Theme style sheet, window icon and fixed width for a Lumshot dialog
void style(QWidget* window, int width = 420);

// Icon tile, title and hint at the top of a dialog. iconName is one of the
// menu-*.svg icons (for example "config" or "pasta")
QWidget* header(QWidget* parent,
                const QString& iconName,
                const QString& title,
                const QString& hint);

// Asks a question; true when the primary action is chosen. With
// dontAskText, a check box is shown and its state goes to dontAsk
bool ask(QWidget* parent,
         const QString& iconName,
         const QString& title,
         const QString& text,
         const QString& primary,
         const QString& secondary,
         const QString& dontAskText = QString(),
         bool* dontAsk = nullptr);

// Tells something that needs only an OK
void inform(QWidget* parent,
            const QString& iconName,
            const QString& title,
            const QString& text);

}
