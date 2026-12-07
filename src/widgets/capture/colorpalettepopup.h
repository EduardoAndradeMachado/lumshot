// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QFrame>

class QButtonGroup;
class QHBoxLayout;
class QLabel;
class QToolButton;
class SwatchButton;
namespace color_widgets {
class Color2DSlider;
class HueSlider;
}

// Popup opened by the color button: recent colors, a fixed palette and the
// opacity in four steps; "+" opens a saturation/value square and a hue bar
// for any other color. Being a popup window, clicks on it never reach the
// capture widget, where a release outside the selection would hide the
// selection.
class ColorPalettePopup : public QFrame
{
    Q_OBJECT
public:
    explicit ColorPalettePopup(QWidget* parent = nullptr);

    void showNextTo(const QWidget* anchor, const QColor& current);

signals:
    void colorPicked(const QColor& color);
    void applyToAllRequested(const QColor& color);

protected:
    void keyPressEvent(QKeyEvent* e) override;
    void paintEvent(QPaintEvent* e) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    QColor currentColor() const;
    void pickColor(const QColor& opaque, bool closeAfter);
    void rememberColor(const QColor& opaque);
    void rebuildRecents();
    void markCurrent();
    void setPickerOpen(bool open);
    void placeNextToAnchor();

    QColor m_color;
    int m_alpha = 255;
    QHBoxLayout* m_recentRow;
    QList<SwatchButton*> m_recents;
    QToolButton* m_toggle;
    QWidget* m_picker;
    color_widgets::Color2DSlider* m_square;
    color_widgets::HueSlider* m_hue;
    QList<SwatchButton*> m_palette;
    QButtonGroup* m_opacity;
    QRect m_anchor;
};
