// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#pragma once

#include "capturetoolbutton.h"
#include <QObject>
#include <QRect>
#include <QVector>

class CaptureToolButton;
class QFrame;
class QPoint;

// Lays the buttons out as two toolbars attached to the selection: a vertical
// column with the final actions (copy, save... exit last) and a horizontal row
// with the drawing tools.
class ButtonHandler : public QObject
{
    Q_OBJECT
public:
    ButtonHandler(const QVector<CaptureToolButton*>&,
                  QObject* parent = nullptr);
    explicit ButtonHandler(QObject* parent = nullptr);

    bool isVisible() const;
    bool buttonsAreInside() const;
    size_t size() const;

    void setButtons(const QVector<CaptureToolButton*>&);
    bool contains(const QPoint& p) const;
    void updateScreenRegions(const QVector<QRect>& rects);
    void updateScreenRegions(const QRect& rect);

public slots:
    void updatePosition(const QRect& selection);
    void hide();
    void show();

private:
    QRect screenAreaFor(const QRect& selection) const;
    QRect placeColumn(const QRect& selection, const QRect& area, QSize size);
    QRect placeRow(const QRect& selection,
                   const QRect& area,
                   QSize size,
                   const QRect& avoid);
    QSize barSize(int count, Qt::Orientation orientation) const;
    void layoutBar(const QVector<CaptureToolButton*>& buttons,
                   QFrame* panel,
                   const QRect& bar,
                   Qt::Orientation orientation);
    QFrame* createPanel(QWidget* parent);

    QVector<CaptureToolButton*> m_vectorButtons;
    QVector<CaptureToolButton*> m_toolButtons;
    QVector<CaptureToolButton*> m_actionButtons;
    QFrame* m_toolPanel = nullptr;
    QFrame* m_actionPanel = nullptr;

    QVector<QRect> m_screenRegions;

    int m_buttonSize = 0;
    bool m_buttonsAreInside = false;
};
