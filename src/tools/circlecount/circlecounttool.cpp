// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#include "circlecounttool.h"
#include "utils/colorutils.h"
#include "utils/confighandler.h"

#include <QKeyEvent>
#include <QPainter>
#include <QPlainTextEdit>
#include <QtMath>
#include <QTextDocument>

namespace {
#define PADDING_VALUE 2
#define THICKNESS_OFFSET 15
int const MIN_COUNTER = 1;
int const MAX_COUNTER = 999;
int const LABEL_GAP = 6;
int const LABEL_PADDING_X = 6;
int const LABEL_PADDING_Y = 2;
int const LABEL_RADIUS = 4;
// A smaller drag is a plain click, which leaves just the bubble
int const HIGHLIGHT_MIN_SIDE = 12;
int const HIGHLIGHT_RADIUS = 8;
int const HIGHLIGHT_FILL_ALPHA = 20;
}

CircleCountTool::CircleCountTool(QObject* parent)
  : CircleCountTool(parent, CounterStyle::Line)
{}

CircleCountTool::CircleCountTool(QObject* parent, CounterStyle style)
  : AbstractTwoPointTool(parent)
  , m_valid(false)
  , m_style(style)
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
    const int radius = bubbleRadius() + PADDING_VALUE;
    const QPoint center = bubbleCenter();
    QRect rect(center.x() - radius, center.y() - radius, 2 * radius, 2 * radius);
    // Covers the stroke, and the dot drawn on the pointer's end
    const int margin = qCeil(strokeWidth() * 3);
    if (hasHighlight()) {
        rect = rect.united(
          highlightRect().adjusted(-margin, -margin, margin, margin));
    } else if (hasPointer()) {
        rect = rect.united(QRect(points().first, points().second)
                             .normalized()
                             .adjusted(-margin, -margin, margin, margin));
    }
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
    to->m_style = from->m_style;
    to->m_labelBeforeEdit = from->m_labelBeforeEdit;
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

    const int bubble_size = bubbleRadius();
    const QPoint center = bubbleCenter();
    const bool outline = ConfigHandler().drawCircleCounterOutline();
    const qreal stroke = strokeWidth();

    if (hasHighlight()) {
        QColor fill = color();
        fill.setAlpha(HIGHLIGHT_FILL_ALPHA);
        painter.setBrush(fill);
        painter.setPen(
          QPen(color(), stroke, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.drawRoundedRect(
          highlightRect(), HIGHLIGHT_RADIUS, HIGHLIGHT_RADIUS);
    } else if (hasPointer()) {
        QLineF line(points().first, points().second);
        line.setP1(line.pointAt(bubble_size / line.length()));
        painter.setPen(QPen(color(), stroke, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(line);
        const qreal dot = stroke * 1.8;
        painter.setPen(Qt::NoPen);
        if (outline) {
            painter.setBrush(antiContrastColor);
            painter.drawEllipse(
              QPointF(points().second), dot + stroke / 2, dot + stroke / 2);
        }
        painter.setBrush(color());
        painter.drawEllipse(QPointF(points().second), dot, dot);
    }

    if (outline) {
        painter.setPen(contrastColor);
        painter.setBrush(antiContrastColor);
        painter.drawEllipse(center,
                            bubble_size + PADDING_VALUE,
                            bubble_size + PADDING_VALUE);
    } else {
        painter.setPen(Qt::NoPen);
    }
    painter.setBrush(color());
    painter.drawEllipse(center, bubble_size, bubble_size);
    QRect textRect = QRect(center.x() - bubble_size / 2,
                           center.y() - bubble_size / 2,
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
    if (!m_label.isEmpty() && m_editor.isNull() && !editMode()) {
        const QRect rect = labelRect(m_label, m_areaWidth);
        painter.setPen(Qt::NoPen);
        painter.setBrush(color());
        painter.drawRoundedRect(rect, LABEL_RADIUS, LABEL_RADIUS);
        painter.setPen(contrastColor);
        const QFont font = labelFont();
        painter.setFont(font);
        const QFontMetrics fm(font);
        int baseline = rect.top() + LABEL_PADDING_Y + fm.ascent();
        for (const QString& line : m_label.split(QChar('\n'))) {
            painter.drawText(rect.left() + LABEL_PADDING_X, baseline, line);
            baseline += fm.lineSpacing();
        }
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
    auto* editor = new QPlainTextEdit();
    editor->setFrameShape(QFrame::NoFrame);
    editor->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    editor->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    editor->setLineWrapMode(QPlainTextEdit::NoWrap);
    editor->setContextMenuPolicy(Qt::NoContextMenu);
    editor->document()->setDocumentMargin(0);
    editor->setPlaceholderText(QStringLiteral("texto (opcional)"));
    editor->setPlainText(m_label);
    editor->moveCursor(QTextCursor::End);
    editor->installEventFilter(this);
    connect(editor, &QPlainTextEdit::textChanged, this, [this, editor]() {
        m_label = editor->toPlainText();
        updateEditor();
    });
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
        case QEvent::ShortcutOverride: {
            // Keys the editor needs must not reach the capture's shortcuts:
            // Esc deselects the tool and Ctrl+Backspace cancels the selection
            auto* key = static_cast<QKeyEvent*>(event);
            if (key->key() == Qt::Key_Escape || key->key() == Qt::Key_Return ||
                key->key() == Qt::Key_Enter ||
                key->matches(QKeySequence::DeleteStartOfWord) ||
                key->matches(QKeySequence::DeleteEndOfWord)) {
                event->accept();
                return true;
            }
            break;
        }
        case QEvent::KeyPress: {
            auto* key = static_cast<QKeyEvent*>(event);
            if (key->key() == Qt::Key_Escape) {
                requestCommit();
                return true;
            }
            if (key->key() == Qt::Key_Tab || key->key() == Qt::Key_Backtab) {
                // labelRect measures text without QPlainTextEdit's tab stops
                return true;
            }
            if (key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter) {
                if (key->modifiers() & Qt::ShiftModifier) {
                    m_editor->insertPlainText(QStringLiteral("\n"));
                } else {
                    requestCommit();
                }
                return true;
            }
            break;
        }
        default:
            break;
    }
    return false;
}

// Committing deletes the editor, so it can't happen inside its key event
void CircleCountTool::requestCommit()
{
    QMetaObject::invokeMethod(
      this,
      [this]() {
          // A commit already queued may have closed the editor, and the
          // capture's active tool may be another one by now
          if (!m_editor.isNull()) {
              emit requestAction(REQ_COMMIT_CURRENT_TOOL);
          }
      },
      Qt::QueuedConnection);
}

QFont CircleCountTool::labelFont() const
{
    QFont font;
    font.setBold(true);
    font.setPixelSize(qMax(12, (size() + THICKNESS_OFFSET) * 3 / 4));
    return font;
}

// Beside the bubble, vertically centered, on the side the pointer doesn't
// take, and flipped when it would leave the capture. A highlight's label sits
// left of the corner bubble, outside the rectangle.
QRect CircleCountTool::labelRect(const QString& text, int areaWidth) const
{
    const int radius = bubbleRadius() + PADDING_VALUE;
    const QFontMetrics fm(labelFont());
    const QStringList lines = text.split(QChar('\n'));
    int textWidth = 0;
    for (const QString& line : lines) {
        textWidth = qMax(textWidth, fm.horizontalAdvance(line));
    }
    // +2 on each axis keeps the editor from scrolling or clipping the cursor
    const int height =
      lines.size() * fm.lineSpacing() + 2 * LABEL_PADDING_Y + 2;
    const int width = textWidth + 2 * LABEL_PADDING_X + 2;
    const QPoint center = bubbleCenter();
    QRect rect(center.x() + radius + LABEL_GAP,
               center.y() - height / 2,
               width,
               height);

    if (hasHighlight()) {
        rect.moveRight(center.x() - radius - LABEL_GAP);
        if (rect.left() < 0) {
            // Above the rectangle's top edge, right of the bubble
            rect.moveTopLeft(QPoint(center.x() + radius + LABEL_GAP,
                                    center.y() - height - LABEL_GAP));
        }
        if (rect.top() < 0) {
            rect.moveTopLeft(highlightRect().bottomLeft() +
                             QPoint(0, LABEL_GAP + qCeil(strokeWidth())));
        }
        return rect;
    }

    if (hasPointer() && points().second.x() >= center.x()) {
        rect.moveRight(center.x() - radius - LABEL_GAP);
    }
    if (areaWidth > 0 && rect.right() >= areaWidth) {
        rect.moveRight(center.x() - radius - LABEL_GAP);
    }
    if (rect.left() < 0) {
        rect.moveLeft(center.x() + radius + LABEL_GAP);
    }
    return rect;
}

int CircleCountTool::bubbleRadius() const
{
    return size() + THICKNESS_OFFSET;
}

bool CircleCountTool::hasPointer() const
{
    return m_style == CounterStyle::Line &&
           QLineF(points().first, points().second).length() >
             bubbleRadius() + PADDING_VALUE;
}

bool CircleCountTool::hasHighlight() const
{
    const QPoint diagonal = points().second - points().first;
    return m_style == CounterStyle::Highlight &&
           qAbs(diagonal.x()) > HIGHLIGHT_MIN_SIDE &&
           qAbs(diagonal.y()) > HIGHLIGHT_MIN_SIDE;
}

QRect CircleCountTool::highlightRect() const
{
    return QRect(points().first, points().second).normalized();
}

QPoint CircleCountTool::bubbleCenter() const
{
    return hasHighlight() ? highlightRect().topLeft() : points().first;
}

qreal CircleCountTool::strokeWidth() const
{
    return qMax(2.0, bubbleRadius() / 6.0);
}

bool CircleCountTool::editAreaContains(const QPoint& pos) const
{
    const int radius = bubbleRadius() + PADDING_VALUE;
    if (QLineF(bubbleCenter(), pos).length() <= radius) {
        return true;
    }
    return !m_label.isEmpty() && labelRect(m_label, m_areaWidth).contains(pos);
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
      QStringLiteral("QPlainTextEdit { background-color: %1; color: %2;"
                     " border: none; border-radius: %3px;"
                     " padding: %4px %5px; }")
        .arg(background.name(),
             text.name(),
             QString::number(LABEL_RADIUS),
             QString::number(LABEL_PADDING_Y),
             QString::number(LABEL_PADDING_X)));
}

void CircleCountTool::setEditMode(bool b)
{
    if (b) {
        m_labelBeforeEdit = m_label;
    }
    AbstractTwoPointTool::setEditMode(b);
}

// The capture asks right after leaving edit mode, so editMode() can't tell a
// reopened counter from a new one
bool CircleCountTool::isChanged()
{
    return !m_labelBeforeEdit.has_value() || m_label != *m_labelBeforeEdit;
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

CircleHighlightTool::CircleHighlightTool(QObject* parent)
  : CircleCountTool(parent, CounterStyle::Highlight)
{}

QIcon CircleHighlightTool::icon(const QColor& background, bool inEditor) const
{
    Q_UNUSED(inEditor)
    return QIcon(iconPath(background) + "circlecount-highlight.svg");
}

QString CircleHighlightTool::name() const
{
    return QStringLiteral("Destaque numerado");
}

QString CircleHighlightTool::description() const
{
    return QStringLiteral(
      "Clique: só o número. Arraste: retângulo em volta do alvo");
}

CaptureTool* CircleHighlightTool::copy(QObject* parent)
{
    auto* tool = new CircleHighlightTool(parent);
    copyParams(this, tool);
    return tool;
}

CaptureTool::Type CircleHighlightTool::type() const
{
    return CaptureTool::TYPE_CIRCLECOUNT_HIGHLIGHT;
}
