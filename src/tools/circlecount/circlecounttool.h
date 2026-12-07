// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#pragma once

#include "tools/abstracttwopointtool.h"

#include <QPointer>

class QLineEdit;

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

protected:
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
    QFont labelFont() const;
    QRect labelRect(const QString& text, int areaWidth) const;
    void updateEditor();

    QString m_tempString;
    bool m_valid;
    QString m_label;
    // Width of the capture, to flip the label to the left near the edge
    int m_areaWidth = 0;
    QPointer<QLineEdit> m_editor;
};
