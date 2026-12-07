// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2018 Alejandro Sirgo Rica & Contributors

#include "capturelauncher.h"
#include "./ui_capturelauncher.h"
#include "config/cacheutils.h"
#include "core/flameshot.h"
#include "core/qguiappcurrentscreen.h"
#include "utils/globalvalues.h"
#include "utils/lumshottheme.h"
#include "utils/screenshotsaver.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QMimeData>
#include <QScreen>

// https://github.com/KDE/spectacle/blob/941c1a517be82bed25d1254ebd735c29b0d2951c/src/Gui/KSWidget.cpp
// https://github.com/KDE/spectacle/blob/941c1a517be82bed25d1254ebd735c29b0d2951c/src/Gui/KSMainWindow.cpp

CaptureLauncher::CaptureLauncher(QDialog* parent)
  : QDialog(parent)
  , ui(new Ui::CaptureLauncher)
  , m_countdownTimer(new QTimer(this))
  , m_remainingSeconds(0)
{
    qApp->installEventFilter(this); // see eventFilter()
    ui->setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);
    bool ok;
    applyLumshotLook();

    ui->captureType->insertItem(
      1, QStringLiteral("Região"), CaptureRequest::GRAPHICAL_MODE);

#if defined(Q_OS_MACOS)
    // Following to MacOS philosophy (one application cannot be displayed on
    // more than one display)
    ui->captureType->insertItem(
      2, tr("Full Screen (Current Display)"), CaptureRequest::FULLSCREEN_MODE);
#else
    ui->captureType->insertItem(
      2, QStringLiteral("Tela inteira"), CaptureRequest::FULLSCREEN_MODE);
    const QList<QScreen*> screens = QGuiApplication::screens();
    for (int i = 0; i < screens.size(); ++i) {
        QScreen* screen = screens[i];
        QRect geom = screen->geometry();
        QString monitorText = QStringLiteral("Monitor %1 · %2×%3")
                                .arg(i + 1)
                                .arg(geom.width())
                                .arg(geom.height());
        ui->monitorSelection->addItem(monitorText, i);
    }
    // Select current screen by default
    QScreen* currentScreen = QGuiAppCurrentScreen().currentScreen();
    int currentIndex = screens.indexOf(currentScreen);
    if (currentIndex >= 0) {
        ui->monitorSelection->setCurrentIndex(currentIndex);
    }
#endif

#ifdef Q_OS_MACOS
    ui->monitorLabel->setVisible(false);
    ui->monitorSelection->setVisible(false);
#else
    if (screens.size() <= 1) {
        ui->monitorLabel->setVisible(false);
        ui->monitorSelection->setVisible(false);
    }
#endif

    ui->delayTime->setSpecialValueText(QStringLiteral("Sem atraso"));
    ui->launchButton->setFocus();

    ui->countdownLabel->setVisible(false);
    ui->countdownLabel->setAlignment(Qt::AlignCenter);

    // Connect countdown timer
    connect(m_countdownTimer,
            &QTimer::timeout,
            this,
            &CaptureLauncher::updateCountdown);

    // Function to add or remove plural to seconds
    connect(ui->delayTime,
            static_cast<void (QSpinBox::*)(int)>(&QSpinBox::valueChanged),
            this,
            [this](int val) {
                QString suffix =
                  val == 1 ? QStringLiteral(" segundo") : QStringLiteral(" segundos");
                this->ui->delayTime->setSuffix(suffix);
            });

    connect(ui->launchButton,
            &QPushButton::clicked,
            this,
            &CaptureLauncher::startCapture);

    connect(ui->captureType,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this,
            [this]() {
                auto mode = static_cast<CaptureRequest::CaptureMode>(
                  ui->captureType->currentData().toInt());
                if (mode == CaptureRequest::CaptureMode::GRAPHICAL_MODE) {
                    ui->sizeLabel->show();
                    ui->screenshotX->show();
                    ui->screenshotY->show();
                    ui->screenshotWidth->show();
                    ui->screenshotHeight->show();
                } else {
                    ui->sizeLabel->hide();
                    ui->screenshotX->hide();
                    ui->screenshotY->hide();
                    ui->screenshotWidth->hide();
                    ui->screenshotHeight->hide();
                }
            });

    loadLastRegion();
    // Keep the region inputs in sync with the last accepted selection, also
    // for captures started outside the launcher (tray icon, `flameshot gui`)
    connect(Flameshot::instance(),
            &Flameshot::captureTaken,
            this,
            &CaptureLauncher::loadLastRegion);

    setMinimumWidth(480);
    // A short form: past this width the rows only stretch apart
    setMaximumWidth(640);
    segmentize(ui->captureType);
    segmentize(ui->monitorSelection);
    adjustSize();
    resize(520, height());
    setFixedHeight(sizeHint().height());
    show();
    raise();
    activateWindow();
    // Call show() first, otherwise the correct geometry cannot be fetched
    // for centering the window on the screen
    QRect position = frameGeometry();
    QScreen* screen = QGuiAppCurrentScreen().currentScreen();
    position.moveCenter(screen->availableGeometry().center());
    move(position.topLeft());
}

// HACK:
// https://github.com/KDE/spectacle/blob/fa1e780b8bf3df3ac36c410b9ece4ace041f401b/src/Gui/KSMainWindow.cpp#L70
void CaptureLauncher::startCapture()
{
    ui->launchButton->setEnabled(false);

    int delaySeconds = ui->delayTime->value();

    if (delaySeconds > 0) {
        m_remainingSeconds = delaySeconds;
        ui->countdownLabel->setVisible(true);
        ui->countdownLabel->setText(QString::number(m_remainingSeconds));
        m_countdownTimer->start(1000);
    } else {
        hide();
    }

    auto const additionalDelayToHideUI = 600;
    auto const secondsToMilliseconds = 1000;
    auto mode = static_cast<CaptureRequest::CaptureMode>(
      ui->captureType->currentData().toInt());
    CaptureRequest req(
      mode, additionalDelayToHideUI + delaySeconds * secondsToMilliseconds);

    if (mode == CaptureRequest::CaptureMode::GRAPHICAL_MODE) {
        req.setInitialSelection(QRect(ui->screenshotX->text().toInt(),
                                      ui->screenshotY->text().toInt(),
                                      ui->screenshotWidth->text().toInt(),
                                      ui->screenshotHeight->text().toInt()));
    }

#ifndef Q_OS_MACOS
    int selectedMonitor = ui->monitorSelection->currentData().toInt();
    req.setSelectedMonitor(selectedMonitor);
#else
    req.setSelectedMonitor(-1);
#endif

    connectCaptureSlots();
    Flameshot::instance()->requestCapture(req);
}

void CaptureLauncher::applyLumshotLook()
{
    const bool dark = LumshotTheme::systemIsDark();
    const LumshotTheme::Palette p = LumshotTheme::palette(dark);
    auto c = [](const QColor& color) { return color.name(); };

    setWindowTitle(QStringLiteral("Modo de captura"));
    setWindowIcon(QIcon(dark ? QStringLiteral(":img/app/lumshot-tray-dark.svg")
                             : QStringLiteral(":img/app/lumshot-tray-light.svg")));
    ui->modeLabel->setText(QStringLiteral("Modo de captura"));
    ui->areaLabel->setText(QStringLiteral("Área"));
    ui->delayLabel->setText(QStringLiteral("Atraso"));
    ui->monitorLabel->setText(QStringLiteral("Monitor"));
    ui->sizeLabel->setText(QStringLiteral("Região exata"));
    ui->launchButton->setText(QStringLiteral("Capturar"));
    ui->launchButton->setCursor(Qt::PointingHandCursor);
    const QList<QPair<QLineEdit*, QString>> fields = {
        { ui->screenshotWidth, QStringLiteral("Largura") },
        { ui->screenshotHeight, QStringLiteral("Altura") },
        { ui->screenshotX, QStringLiteral("X") },
        { ui->screenshotY, QStringLiteral("Y") },
    };
    for (const auto& [field, name] : fields) {
        field->setPlaceholderText(name);
        field->setToolTip(name);
        field->setAlignment(Qt::AlignCenter);
    }
    ui->launchButton->setObjectName(QStringLiteral("primary"));
    ui->launchButton->setDefault(true);
    ui->launchButton->setMinimumSize(140, 38);
    rebuildLayout();

    setStyleSheet(
      QStringLiteral(
        "QDialog { background: %1; }"
        "QWidget { color: %2; font-size: 13px; }"
        "QLabel { color: %3; }"
        "QLabel#heading { color: %2; font-size: 16px; font-weight: 600; padding-bottom: 6px; }"
        "QComboBox, QSpinBox, QLineEdit { border: 1px solid %4; border-radius: 7px;"
        " padding: 6px 9px; background: %5; color: %2; min-height: 18px; }"
        "QComboBox:focus, QSpinBox:focus, QLineEdit:focus { border-color: %6; }"
        "QComboBox::drop-down { border: none; width: 24px; }"
        "QComboBox::down-arrow { image: url(%7); width: 12px; height: 12px; }"
        "QComboBox QAbstractItemView { background: %5; color: %2; border: 1px solid %4;"
        " selection-background-color: %8; selection-color: %2; outline: none; }"
        "QSpinBox::up-button, QSpinBox::down-button { width: 0; border: none; }"
        "QPushButton#primary { background: %2; color: %1; border: none; border-radius: 8px;"
        " padding: 9px 22px; font-weight: 600; font-size: 13.5px; }"
        "QPushButton#secondary, QPushButton#step { background: %5; color: %2;"
        " border: 1px solid %4; border-radius: 8px; padding: 8px 16px; }"
        "QPushButton#step { padding: 0; font-size: 16px; min-width: 34px; max-width: 34px; min-height: 32px; }"
        "QPushButton#secondary:hover, QPushButton#step:hover { background: %8; }"
        "QLabel#caption { font-size: 11.5px; }"
        "QPushButton#primary:hover { background: %9; }"
        "QPushButton#primary:disabled { background: %4; color: %3; }"
        "#segment { border: 1px solid %4; border-radius: 8px; background: %5; }"
        "QPushButton#segOption { border: none; border-radius: 6px; padding: 6px 10px;"
        " background: transparent; color: %3; }"
        "QPushButton#segOption:hover { background: %8; color: %2; }"
        "QPushButton#segOption:checked { background: %2; color: %1; font-weight: 600; }")
        .arg(c(p.paper), c(p.ink), c(p.muted), c(p.field), c(p.card), c(p.accent),
             dark ? QStringLiteral(":img/material/white/menu-seta-baixo.svg")
                  : QStringLiteral(":img/material/black/menu-seta-baixo.svg"),
             c(p.hover))
        .arg(dark ? QStringLiteral("#ffffff") : QStringLiteral("#333333")));
    ui->countdownLabel->setStyleSheet(
      QStringLiteral("QLabel { font-size: 28px; font-weight: 700; color: %1; }").arg(c(p.accent)));
}

// The .ui layout packs everything tight; rebuilt as label/field rows with
// room, a stepper for the delay and the actions at the bottom right
void CaptureLauncher::rebuildLayout()
{
    delete layout();
    ui->modeLabel->hide();

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    auto* form = new QGridLayout();
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(12);
    form->setColumnMinimumWidth(0, 96);
    form->setColumnStretch(1, 1);
    int row = 0;
    form->addWidget(ui->areaLabel, row, 0);
    form->addWidget(ui->captureType, row++, 1);
    form->addWidget(ui->monitorLabel, row, 0);
    form->addWidget(ui->monitorSelection, row++, 1);

    auto* stepper = new QHBoxLayout();
    stepper->setSpacing(6);
    auto* less = new QPushButton(QStringLiteral("−"), this);
    auto* more = new QPushButton(QStringLiteral("+"), this);
    for (auto* button : { less, more }) {
        button->setObjectName(QStringLiteral("step"));
        button->setCursor(Qt::PointingHandCursor);
        button->setFocusPolicy(Qt::NoFocus);
    }
    connect(less, &QPushButton::clicked, ui->delayTime, &QSpinBox::stepDown);
    connect(more, &QPushButton::clicked, ui->delayTime, &QSpinBox::stepUp);
    ui->delayTime->setAlignment(Qt::AlignCenter);
    stepper->addWidget(less);
    stepper->addWidget(ui->delayTime, 1);
    stepper->addWidget(more);
    form->addWidget(ui->delayLabel, row, 0);
    form->addLayout(stepper, row++, 1);

    auto* region = new QGridLayout();
    region->setHorizontalSpacing(6);
    region->setVerticalSpacing(3);
    const QList<QPair<QLineEdit*, QString>> fields = {
        { ui->screenshotWidth, QStringLiteral("Largura") },
        { ui->screenshotHeight, QStringLiteral("Altura") },
        { ui->screenshotX, QStringLiteral("X") },
        { ui->screenshotY, QStringLiteral("Y") },
    };
    for (int i = 0; i < fields.size(); ++i) {
        auto* caption = new QLabel(fields.at(i).second, this);
        caption->setObjectName(QStringLiteral("caption"));
        caption->setAlignment(Qt::AlignCenter);
        fields.at(i).first->setMaximumWidth(QWIDGETSIZE_MAX);
        region->addWidget(caption, 0, i);
        region->addWidget(fields.at(i).first, 1, i);
        // The captions come and go with the fields
        connect(ui->captureType, &QComboBox::currentIndexChanged, caption, [this, caption]() {
            caption->setVisible(ui->captureType->currentData().toInt() ==
                                CaptureRequest::GRAPHICAL_MODE);
        });
    }
    form->addWidget(ui->sizeLabel, row, 0, Qt::AlignBottom);
    form->addLayout(region, row++, 1);
    root->addLayout(form);

    root->addWidget(ui->countdownLabel);
    root->addSpacing(4);

    auto* actions = new QHBoxLayout();
    actions->setSpacing(8);
    actions->addStretch();
    auto* cancel = new QPushButton(QStringLiteral("Cancelar"), this);
    cancel->setObjectName(QStringLiteral("secondary"));
    cancel->setCursor(Qt::PointingHandCursor);
    cancel->setMinimumHeight(38);
    connect(cancel, &QPushButton::clicked, this, &QDialog::close);
    actions->addWidget(cancel);
    actions->addWidget(ui->launchButton);
    root->addLayout(actions);

    // The height is always that of the rows, so the actions sit right below
    // them; refit once the region rows have been hidden or shown
    connect(ui->captureType, &QComboBox::currentIndexChanged, this, [this]() {
        QTimer::singleShot(0, this, [this]() { setFixedHeight(sizeHint().height()); });
    });
}

// Few options read better side by side than in a drop-down list; the combo
// box stays, hidden, as the source the capture code reads
void CaptureLauncher::segmentize(QComboBox* combo)
{
    auto* box = new QWidget(this);
    box->setObjectName(QStringLiteral("segment"));
    box->setAttribute(Qt::WA_StyledBackground);
    auto* boxLayout = new QHBoxLayout(box);
    boxLayout->setContentsMargins(2, 2, 2, 2);
    boxLayout->setSpacing(2);
    auto* group = new QButtonGroup(box);
    for (int i = 0; i < combo->count(); ++i) {
        auto* option = new QPushButton(combo->itemText(i), box);
        option->setObjectName(QStringLiteral("segOption"));
        option->setCheckable(true);
        option->setCursor(Qt::PointingHandCursor);
        option->setMinimumHeight(30);
        group->addButton(option, i);
        boxLayout->addWidget(option, 1);
    }
    if (QAbstractButton* current = group->button(combo->currentIndex())) {
        current->setChecked(true);
    }
    connect(group, &QButtonGroup::idClicked, combo, &QComboBox::setCurrentIndex);
    connect(combo, &QComboBox::currentIndexChanged, group, [group](int index) {
        if (QAbstractButton* button = group->button(index)) {
            button->setChecked(true);
        }
    });
    box->setVisible(!combo->isHidden());
    layout()->replaceWidget(combo, box, Qt::FindChildrenRecursively);
    combo->hide();
}

void CaptureLauncher::loadLastRegion()
{
    auto lastRegion = getLastRegion();
    ui->screenshotX->setText(QString::number(lastRegion.x()));
    ui->screenshotY->setText(QString::number(lastRegion.y()));
    ui->screenshotWidth->setText(QString::number(lastRegion.width()));
    ui->screenshotHeight->setText(QString::number(lastRegion.height()));
}

void CaptureLauncher::connectCaptureSlots() const
{
    connect(Flameshot::instance(),
            &Flameshot::captureTaken,
            this,
            &CaptureLauncher::onCaptureTaken);
    connect(Flameshot::instance(),
            &Flameshot::captureFailed,
            this,
            &CaptureLauncher::onCaptureFailed);
}

void CaptureLauncher::disconnectCaptureSlots() const
{
    // Hack for MacOS
    // for some strange reasons MacOS sends multiple "captureTaken" signals
    // (random number, usually from 1 up to 20).
    // So now it enables signal on "Capture new screenshot" button and disables
    // on first success of fail.
    disconnect(Flameshot::instance(),
               &Flameshot::captureTaken,
               this,
               &CaptureLauncher::onCaptureTaken);
    disconnect(Flameshot::instance(),
               &Flameshot::captureFailed,
               this,
               &CaptureLauncher::onCaptureFailed);
}

void CaptureLauncher::onCaptureTaken(QPixmap const& screenshot)
{
    // MacOS specific, more details in the function disconnectCaptureSlots()
    disconnectCaptureSlots();
    m_countdownTimer->stop();
    ui->countdownLabel->setVisible(false);

    auto mode = static_cast<CaptureRequest::CaptureMode>(
      ui->captureType->currentData().toInt());

    if (mode == CaptureRequest::FULLSCREEN_MODE) {
        saveToFilesystemGUI(screenshot);
    }
    ui->launchButton->setEnabled(true);
}

void CaptureLauncher::onCaptureFailed()
{
    // MacOS specific, more details in the function disconnectCaptureSlots()
    disconnectCaptureSlots();
    m_countdownTimer->stop();
    ui->countdownLabel->setVisible(false);
    show();
    ui->launchButton->setEnabled(true);
}

void CaptureLauncher::updateCountdown()
{
    m_remainingSeconds--;

    if (m_remainingSeconds > 0) {
        ui->countdownLabel->setText(QString::number(m_remainingSeconds));
    } else {
        m_countdownTimer->stop();
        ui->countdownLabel->setVisible(false);
        hide();
    }
}

CaptureLauncher::~CaptureLauncher()
{
    delete ui;
}
