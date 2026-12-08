// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#pragma once

#include "tools/abstracttwopointtool.h"

#include <QPointer>

#include <optional>

class QPlainTextEdit;

class CircleCountTool : public AbstractTwoPointTool
{
    Q_OBJECT
public:
    explicit CircleCountTool(QObject* parent = nullptr);

    QIcon icon(const QColor& background, bool inEditor) const override;
    QString name() const override;
    QString description() const override;
    QString info() override;
    bool isValid() const override;

    QRect mousePreviewRect(const CaptureContext& context) const override;
    QRect boundingRect() const override;

    CaptureTool* copy(QObject* parent = nullptr) override;
    void process(QPainter& painter, const QPixmap& pixmap) override;
    void paintMousePreview(QPainter& painter,
                           const CaptureContext& context) override;
    bool handleMouseWheelEvent(int, bool, CaptureContext& ctx) override;
    // Inline editor for the optional label written next to the bubble
    QWidget* widget() override;
    // Bubble or label: the click that reopens the counter for editing
    bool editAreaContains(const QPoint& pos) const;
    void setEditMode(bool b) override;
    bool isChanged() override;

protected:
    enum class CounterStyle
    {
        // Dragging draws a thin line from the bubble to a dot on the target
        Line,
        // Dragging draws a rectangle with the bubble on its top-left corner
        Highlight,
    };

    CircleCountTool(QObject* parent, CounterStyle style);
    CaptureTool::Type type() const override;
    void copyParams(const CircleCountTool* from, CircleCountTool* to);

public slots:
    void drawStart(const CaptureContext& context) override;
    void pressed(CaptureContext& context) override;
    void onColorChanged(const QColor& c) override;
    void onSizeChanged(int size) override;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    int bubbleRadius() const;
    bool hasPointer() const;
    bool hasHighlight() const;
    QRect highlightRect() const;
    QPoint bubbleCenter() const;
    qreal strokeWidth() const;
    QFont labelFont() const;
    QRect labelRect(const QString& text, int areaWidth) const;
    void updateEditor();
    void requestCommit();

    QString m_tempString;
    bool m_valid;
    QString m_label;
    CounterStyle m_style;
    // Empty until the counter is reopened for editing
    std::optional<QString> m_labelBeforeEdit;
    // Width of the capture, to flip the label to the left near the edge
    int m_areaWidth = 0;
    QPointer<QPlainTextEdit> m_editor;
};

class CircleHighlightTool : public CircleCountTool
{
    Q_OBJECT
public:
    explicit CircleHighlightTool(QObject* parent = nullptr);

    QIcon icon(const QColor& background, bool inEditor) const override;
    QString name() const override;
    QString description() const override;
    CaptureTool* copy(QObject* parent = nullptr) override;

protected:
    CaptureTool::Type type() const override;
};
