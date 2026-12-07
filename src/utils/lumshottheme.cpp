// SPDX-License-Identifier: GPL-3.0-or-later

#include "lumshottheme.h"

#include <QComboBox>
#include <QGuiApplication>
#include <QListView>
#include <QPalette>
#include <QStyleHints>

namespace LumshotTheme {

bool systemIsDark()
{
    return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
}

Palette palette(bool dark)
{
    if (dark) {
        // Graphite rather than black: pure black was hard to read
        return { QColor("#1f1f22"), QColor("#19191c"), QColor("#27272b"),
                 QColor("#34343a"), QColor("#ececf0"), QColor("#a1a1aa"),
                 QColor("#46464d"), QColor("#2f2f35"), QColor("#33333a"),
                 QColor("#34343b"), QColor("#4a4a52"), QColor("#ffc21a") };
    }
    return { QColor("#ffffff"), QColor("#f5f5f7"), QColor("#ffffff"),
             QColor("#e5e5ea"), QColor("#111111"), QColor("#6e6e73"),
             QColor("#d2d2d7"), QColor("#f2f2f5"), QColor("#e9e9ee"),
             QColor("#ffffff"), QColor("#c9c9cf"), QColor("#e0a800") };
}

void useStyledPopup(QComboBox* combo)
{
    auto* view = new QListView(combo);
    view->setObjectName(QStringLiteral("lumshotPopup"));
    view->setUniformItemSizes(true);
    combo->setView(view);
}

void applyComboTheme(QComboBox* combo, bool dark)
{
    const Palette p = palette(dark);
    QPalette colors = combo->view()->palette();
    colors.setColor(QPalette::Base, p.card);
    colors.setColor(QPalette::Window, p.card);
    colors.setColor(QPalette::Text, p.ink);
    colors.setColor(QPalette::WindowText, p.ink);
    colors.setColor(QPalette::Highlight, p.hover);
    colors.setColor(QPalette::HighlightedText, p.ink);
    QWidget* popup = combo->view()->window();
    popup->setPalette(colors);
    combo->view()->setPalette(colors);
    popup->setStyleSheet(
      QStringLiteral("QFrame { background: %1; border: 1px solid %2; }"
                     "QListView { background: %1; color: %3; border: none;"
                     " padding: 4px; outline: none; }"
                     "QListView::item { min-height: 30px; padding: 0 10px;"
                     " border-radius: 6px; color: %3; }"
                     "QListView::item:hover, QListView::item:selected {"
                     " background: %4; color: %3; }")
        .arg(p.card.name(), p.field.name(), p.ink.name(), p.hover.name()));
}

QString comboStyle(bool dark)
{
    const Palette p = palette(dark);
    const QString arrow = dark ? QStringLiteral(":img/material/white/menu-seta-baixo.svg")
                               : QStringLiteral(":img/material/black/menu-seta-baixo.svg");
    return QStringLiteral(
             "QComboBox { border: 1px solid %4; border-radius: 7px; padding: 6px 10px;"
             " background: %3; color: %2; min-height: 18px; }"
             "QComboBox:hover { border-color: %6; }"
             "QComboBox:focus, QComboBox:on { border-color: %7; }"
             "QComboBox::drop-down { border: none; width: 26px; }"
             "QComboBox::down-arrow { image: url(%8); width: 12px; height: 12px; }"
             "QListView#lumshotPopup { background: %3; border: 1px solid %4;"
             " padding: 4px; outline: none; color: %2; }"
             "QListView#lumshotPopup::item { min-height: 30px; padding: 0 10px;"
             " border-radius: 6px; color: %2; }"
             "QListView#lumshotPopup::item:hover { background: %5; }"
             "QListView#lumshotPopup::item:selected { background: %5; color: %2; }")
      .arg(p.paper.name(), p.ink.name(), p.card.name(), p.field.name(), p.hover.name(),
           p.muted.name(), p.accent.name(), arrow);
}

QIcon windowIcon(bool dark)
{
    return QIcon(dark ? QStringLiteral(":img/app/lumshot-tray-dark.svg")
                      : QStringLiteral(":img/app/lumshot-tray-light.svg"));
}

QString dialogStyle(bool dark)
{
    const Palette p = palette(dark);
    return QStringLiteral(
             "QDialog, QWidget#lumshotWindow { background: %1; }"
             "QWidget { color: %2; font-size: 13px; }"
             "QLabel { background: transparent; }"
             "QLabel#title { font-size: 16px; font-weight: 600; }"
             "QLabel#hint { color: %3; font-size: 12px; }"
             "QLabel#tile { background: %4; border: 1px solid %5; border-radius: 9px; }"
             "QFrame#card { background: %4; border: 1px solid %5; border-radius: 10px; }"
             "QFrame#rowLine { background: %5; border: none; }"
             "QLabel#keycap { background: %6; border: 1px solid %7; border-bottom-width: 2px;"
             " border-radius: 7px; padding: 8px 18px; font-size: 18px; font-weight: 600; }"
             "QCheckBox { color: %3; spacing: 8px; }"
             "QCheckBox::indicator { width: 14px; height: 14px; border: 1px solid %9;"
             " border-radius: 4px; background: %4; }"
             "QCheckBox::indicator:hover { border-color: %3; }"
             "QCheckBox::indicator:checked { background: %2; border-color: %2;"
             " image: url(%11); }"
             "QPushButton#primary { background: %2; color: %1; border: none; border-radius: 8px;"
             " padding: 8px 20px; font-weight: 600; }"
             "QPushButton#primary:hover { background: %8; }"
             "QPushButton#secondary { background: %4; color: %2; border: 1px solid %9;"
             " border-radius: 8px; padding: 7px 16px; }"
             "QPushButton#secondary:hover { background: %10; }")
      .arg(p.paper.name(), p.ink.name(), p.muted.name(), p.card.name(), p.line.name(),
           p.keyFill.name(), p.keyEdge.name(),
           dark ? QStringLiteral("#ffffff") : QStringLiteral("#333333"), p.field.name())
      .arg(p.hover.name(),
           // The check mark sits on the ink color, so it takes the paper's
           dark ? QStringLiteral(":img/material/black/accept.svg")
                : QStringLiteral(":img/material/white/accept.svg"));
}

}
