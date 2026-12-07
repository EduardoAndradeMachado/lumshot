// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2020 Yurii Puchkov at Namecheap & Contributors

#include "setshortcutwidget.h"
#include "widgets/lumshotdialog.h"

#include <QKeyEvent>
#include <QLabel>
#include <QLayout>
#include <QTimer>

SetShortcutDialog::SetShortcutDialog(QDialog* parent,
                                     const QString& shortcutName,
                                     const QString& actionTitle)
  : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Trocar atalho"));
    LumshotDialog::style(this, 380);
    m_ks = QKeySequence();

    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(22, 20, 22, 20);
    m_layout->setSpacing(16);
    m_layout->addWidget(LumshotDialog::header(
      this,
      QStringLiteral("lancador"),
      actionTitle.isEmpty() ? QStringLiteral("Aperte a nova tecla")
                            : QStringLiteral("Nova tecla para %1").arg(actionTitle),
      QStringLiteral("Pode combinar com Ctrl, Shift ou Alt.")));

    auto* waiting = new QLabel(QStringLiteral("Aguardando…"), this);
    waiting->setObjectName(QStringLiteral("keycap"));
    waiting->setAlignment(Qt::AlignCenter);
    m_layout->addWidget(waiting, 0, Qt::AlignHCenter);

#if defined(Q_OS_MACOS)
    QString msg = QStringLiteral("Esc cancela · ⌘+Backspace remove o atalho");
#else
    QString msg = QStringLiteral("Esc cancela · Backspace remove o atalho");
#endif
    if (shortcutName == "TAKE_SCREENSHOT" || shortcutName == "SCREENSHOT_HISTORY") {
        msg += QStringLiteral("\nA nova tecla vale depois de reiniciar o Lumshot.");
    }
    auto* infoBottom = new QLabel(msg, this);
    infoBottom->setObjectName(QStringLiteral("hint"));
    infoBottom->setAlignment(Qt::AlignCenter);
    m_layout->addWidget(infoBottom);

    // 0ms Delay: Event loop waits until after show(); widget fully initialized
    QTimer::singleShot(0, this, &SetShortcutDialog::startCapture);
}

void SetShortcutDialog::startCapture()
{
    grabKeyboard(); // Call AFTER show()!
    setFocus();
}

const QKeySequence& SetShortcutDialog::shortcut()
{
    return m_ks;
}

void SetShortcutDialog::keyPressEvent(QKeyEvent* ke)
{
    Qt::KeyboardModifiers mods = ke->modifiers();

    if (mods & Qt::ShiftModifier) {
        m_modifier += "Shift+";
    }
    if (mods & Qt::ControlModifier) {
        m_modifier += "Ctrl+";
    }
    if (mods & Qt::AltModifier) {
        m_modifier += "Alt+";
    }
    // ke->key() == Qt::Key_Meta required on Windows to grab Win key
    if (ke->modifiers() & Qt::MetaModifier || ke->key() == Qt::Key_Meta) {
        m_modifier += "Meta+";
    }

    QString key = QKeySequence(ke->key()).toString();
    m_ks = QKeySequence(m_modifier + key);
}

void SetShortcutDialog::keyReleaseEvent(QKeyEvent* event)
{
    if (m_ks == QKeySequence(Qt::Key_Escape)) {
        reject();
        return;
    }
    accept();
}

void SetShortcutDialog::accept()
{
    releaseKeyboard();
    QDialog::accept();
}

void SetShortcutDialog::reject()
{
    releaseKeyboard();
    QDialog::reject();
}
