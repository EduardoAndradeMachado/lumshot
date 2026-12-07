// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QDialog>

class QPushButton;
class QVBoxLayout;

// Lists the settings that keep Lumshot from going on (a bad value or an
// unknown key) and fixes them one by one or all at once
class ConfigResolver : public QDialog
{
public:
    explicit ConfigResolver(QWidget* parent = nullptr);

private:
    void populate();

    QVBoxLayout* m_root = nullptr;
    QWidget* m_header = nullptr;
    QWidget* m_rows = nullptr;
    QPushButton* m_fixAll = nullptr;
    QStringList m_wrongValues;
    QStringList m_unknownKeys;
};
