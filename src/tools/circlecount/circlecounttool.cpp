// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#include "circlecounttool.h"
#include "utils/colorutils.h"
#include "utils/confighandler.h"

#include <QKeyEvent>
#include <QLineEdit>
#include <QPainter>
#include <QPainterPath>

namespace {
#define PADDING_VALUE 2
#define THICKNESS_OFFSET 15
int const MIN_COUNTER = 1;
int const MAX_COUNTER = 999;
int const LABEL_GAP = 6;
int const LABEL_PADDING_X = 6;
int const LABEL_PADDING_Y = 2;
int const LABEL_RADIUS = 4;
}

CircleCountTool::CircleCountTool(QObject* parent)
  : AbstractTwoPointTool(parent)
  , m_valid(false)
{}

QIcon CircleCountTool::icon(const QColor& background, bool inEditor) const
{
    Q_UNUSED(inEditor)
    return QIcon(iconPath(background) + "circlecount-outline.svg");
}

QString CircleCountTool::info()
{
    m_tempString = QString("%1 - %2").arg(name(), count());
    return m_tempString;
}

bool CircleCountTool::isValid() const
{
    return m_valid;
}

QRect CircleCountTool::mousePreviewRect(const CaptureContext& context) const
{
    int width = (context.toolSize + THICKNESS_OFFSET) * 2;
    QRect rect(0, 0, width, width);
    rect.moveCenter(context.mousePos);
    return rect;
}

QRect CircleCountTool::boundingRect() const
{
    if (!isValid()) {
        return {};
    }
    int bubble_size = size() + THICKNESS_OFFSET + PADDING_VALUE;

    int line_pos_min_x =
      std::min(points().first.x() - bubble_size, points().second.x());
    int line_pos_min_y =
      std::min(points().first.y() - bubble_size, points().second.y());
    int line_pos_max_x =
      std::max(points().first.x() + bubble_size, points().second.x());
    int line_pos_max_y =
      std::max(points().first.y() + bubble_size, points().second.y());

    QRect rect(line_pos_min_x,
               line_pos_min_y,
               line_pos_max_x - line_pos_min_x,
               line_pos_max_y - line_pos_min_y);
    if (!m_label.isEmpty()) {
        rect = rect.united(labelRect(m_label, m_areaWidth));
    }
    return rect;
}

QString CircleCountTool::name() const
{
    return tr("Circle Counter");
}

CaptureTool::Type CircleCountTool::type() const
{
    return CaptureTool::TYPE_CIRCLECOUNT;
}

void CircleCountTool::copyParams(const CircleCountTool* from,
                                 CircleCountTool* to)
{
    AbstractTwoPointTool::copyParams(from, to);
    to->setCount(from->count());
    to->m_valid = from->m_valid;
    to->m_label = from->m_label;
    to->m_areaWidth = from->m_areaWidth;
}

QString CircleCountTool::description() const
{
    return tr("Add an autoincrementing counter bubble");
}

CaptureTool* CircleCountTool::copy(QObject* parent)
{
    auto* tool = new CircleCountTool(parent);
    copyParams(this, tool);
    return tool;
}

void CircleCountTool::process(QPainter& painter, const QPixmap& pixmap)
{
    // save current pen, brush, and font state
    auto orig_pen = painter.pen();
    auto orig_brush = painter.brush();
    auto orig_font = painter.font();

    QColor contrastColor =
      ColorUtils::colorIsDark(color()) ? Qt::white : Qt::black;
    QColor antiContrastColor =
      ColorUtils::colorIsDark(color()) ? Qt::black : Qt::white;

    int bubble_size = size() + THICKNESS_OFFSET;

    QLineF line(points().first, points().second);
    // if the mouse is outside of the bubble, draw the pointer
    if (line.length() > bubble_size) {
        painter.setPen(QPen(color(), 0));
        painter.setBrush(color());

        int middleX = points().first.x();
        int middleY = points().first.y();

        QLineF normal = line.normalVector();
        normal.setLength(bubble_size);
        QPoint p1 = normal.p2().toPoint();
        QPoint p2(middleX - (p1.x() - middleX), middleY - (p1.y() - middleY));

        QPainterPath path;
        path.moveTo(points().first);
        path.lineTo(p1);
        path.lineTo(points().second);
        path.lineTo(p2);
        path.lineTo(points().first);
        painter.drawPath(path);
    }

    if (ConfigHandler().drawCircleCounterOutline()) {
        painter.setPen(contrastColor);
        painter.setBrush(antiContrastColor);
        painter.drawEllipse(points().first,
                            bubble_size + PADDING_VALUE,
                            bubble_size + PADDING_VALUE);
    } else {
        painter.setPen(Qt::NoPen);
    }
    painter.setBrush(color());
    painter.drawEllipse(points().first, bubble_size, bubble_size);
    QRect textRect = QRect(points().first.x() - bubble_size / 2,
                           points().first.y() - bubble_size / 2,
                           bubble_size,
                           bubble_size);
    auto new_font = orig_font;
    auto fontSize = bubble_size;
    new_font.setPixelSize(fontSize);
    new_font.setBold(true);
    painter.setFont(new_font);

    // Draw bounding circle
    QRect bRect =
      painter.boundingRect(textRect, Qt::AlignCenter, QString::number(count()));

    // Calculate font size
    while (bRect.width() > textRect.width()) {
        fontSize--;
        if (fontSize == 0) {
            break;
        }
        new_font.setPixelSize(fontSize);
        painter.setFont(new_font);
        bRect = painter.boundingRect(
          textRect, Qt::AlignCenter, QString::number(count()));
    }

    // Draw text
    painter.setPen(contrastColor);
    painter.drawText(textRect, Qt::AlignCenter, QString::number(count()));

    // While the editor is open it shows the label itself
    m_areaWidth = qRound(pixmap.width() / pixmap.devicePixelRatio());
    if (!m_label.isEmpty() && m_editor.isNull()) {
        const QRect rect = labelRect(m_label, m_areaWidth);
        painter.setPen(Qt::NoPen);
        painter.setBrush(color());
        painter.drawRoundedRect(rect, LABEL_RADIUS, LABEL_RADIUS);
        painter.setPen(contrastColor);
        painter.setFont(labelFont());
        painter.drawText(rect.adjusted(LABEL_PADDING_X, 0, 0, 0),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         m_label);
    }
    // restore original font, brush, and pen
    painter.setFont(orig_font);
    painter.setBrush(orig_brush);
    painter.setPen(orig_pen);
}

void CircleCountTool::paintMousePreview(QPainter& painter,
                                        const CaptureContext& context)
{
    onSizeChanged(context.toolSize + PADDING_VALUE);

    // Thickness for pen is *2 to range from radius to diameter to match the
    // ellipse draw function
    auto const previewWidth = (size() + THICKNESS_OFFSET) * 2;
    painter.save();
    painter.setOpacity(0.35);
    painter.setPen(
      QPen(context.color, previewWidth, Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(context.mousePos,
                     { context.mousePos.x() + 1, context.mousePos.y() + 1 });

    auto font = painter.font();
    font.setPixelSize(previewWidth / 2);
    font.setBold(true);
    painter.setFont(font);

    painter.setPen(QPen("white"));
    painter.drawText(QRect{ context.mousePos.x() - previewWidth / 2,
                            context.mousePos.y() - previewWidth / 2,
                            previewWidth,
                            previewWidth },
                     Qt::AlignCenter,
                     QString::number(context.circleCount));

    painter.restore();
}

bool CircleCountTool::handleMouseWheelEvent(int delta,
                                            bool adjustmentButtonPressed,
                                            CaptureContext& ctx)
{
    if (adjustmentButtonPressed) {
        ctx.circleCount =
          qBound(MIN_COUNTER, ctx.circleCount + delta, MAX_COUNTER);
    }
    return adjustmentButtonPressed;
}

void CircleCountTool::drawStart(const CaptureContext& context)
{
    setCount(context.circleCount);
    // ------------------------------------------------------------------
    // Temporary solution until the circle count variable removed from
    // the context altogether and made part of Circle count tool
    CaptureContext& ctx = const_cast<CaptureContext&>(context);
    ctx.circleCount = qBound(MIN_COUNTER, ctx.circleCount + 1, MAX_COUNTER);
    // ------------------------------------------------------------------
    AbstractTwoPointTool::drawStart(context);
    m_valid = true;
    emit requestAction(REQ_ADD_CHILD_WIDGET);
}

QWidget* CircleCountTool::widget()
{
    auto* editor = new QLineEdit();
    editor->setFrame(false);
    editor->setPlaceholderText(QStringLiteral("texto (opcional)"));
    editor->setText(m_label);
    editor->installEventFilter(this);
    connect(editor, &QLineEdit::textChanged, this, [this](const QString& t) {
        m_label = t;
        updateEditor();
    });
    connect(
      editor,
      &QLineEdit::returnPressed,
      this,
      [this]() { emit requestAction(REQ_COMMIT_CURRENT_TOOL); },
      Qt::QueuedConnection);
    m_editor = editor;
    updateEditor();
    return editor;
}

bool CircleCountTool::eventFilter(QObject* watched, QEvent* event)
{
    if (watched != m_editor) {
        return false;
    }
    switch (event->type()) {
        case QEvent::Show:
            // The capture widget moves the editor to the mouse position
            // right before showing it
            updateEditor();
            break;
        case QEvent::ShortcutOverride:
            // Keep the capture's Esc shortcut from also deselecting the tool
            if (static_cast<QKeyEvent*>(event)->key() == Qt::Key_Escape) {
                event->accept();
                return true;
            }
            break;
        case QEvent::KeyPress:
            if (static_cast<QKeyEvent*>(event)->key() == Qt::Key_Escape) {
                emit requestAction(REQ_COMMIT_CURRENT_TOOL);
                return true;
            }
            break;
        default:
            break;
    }
    return false;
}

QFont CircleCountTool::labelFont() const
{
    QFont font;
    font.setBold(true);
    font.setPixelSize(qMax(12, (size() + THICKNESS_OFFSET) * 3 / 4));
    return font;
}

// Right of the bubble, vertically centered; left of it when it would leave
// the capture.
QRect CircleCountTool::labelRect(const QString& text, int areaWidth) const
{
    const int radius = size() + THICKNESS_OFFSET + PADDING_VALUE;
    const QFontMetrics fm(labelFont());
    const int height = fm.height() + 2 * LABEL_PADDING_Y;
    // +2 leaves room for the text cursor while editing
    const int width = fm.horizontalAdvance(text) + 2 * LABEL_PADDING_X + 2;
    const QPoint center = points().first;
    QRect rect(center.x() + radius + LABEL_GAP,
               center.y() - height / 2,
               width,
               height);
    if (areaWidth > 0 && rect.right() >= areaWidth) {
        rect.moveRight(center.x() - radius - LABEL_GAP);
    }
    return rect;
}

void CircleCountTool::updateEditor()
{
    if (m_editor.isNull()) {
        return;
    }
    const QWidget* area = m_editor->parentWidget();
    const QString shown =
      m_label.isEmpty() ? m_editor->placeholderText() : m_label;
    m_editor->setGeometry(labelRect(shown, area ? area->width() : 0));
    m_editor->setFont(labelFont());

    const QColor background = color();
    const QColor text =
      ColorUtils::colorIsDark(background) ? Qt::white : Qt::black;
    QPalette palette = m_editor->palette();
    QColor placeholder = text;
    placeholder.setAlpha(150);
    palette.setColor(QPalette::PlaceholderText, placeholder);
    m_editor->setPalette(palette);
    m_editor->setStyleSheet(
      QStringLiteral("QLineEdit { background-color: %1; color: %2;"
                     " border: none; border-radius: %3px;"
                     " padding: 0 %4px; }")
        .arg(background.name(),
             text.name(),
             QString::number(LABEL_RADIUS),
             QString::number(LABEL_PADDING_X - 1)));
}

void CircleCountTool::onColorChanged(const QColor& c)
{
    AbstractTwoPointTool::onColorChanged(c);
    updateEditor();
}

void CircleCountTool::onSizeChanged(int size)
{
    AbstractTwoPointTool::onSizeChanged(size);
    updateEditor();
}

void CircleCountTool::pressed(CaptureContext& context)
{
    Q_UNUSED(context)
}
