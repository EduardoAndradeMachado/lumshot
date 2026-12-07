// SPDX-License-Identifier: GPL-3.0-or-later

#include "colorpalettepopup.h"
#include "utils/confighandler.h"

#include <QAbstractButton>
#include <QButtonGroup>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QScreen>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

#include "QtColorWidgets/color_2d_slider.hpp"
#include "QtColorWidgets/hue_slider.hpp"

namespace {
constexpr int kSwatch = 22;
constexpr int kSpacing = 4;
constexpr int kColumns = 8;
constexpr int kContentWidth = kColumns * kSwatch + (kColumns - 1) * kSpacing;
constexpr int kMaxRecents = 5;
constexpr int kRadius = 8;
const int kOpacitySteps[] = { 25, 50, 75, 100 };

const QList<QColor>& paletteColors()
{
    static const QList<QColor> colors = {
        QColor("#111111"), QColor("#ffffff"), QColor("#ff3b30"),
        QColor("#ff9500"), QColor("#ffcc00"), QColor("#34c759"),
        QColor("#007aff"), QColor("#af52de"), QColor("#8e8e93"),
        QColor("#d1d1d6"), QColor("#b3261e"), QColor("#c46a00"),
        QColor("#b38f00"), QColor("#1b7f3b"), QColor("#1c3f94"),
        QColor("#6b2c91"),
    };
    return colors;
}

QLabel* sectionLabel(const QString& text, QWidget* parent)
{
    auto* label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("sectionLabel"));
    return label;
}
}

// A color sample: round for recent colors, rounded square for the palette.
// A dark ring with a white gap marks the color in use; hover shows a lighter
// ring.
class SwatchButton : public QAbstractButton
{
public:
    SwatchButton(const QColor& color, bool round, QWidget* parent)
      : QAbstractButton(parent)
      , m_color(color)
      , m_round(round)
    {
        setFixedSize(kSwatch, kSwatch);
        setCursor(Qt::PointingHandCursor);
        setAttribute(Qt::WA_Hover);
    }

    QColor color() const { return m_color; }
    void setMarked(bool marked)
    {
        m_marked = marked;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const QRectF outer = QRectF(rect()).adjusted(0.75, 0.75, -0.75, -0.75);
        const bool ring = m_marked || underMouse();
        const qreal radius = m_round ? outer.width() / 2 : 5;
        if (ring) {
            painter.setPen(QPen(m_marked ? QColor("#111111")
                                         : QColor(0, 0, 0, 110),
                                1.5));
            painter.setBrush(Qt::NoBrush);
            painter.drawRoundedRect(outer, radius, radius);
        }
        const QRectF fill = ring ? outer.adjusted(3, 3, -3, -3) : outer;
        const qreal fillRadius = m_round ? fill.width() / 2 : 3;
        painter.setPen(QPen(QColor(0, 0, 0, 40), 1));
        painter.setBrush(m_color);
        painter.drawRoundedRect(fill, fillRadius, fillRadius);
    }
    void enterEvent(QEnterEvent* e) override
    {
        QAbstractButton::enterEvent(e);
        update();
    }
    void leaveEvent(QEvent* e) override
    {
        QAbstractButton::leaveEvent(e);
        update();
    }

private:
    QColor m_color;
    bool m_round;
    bool m_marked = false;
};

ColorPalettePopup::ColorPalettePopup(QWidget* parent)
  : QFrame(parent, Qt::Popup | Qt::FramelessWindowHint)
  , m_recentRow(new QHBoxLayout())
  , m_toggle(new QToolButton(this))
  , m_picker(new QWidget(this))
  , m_square(new color_widgets::Color2DSlider(m_picker))
  , m_hue(new color_widgets::HueSlider(Qt::Horizontal, m_picker))
  , m_opacity(new QButtonGroup(this))
{
    // The click that closes the popup must not also act on the capture
    setAttribute(Qt::WA_NoMouseReplay);
    // Rounded corners: the window itself is transparent, paintEvent draws it
    setAttribute(Qt::WA_TranslucentBackground);
    setStyleSheet(QStringLiteral(
      "QLabel#sectionLabel { color: #8a8a8a; font-size: 11px; }"
      "QToolButton#toggle { border: 1.5px dashed #999999; border-radius: 11px;"
      " color: #777777; font-size: 14px; background: transparent; }"
      "QToolButton#toggle:hover { border-color: #111111; color: #111111; }"
      "QToolButton#toggle:checked { border-style: solid; border-color: #111111;"
      " color: #111111; background: #f0f0f0; }"
      "QFrame#chips { border: 1px solid #d6d6d6; border-radius: 6px; }"
      "QPushButton#chip { border: none; border-left: 1px solid #d6d6d6;"
      " background: #ffffff; color: #111111; font-size: 11px; padding: 4px 0; }"
      "QPushButton#chip:hover:!checked { background: #f0f0f0; }"
      "QPushButton#chip:checked { background: #111111; color: #ffffff; }"
      "QPushButton#apply { background: transparent; border: none;"
      " border-radius: 4px; color: #111111; padding: 5px 6px;"
      " font-size: 11px; text-align: left; }"
      "QPushButton#apply:hover { background-color: #f0f0f0; }"));

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 10, 10, 6);
    layout->setSpacing(6);
    layout->setSizeConstraint(QLayout::SetFixedSize);

    // Recent colors and the "+" that opens the full picker
    layout->addWidget(sectionLabel(QStringLiteral("Recentes"), this));
    m_recentRow->setSpacing(6);
    m_recentRow->setContentsMargins(0, 0, 0, 0);
    m_toggle->setObjectName(QStringLiteral("toggle"));
    m_toggle->setFixedSize(kSwatch, kSwatch);
    m_toggle->setCheckable(true);
    m_toggle->setText(QStringLiteral("+"));
    m_toggle->setCursor(Qt::PointingHandCursor);
    m_toggle->setToolTip(QStringLiteral("Mais cores"));
    connect(m_toggle, &QToolButton::toggled, this, &ColorPalettePopup::setPickerOpen);
    m_recentRow->addWidget(m_toggle);
    m_recentRow->addStretch();
    layout->addLayout(m_recentRow);

    auto* pickerLayout = new QVBoxLayout(m_picker);
    pickerLayout->setContentsMargins(0, 4, 0, 2);
    pickerLayout->setSpacing(8);
    m_square->setFixedSize(kContentWidth, 120);
    m_square->setCursor(Qt::CrossCursor);
    m_hue->setFixedSize(kContentWidth, 12);
    pickerLayout->addWidget(m_square);
    pickerLayout->addWidget(m_hue);
    m_picker->hide();
    layout->addWidget(m_picker);

    // Fixed palette
    layout->addWidget(sectionLabel(QStringLiteral("Paleta"), this));
    auto* grid = new QGridLayout();
    grid->setSpacing(kSpacing);
    const QList<QColor>& colors = paletteColors();
    for (int i = 0; i < colors.size(); ++i) {
        auto* swatch = new SwatchButton(colors.at(i), false, this);
        m_palette << swatch;
        connect(swatch, &QAbstractButton::clicked, this, [this, swatch]() {
            pickColor(swatch->color(), true);
        });
        grid->addWidget(swatch, i / kColumns, i % kColumns);
    }
    layout->addLayout(grid);

    // Opacity in four steps
    layout->addWidget(sectionLabel(QStringLiteral("Opacidade"), this));
    auto* chips = new QFrame(this);
    chips->setObjectName(QStringLiteral("chips"));
    chips->setFixedWidth(kContentWidth);
    auto* chipsLayout = new QHBoxLayout(chips);
    chipsLayout->setContentsMargins(1, 1, 1, 1);
    chipsLayout->setSpacing(0);
    for (int step : kOpacitySteps) {
        auto* chip = new QPushButton(QStringLiteral("%1%").arg(step), chips);
        chip->setObjectName(QStringLiteral("chip"));
        chip->setCheckable(true);
        chip->setCursor(Qt::PointingHandCursor);
        if (step == kOpacitySteps[0]) {
            chip->setStyleSheet(QStringLiteral("border-left: none;"));
        }
        m_opacity->addButton(chip, step);
        chipsLayout->addWidget(chip);
    }
    connect(m_opacity, &QButtonGroup::idClicked, this, [this](int step) {
        m_alpha = qRound(step * 255 / 100.0);
        emit colorPicked(currentColor());
    });
    layout->addWidget(chips);

    auto* applyAll =
      new QPushButton(QStringLiteral("Aplicar em todas as ferramentas"), this);
    applyAll->setObjectName(QStringLiteral("apply"));
    applyAll->setCursor(Qt::PointingHandCursor);
    connect(applyAll, &QPushButton::clicked, this, [this]() {
        emit applyToAllRequested(currentColor());
        close();
    });
    layout->addWidget(applyAll);

    connect(m_hue,
            &color_widgets::HueSlider::colorHueChanged,
            m_square,
            &color_widgets::Color2DSlider::setHue);
    // Applied when the mouse is released, so dragging does not flood the
    // undo history of a selected object. Color2DSlider declares
    // colorSelected but never emits it, hence the event filter.
    m_square->installEventFilter(this);
    connect(m_hue, &QSlider::sliderReleased, this, [this]() {
        pickColor(m_square->color(), false);
    });
}

bool ColorPalettePopup::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_square && event->type() == QEvent::MouseButtonRelease) {
        // Read the color after the slider handles the release itself
        QTimer::singleShot(0, this, [this]() { pickColor(m_square->color(), false); });
    }
    return QFrame::eventFilter(watched, event);
}

void ColorPalettePopup::paintEvent(QPaintEvent* e)
{
    Q_UNUSED(e)
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(QColor(0, 0, 0, 45), 1));
    painter.setBrush(Qt::white);
    painter.drawRoundedRect(
      QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), kRadius, kRadius);
}

QColor ColorPalettePopup::currentColor() const
{
    QColor color = m_color;
    color.setAlpha(m_alpha);
    return color;
}

void ColorPalettePopup::pickColor(const QColor& opaque, bool closeAfter)
{
    m_color = opaque;
    m_color.setAlpha(255);
    rememberColor(m_color);
    emit colorPicked(currentColor());
    if (closeAfter) {
        close();
    } else {
        rebuildRecents();
        markCurrent();
    }
}

void ColorPalettePopup::rememberColor(const QColor& opaque)
{
    QStringList recents =
      ConfigHandler().recentColors().split(',', Qt::SkipEmptyParts);
    recents.removeAll(opaque.name());
    recents.prepend(opaque.name());
    while (recents.size() > kMaxRecents) {
        recents.removeLast();
    }
    ConfigHandler().setRecentColors(recents.join(','));
}

void ColorPalettePopup::rebuildRecents()
{
    for (SwatchButton* swatch : m_recents) {
        m_recentRow->removeWidget(swatch);
        swatch->deleteLater();
    }
    m_recents.clear();
    const QStringList recents =
      ConfigHandler().recentColors().split(',', Qt::SkipEmptyParts);
    int index = 0;
    for (const QString& name : recents) {
        const QColor color(name);
        if (!color.isValid() || index >= kMaxRecents) {
            continue;
        }
        auto* swatch = new SwatchButton(color, true, this);
        connect(swatch, &QAbstractButton::clicked, this, [this, swatch]() {
            pickColor(swatch->color(), true);
        });
        m_recentRow->insertWidget(index++, swatch);
        m_recents << swatch;
    }
}

void ColorPalettePopup::markCurrent()
{
    const QRgb current = m_color.rgb();
    for (SwatchButton* swatch : m_palette) {
        swatch->setMarked(swatch->color().rgb() == current);
    }
    for (SwatchButton* swatch : m_recents) {
        swatch->setMarked(swatch->color().rgb() == current);
    }
    int nearest = kOpacitySteps[0];
    const int percent = qRound(m_alpha * 100 / 255.0);
    for (int step : kOpacitySteps) {
        if (qAbs(step - percent) < qAbs(nearest - percent)) {
            nearest = step;
        }
    }
    m_opacity->button(nearest)->setChecked(true);
}

void ColorPalettePopup::setPickerOpen(bool open)
{
    m_toggle->setText(open ? QStringLiteral("–") : QStringLiteral("+"));
    m_picker->setVisible(open);
    adjustSize();
    placeNextToAnchor();
}

void ColorPalettePopup::showNextTo(const QWidget* anchor, const QColor& current)
{
    m_anchor = QRect(anchor->mapToGlobal(QPoint(0, 0)), anchor->size());
    m_color = current;
    m_color.setAlpha(255);
    m_alpha = current.alpha();
    m_square->setColor(m_color);
    m_hue->setColorHue(m_color.hueF() < 0 ? 0 : m_color.hueF());
    rebuildRecents();
    markCurrent();
    m_toggle->setChecked(false);
    setPickerOpen(false);
    show();
}

// Below the anchor, left-aligned with it; above it when there is no room.
void ColorPalettePopup::placeNextToAnchor()
{
    QScreen* screen = QGuiApplication::screenAt(m_anchor.center());
    const QRect area = screen ? screen->geometry() : QRect();

    QPoint pos(m_anchor.left(), m_anchor.bottom() + 1 + 6);
    if (area.isValid()) {
        if (pos.y() + height() - 1 > area.bottom()) {
            pos.setY(m_anchor.top() - 6 - height());
        }
        pos.setX(qBound(area.left(), pos.x(), area.right() + 1 - width()));
        pos.setY(qBound(area.top(), pos.y(), area.bottom() + 1 - height()));
    }
    move(pos);
}

void ColorPalettePopup::keyPressEvent(QKeyEvent* e)
{
    if (e->key() == Qt::Key_Escape) {
        close();
        return;
    }
    QFrame::keyPressEvent(e);
}
