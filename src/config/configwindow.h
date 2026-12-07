// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#pragma once

#include <QWidget>

#include <functional>

class QBoxLayout;
class QButtonGroup;
class QLabel;
class QLineEdit;
class QStackedWidget;
class QVBoxLayout;

// Settings in sections on a side bar (Captura, Salvar, Sistema, Atalhos,
// Avançado). Every control writes to ConfigHandler right away; there is no
// save button. Follows the Windows light/dark theme.
class ConfigWindow : public QWidget
{
    Q_OBJECT
public:
    explicit ConfigWindow(QWidget* parent = nullptr);

signals:
    void updateChildren();

protected:
    void keyPressEvent(QKeyEvent*) override;
    void closeEvent(QCloseEvent*) override;
    void resizeEvent(QResizeEvent*) override;

private:
    struct ShortcutRow
    {
        QWidget* row;
        QWidget* group;
        QWidget* heading;
        QString name;
    };

    QWidget* capturePage();
    QWidget* savePage();
    QWidget* systemPage();
    QWidget* shortcutsPage();
    QWidget* advancedPage();

    QWidget* page(const QString& title,
                  const QString& subtitle,
                  const QString& icon,
                  QVBoxLayout*& content,
                  QWidget* extra = nullptr);
    QWidget* group(QVBoxLayout* content, const QString& heading = {});
    QWidget* addRow(QWidget* group,
                    const QString& title,
                    const QString& hint,
                    const QString& icon = {});
    void addToggle(QWidget* group,
                   const QString& title,
                   const QString& hint,
                   std::function<bool()> get,
                   std::function<void(bool)> set);
    void addShortcut(QWidget* group,
                     QWidget* heading,
                     const QString& icon,
                     const QString& title,
                     const QStringList& names);
    void addSection(const QString& name, const QString& icon, QWidget* page);
    void filterShortcuts(const QString& text);
    void applyTheme();
    void refresh();
    void placeOnScreen();

    void importConfiguration();
    void exportConfiguration();
    void resetConfiguration();

    bool m_dark;
    bool m_compact = false;
    QWidget* m_side;
    QBoxLayout* m_sideLayout;
    QButtonGroup* m_nav;
    QStackedWidget* m_pages;
    QWidget* m_errorBanner;
    QList<std::function<void()>> m_refreshers;
    // Icons drawn in the theme colors; recolored when the theme changes
    QList<std::function<void()>> m_iconPainters;
    QList<ShortcutRow> m_shortcutRows;
};
