// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#include "buttonhandler.h"
#include "utils/colorutils.h"
#include "utils/confighandler.h"
#include "utils/globalvalues.h"

#include <QFrame>
#include <QPoint>

namespace {
constexpr int kSpacing = 1;
constexpr int kPadding = 3;
constexpr int kGap = 6;

bool isActionButton(const CaptureToolButton* b)
{
    switch (b->tool()->type()) {
        case CaptureTool::TYPE_COPY:
        case CaptureTool::TYPE_SAVE:
        case CaptureTool::TYPE_EXIT:
        case CaptureTool::TYPE_ACCEPT:
        case CaptureTool::TYPE_PIN:
        case CaptureTool::TYPE_OPEN_APP:
#ifdef ENABLE_IMGUR
        case CaptureTool::TYPE_IMAGEUPLOADER:
#endif
            return true;
        default:
            return false;
    }
}
}

ButtonHandler::ButtonHandler(const QVector<CaptureToolButton*>& v,
                             QObject* parent)
  : QObject(parent)
{
    setButtons(v);
}

ButtonHandler::ButtonHandler(QObject* parent)
  : QObject(parent)
{}

void ButtonHandler::hide()
{
    for (CaptureToolButton* b : m_vectorButtons) {
        b->hide();
    }
    for (QFrame* panel : { m_toolPanel, m_actionPanel }) {
        if (panel) {
            panel->hide();
        }
    }
}

void ButtonHandler::show()
{
    if (m_vectorButtons.isEmpty() || m_vectorButtons.first()->isVisible()) {
        return;
    }
    if (m_toolPanel && !m_toolButtons.isEmpty()) {
        m_toolPanel->show();
    }
    if (m_actionPanel && !m_actionButtons.isEmpty()) {
        m_actionPanel->show();
    }
    for (CaptureToolButton* b : m_vectorButtons) {
        b->animatedShow();
    }
}

bool ButtonHandler::isVisible() const
{
    for (const CaptureToolButton* b : m_vectorButtons) {
        if (!b->isVisible()) {
            return false;
        }
    }
    return true;
}

bool ButtonHandler::buttonsAreInside() const
{
    return m_buttonsAreInside;
}

size_t ButtonHandler::size() const
{
    return m_vectorButtons.size();
}

void ButtonHandler::updatePosition(const QRect& selection)
{
    m_buttonsAreInside = false;
    if (m_vectorButtons.isEmpty()) {
        return;
    }
    const QRect area = screenAreaFor(selection);

    QRect column;
    if (!m_actionButtons.isEmpty()) {
        column = placeColumn(
          selection, area, barSize(m_actionButtons.size(), Qt::Vertical));
    }
    QRect row;
    if (!m_toolButtons.isEmpty()) {
        row = placeRow(selection,
                       area,
                       barSize(m_toolButtons.size(), Qt::Horizontal),
                       column);
    }
    // A row inside the selection keeps a gap from its bottom edge; the
    // column sits on the same baseline so both bars line up
    if (column.isValid() && row.isValid() && row.top() >= selection.top() &&
        row.bottom() <= selection.bottom()) {
        column.moveBottom(row.bottom());
    }
    if (column.isValid()) {
        layoutBar(m_actionButtons, m_actionPanel, column, Qt::Vertical);
    }
    if (row.isValid()) {
        layoutBar(m_toolButtons, m_toolPanel, row, Qt::Horizontal);
    }
}

QRect ButtonHandler::screenAreaFor(const QRect& selection) const
{
    for (const QRect& r : m_screenRegions) {
        if (r.contains(selection.center())) {
            return r;
        }
    }
    QRect best;
    for (const QRect& r : m_screenRegions) {
        const QRect common = r.intersected(selection);
        if (common.width() * common.height() > best.width() * best.height()) {
            best = r;
        }
    }
    if (best.isValid()) {
        return best;
    }
    return m_screenRegions.isEmpty() ? selection : m_screenRegions.first();
}

// Right of the selection with the bottoms aligned; falls back to the left
// side and, when neither side has room, to the inside of the selection.
QRect ButtonHandler::placeColumn(const QRect& selection,
                                 const QRect& area,
                                 QSize size)
{
    int x = selection.right() + 1 + kGap;
    if (x + size.width() - 1 > area.right()) {
        x = selection.left() - kGap - size.width();
        if (x < area.left()) {
            x = selection.right() + 1 - kGap - size.width();
            m_buttonsAreInside = true;
        }
    }
    int y = selection.bottom() + 1 - size.height();
    y = qBound(area.top(), y, area.bottom() + 1 - size.height());
    return { QPoint(x, y), size };
}

// Below the selection, right-aligned with it; falls back to above it and,
// when neither has room, to the inside of the selection.
QRect ButtonHandler::placeRow(const QRect& selection,
                              const QRect& area,
                              QSize size,
                              const QRect& avoid)
{
    int y = selection.bottom() + 1 + kGap;
    if (y + size.height() - 1 > area.bottom()) {
        y = selection.top() - kGap - size.height();
        if (y < area.top()) {
            y = selection.bottom() + 1 - kGap - size.height();
            m_buttonsAreInside = true;
        }
    }
    int x = selection.right() + 1 - size.width();
    QRect row(QPoint(x, y), size);
    if (avoid.isValid() && row.intersects(avoid)) {
        row.moveRight(avoid.left() - kGap);
    }
    row.moveLeft(
      qBound(area.left(), row.left(), area.right() + 1 - size.width()));
    return row;
}

QSize ButtonHandler::barSize(int count, Qt::Orientation orientation) const
{
    const int length =
      count * m_buttonSize + (count - 1) * kSpacing + 2 * kPadding;
    const int thickness = m_buttonSize + 2 * kPadding;
    return orientation == Qt::Vertical ? QSize(thickness, length)
                                       : QSize(length, thickness);
}

void ButtonHandler::layoutBar(const QVector<CaptureToolButton*>& buttons,
                              QFrame* panel,
                              const QRect& bar,
                              Qt::Orientation orientation)
{
    panel->setGeometry(bar);
    panel->stackUnder(buttons.first());
    QPoint pos = bar.topLeft() + QPoint(kPadding, kPadding);
    const QPoint step = orientation == Qt::Vertical
                          ? QPoint(0, m_buttonSize + kSpacing)
                          : QPoint(m_buttonSize + kSpacing, 0);
    for (CaptureToolButton* b : buttons) {
        b->move(pos);
        pos += step;
    }
}

QFrame* ButtonHandler::createPanel(QWidget* parent)
{
    auto* panel = new QFrame(parent);
    const QColor background = ConfigHandler().uiColor();
    // A darker border instead of a drop shadow: graphics effects re-render
    // offscreen on every repaint of the buttons above them and make the
    // hover lag.
    const QColor border = ColorUtils::contrastColor(
      ColorUtils::contrastColor(background));
    panel->setStyleSheet(
      QStringLiteral("QFrame { background-color: %1; border: 1px solid %2;"
                     " border-radius: 6px; }")
        .arg(background.name(), border.name()));
    // Clicks on the panel padding must not reach the capture widget, where
    // they would start a new selection or drawing.
    panel->setAttribute(Qt::WA_NoMousePropagation);
    panel->hide();
    return panel;
}

void ButtonHandler::setButtons(const QVector<CaptureToolButton*>& v)
{
    if (v.isEmpty()) {
        return;
    }

    for (CaptureToolButton* b : m_vectorButtons) {
        delete (b);
    }
    m_vectorButtons = v;
    m_toolButtons.clear();
    m_actionButtons.clear();
    CaptureToolButton* exitButton = nullptr;
    for (CaptureToolButton* b : v) {
        if (b->tool()->type() == CaptureTool::TYPE_EXIT) {
            exitButton = b;
        } else {
            (isActionButton(b) ? m_actionButtons : m_toolButtons) << b;
        }
    }
    if (exitButton) {
        m_actionButtons << exitButton;
    }
    m_buttonSize = CaptureToolButton::sideLength();

    QWidget* parent = v.first()->parentWidget();
    if (!m_toolPanel) {
        m_toolPanel = createPanel(parent);
    }
    if (!m_actionPanel) {
        m_actionPanel = createPanel(parent);
    }
}

bool ButtonHandler::contains(const QPoint& p) const
{
    // Visibility is ignored on purpose: the capture widget hides the buttons
    // while the mouse is over them and asks again to show them.
    return (!m_toolButtons.isEmpty() && m_toolPanel->geometry().contains(p)) ||
           (!m_actionButtons.isEmpty() &&
            m_actionPanel->geometry().contains(p));
}

void ButtonHandler::updateScreenRegions(const QVector<QRect>& rects)
{
    m_screenRegions = rects;
}

void ButtonHandler::updateScreenRegions(const QRect& rect)
{
    m_screenRegions = { rect };
}
