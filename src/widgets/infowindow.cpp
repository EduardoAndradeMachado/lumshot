// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2021-2022 Jeremy Borgman & Contributors

#include "infowindow.h"
#include "core/flameshotdaemon.h"
#include "core/qguiappcurrentscreen.h"
#include "utils/globalvalues.h"
#include "utils/lumshottheme.h"
#include "widgets/lumshotdialog.h"

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QScreen>
#include <QVBoxLayout>

InfoWindow::InfoWindow(QWidget* parent)
  : QWidget(parent)
{
    setAttribute(Qt::WA_DeleteOnClose);
    setObjectName(QStringLiteral("lumshotWindow"));
    setAttribute(Qt::WA_StyledBackground);
    setWindowTitle(QStringLiteral("Sobre o Lumshot"));
    LumshotDialog::style(this, 440);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(26, 24, 26, 20);
    root->setSpacing(16);

    auto* brand = new QHBoxLayout();
    brand->setSpacing(16);
    auto* icon = new QLabel(this);
    const qreal dpr = devicePixelRatioF();
    QPixmap logo = QIcon(GlobalValues::iconPath()).pixmap(QSize(64, 64) * dpr);
    logo.setDevicePixelRatio(dpr);
    icon->setPixmap(logo);
    brand->addWidget(icon);
    auto* names = new QVBoxLayout();
    names->setSpacing(2);
    names->addStretch();
    auto* title = new QLabel(QStringLiteral("Lumshot"), this);
    title->setStyleSheet(QStringLiteral("font-size: 22px; font-weight: 700;"));
    names->addWidget(title);
    auto* tagline = new QLabel(QStringLiteral("Captura de tela rápida, leve e bonita."), this);
    tagline->setObjectName(QStringLiteral("hint"));
    names->addWidget(tagline);
    names->addStretch();
    brand->addLayout(names, 1);
    root->addLayout(brand);

    auto* card = new QFrame(this);
    card->setObjectName(QStringLiteral("card"));
    auto* grid = new QGridLayout(card);
    grid->setContentsMargins(14, 10, 14, 10);
    grid->setHorizontalSpacing(16);
    grid->setVerticalSpacing(8);
    const QList<QPair<QString, QString>> rows = {
        { QStringLiteral("Versão"),
          QStringLiteral(APP_VERSION " · " FLAMESHOT_GIT_HASH) },
        { QStringLiteral("Sistema"), generateKernelString().replace('\n', QStringLiteral(" · ")) },
        { QStringLiteral("Licença"), QStringLiteral("GNU GPL v3 ou posterior") },
    };
    for (int i = 0; i < rows.size(); ++i) {
        auto* label = new QLabel(rows[i].first, card);
        label->setObjectName(QStringLiteral("hint"));
        grid->addWidget(label, i, 0, Qt::AlignTop);
        auto* value = new QLabel(rows[i].second, card);
        value->setWordWrap(true);
        value->setTextInteractionFlags(Qt::TextSelectableByMouse);
        grid->addWidget(value, i, 1);
    }
    grid->setColumnStretch(1, 1);
    root->addWidget(card);

    auto* credit = new QLabel(
      QStringLiteral(
        "Lumshot é um projeto independente, baseado no "
        "<a href=\"https://github.com/flameshot-org/flameshot\">Flameshot</a> "
        "(© Alejandro Sirgo Rica e colaboradores), modificado em 2026.<br>"
        "Código-fonte: <a href=\"https://github.com/EduardoAndradeMachado/lumshot\">"
        "github.com/EduardoAndradeMachado/lumshot</a>"),
      this);
    credit->setObjectName(QStringLiteral("hint"));
    credit->setWordWrap(true);
    credit->setOpenExternalLinks(true);
    root->addWidget(credit);

    auto* actions = new QHBoxLayout();
    actions->addStretch();
    auto* copy = new QPushButton(QStringLiteral("Copiar informações"), this);
    copy->setObjectName(QStringLiteral("secondary"));
    copy->setCursor(Qt::PointingHandCursor);
    connect(copy, &QPushButton::clicked, this, &InfoWindow::copyInfo);
    actions->addWidget(copy);
    auto* close = new QPushButton(QStringLiteral("Fechar"), this);
    close->setObjectName(QStringLiteral("primary"));
    close->setCursor(Qt::PointingHandCursor);
    connect(close, &QPushButton::clicked, this, &QWidget::close);
    actions->addWidget(close);
    root->addLayout(actions);

    show();
    // Call show() first, otherwise the correct geometry cannot be fetched for
    // centering the window on the screen
    QRect position = frameGeometry();
    QScreen* screen = QGuiAppCurrentScreen().currentScreen();
    position.moveCenter(screen->availableGeometry().center());
    move(position.topLeft());
}

void InfoWindow::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape) {
        close();
    }
}

QString generateKernelString()
{
    QString kernelVersion =
      QSysInfo::kernelType() + ": " + QSysInfo::kernelVersion() + "\n" +
      QSysInfo::productType() + ": " + QSysInfo::productVersion();
    return kernelVersion;
}

void InfoWindow::copyInfo()
{
    FlameshotDaemon::copyToClipboard(GlobalValues::versionInfo() + "\n" +
                                     generateKernelString());
}
