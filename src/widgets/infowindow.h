// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2021-2022 Jeremy Borgman & Contributors

#pragma once

#include <QWidget>

// About Lumshot: version, system, license and the credit to Flameshot, which
// the GPL asks to keep visible
class InfoWindow : public QWidget
{
    Q_OBJECT

public:
    explicit InfoWindow(QWidget* parent = nullptr);

protected:
    void keyPressEvent(QKeyEvent* event) override;

private slots:
    void copyInfo();
};

QString generateKernelString();
