// SPDX-License-Identifier: GPL-3.0-or-later

#include "lumshotdialog.h"
#include "utils/lumshottheme.h"

#include <QCheckBox>
#include <QDialog>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPainter>
#include <QPointer>
#include <QPalette>
#include <QPushButton>
#include <QScreen>
#include <QVBoxLayout>

namespace LumshotDialog {

void style(QWidget* window, int width)
{
    const bool dark = LumshotTheme::systemIsDark();
    window->setStyleSheet(LumshotTheme::dialogStyle(dark));
    window->setWindowIcon(LumshotTheme::windowIcon(dark));
    window->setWindowFlag(Qt::WindowContextHelpButtonHint, false);
    window->setWindowFlag(Qt::WindowMaximizeButtonHint, false);
    window->setFixedWidth(width);
    // Style sheets do not reach link colors; the palette does
    QPalette colors = window->palette();
    colors.setColor(QPalette::Link, LumshotTheme::palette(dark).ink);
    colors.setColor(QPalette::LinkVisited, LumshotTheme::palette(dark).ink);
    window->setPalette(colors);
}

QWidget* header(QWidget* parent,
                const QString& iconName,
                const QString& title,
                const QString& hint)
{
    const LumshotTheme::Palette p =
      LumshotTheme::palette(LumshotTheme::systemIsDark());
    auto* box = new QWidget(parent);
    auto* row = new QHBoxLayout(box);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(12);

    // The SVG icons are black; paint them in the ink color of the theme
    const qreal dpr = parent->devicePixelRatioF();
    QPixmap icon =
      QIcon(QStringLiteral(":img/material/black/menu-%1.svg").arg(iconName))
        .pixmap(QSize(18, 18) * dpr);
    icon.setDevicePixelRatio(dpr);
    QPainter painter(&icon);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(icon.rect(), p.ink);
    painter.end();

    auto* tile = new QLabel(box);
    tile->setObjectName(QStringLiteral("tile"));
    tile->setFixedSize(38, 38);
    tile->setAlignment(Qt::AlignCenter);
    tile->setPixmap(icon);
    row->addWidget(tile, 0, Qt::AlignTop);

    auto* texts = new QVBoxLayout();
    texts->setSpacing(2);
    auto* heading = new QLabel(title, box);
    heading->setObjectName(QStringLiteral("title"));
    heading->setWordWrap(true);
    texts->addWidget(heading);
    if (!hint.isEmpty()) {
        auto* sub = new QLabel(hint, box);
        sub->setObjectName(QStringLiteral("hint"));
        sub->setWordWrap(true);
        texts->addWidget(sub);
    }
    row->addLayout(texts, 1);
    return box;
}

namespace {

// Centered on the screen under the mouse: they often open with no parent
// window (from the tray), or over the capture, which spans every monitor
void centerOnScreen(QDialog* dialog)
{
    dialog->adjustSize();
    QScreen* screen = QGuiApplication::screenAt(QCursor::pos());
    if (!screen) {
        screen = QGuiApplication::primaryScreen();
    }
    if (!screen) {
        return;
    }
    QRect frame = dialog->frameGeometry();
    frame.moveCenter(screen->availableGeometry().center());
    dialog->move(frame.topLeft());
}

}

bool ask(QWidget* parent,
         const QString& iconName,
         const QString& title,
         const QString& text,
         const QString& primary,
         const QString& secondary,
         const QString& dontAskText,
         bool* dontAsk)
{
    // On the heap and watched: while it waits, the parent may be destroyed or
    // a new capture may close and delete every modal window
    QPointer<QDialog> dialog = new QDialog(parent);
    dialog->setWindowTitle(QStringLiteral("Lumshot"));
    style(dialog);
    auto* layout = new QVBoxLayout(dialog);
    layout->setContentsMargins(22, 20, 22, 18);
    layout->setSpacing(18);
    layout->addWidget(header(dialog, iconName, title, text));

    QPointer<QCheckBox> check;
    if (!dontAskText.isEmpty()) {
        check = new QCheckBox(dontAskText, dialog);
        check->setCursor(Qt::PointingHandCursor);
        layout->addWidget(check);
    }

    auto* actions = new QHBoxLayout();
    actions->addStretch();
    if (!secondary.isEmpty()) {
        auto* no = new QPushButton(secondary, dialog);
        no->setObjectName(QStringLiteral("secondary"));
        no->setCursor(Qt::PointingHandCursor);
        QObject::connect(no, &QPushButton::clicked, dialog, &QDialog::reject);
        actions->addWidget(no);
    }
    auto* yes = new QPushButton(primary, dialog);
    yes->setObjectName(QStringLiteral("primary"));
    yes->setCursor(Qt::PointingHandCursor);
    yes->setDefault(true);
    QObject::connect(yes, &QPushButton::clicked, dialog, &QDialog::accept);
    actions->addWidget(yes);
    layout->addLayout(actions);

    centerOnScreen(dialog);
    const bool accepted = dialog->exec() == QDialog::Accepted && dialog;
    if (check && dontAsk) {
        *dontAsk = check->isChecked();
    }
    delete dialog;
    return accepted;
}

void inform(QWidget* parent,
            const QString& iconName,
            const QString& title,
            const QString& text)
{
    ask(parent, iconName, title, text, QStringLiteral("OK"), QString());
}

}
