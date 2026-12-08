// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#include "configwindow.h"
#include "config/configresolver.h"
#include "config/setshortcutwidget.h"
#include "widgets/lumshotdialog.h"
#include "utils/confighandler.h"
#include "utils/filenamehandler.h"
#include "utils/lumshottheme.h"

#include <QAbstractButton>
#include <QApplication>
#include <QButtonGroup>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QImageWriter>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPointer>
#include <QSaveFile>
#include <QPushButton>
#include <QScrollArea>
#include <QSlider>
#include <QSpinBox>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QStyleHints>
#include <QCloseEvent>
#include <QResizeEvent>
#include <QCursor>
#include <QGuiApplication>
#include <QScreen>
#include <QSettings>
#include <QVBoxLayout>

namespace {

using LumshotTheme::Palette;

// Shared by the painted widgets; set by ConfigWindow::applyTheme
Palette g_palette = LumshotTheme::palette(true);

// The SVG icons are black or white; draw them in any color of the palette
QPixmap tinted(const QString& path, const QColor& color, int side, qreal dpr)
{
    QPixmap pixmap = QIcon(path).pixmap(QSize(side, side) * dpr);
    pixmap.setDevicePixelRatio(dpr);
    QPainter painter(&pixmap);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(pixmap.rect(), color);
    return pixmap;
}

// On/off switch: a rounded track with a sliding knob
class Toggle : public QAbstractButton
{
public:
    explicit Toggle(QWidget* parent = nullptr)
      : QAbstractButton(parent)
    {
        setObjectName(QStringLiteral("toggle"));
        setCheckable(true);
        setCursor(Qt::PointingHandCursor);
        setFixedSize(36, 20);
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(isChecked() ? g_palette.ink : g_palette.field);
        painter.drawRoundedRect(rect(), height() / 2.0, height() / 2.0);
        painter.setBrush(isChecked() ? g_palette.paper : QColor(Qt::white));
        const qreal side = height() - 4;
        const qreal x = isChecked() ? width() - side - 2 : 2;
        painter.drawEllipse(QRectF(x, 2, side, side));
    }
};

// A row that reacts to a click anywhere on it
class ClickableRow : public QWidget
{
public:
    explicit ClickableRow(QWidget* parent, std::function<void()> onClick)
      : QWidget(parent)
      , m_onClick(std::move(onClick))
    {
        setCursor(Qt::PointingHandCursor);
        setAttribute(Qt::WA_Hover);
    }

protected:
    void mouseReleaseEvent(QMouseEvent* e) override
    {
        if (e->button() == Qt::LeftButton && rect().contains(e->pos())) {
            m_onClick();
        }
    }

private:
    std::function<void()> m_onClick;
};

QLabel* hintLabel(const QString& text, QWidget* parent)
{
    auto* label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("hint"));
    label->setWordWrap(true);
    return label;
}

QString keyName(const QString& key)
{
    static const QHash<QString, QString> names = {
        { QStringLiteral("Left"), QStringLiteral("←") },
        { QStringLiteral("Right"), QStringLiteral("→") },
        { QStringLiteral("Up"), QStringLiteral("↑") },
        { QStringLiteral("Down"), QStringLiteral("↓") },
        { QStringLiteral("Return"), QStringLiteral("Enter") },
        { QStringLiteral("Del"), QStringLiteral("Delete") },
        { QStringLiteral("Esc"), QStringLiteral("Esc") },
    };
    return names.value(key, key);
}

// Shows a shortcut as key caps: Ctrl + Shift + Z
void fillKeys(QBoxLayout* layout, const QStringList& sequences)
{
    while (QLayoutItem* item = layout->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    bool any = false;
    for (const QString& sequence : sequences) {
        if (sequence.isEmpty()) {
            continue;
        }
        if (any) {
            auto* separator = new QLabel(QStringLiteral("·"));
            separator->setObjectName(QStringLiteral("keyJoin"));
            layout->addWidget(separator);
        }
        const QStringList keys =
          QKeySequence(sequence).toString(QKeySequence::NativeText).split('+');
        for (int i = 0; i < keys.size(); ++i) {
            if (i > 0) {
                auto* plus = new QLabel(QStringLiteral("+"));
                plus->setObjectName(QStringLiteral("keyJoin"));
                layout->addWidget(plus);
            }
            auto* cap = new QLabel(keyName(keys.at(i)));
            cap->setObjectName(QStringLiteral("keyCap"));
            cap->setAlignment(Qt::AlignCenter);
            layout->addWidget(cap);
        }
        any = true;
    }
    if (!any) {
        auto* none = new QLabel(QStringLiteral("Sem atalho"));
        none->setObjectName(QStringLiteral("noKey"));
        layout->addWidget(none);
    }
}

}

ConfigWindow::ConfigWindow(QWidget* parent)
  : QWidget(parent)
  , m_dark(qApp->styleHints()->colorScheme() == Qt::ColorScheme::Dark)
  , m_side(new QWidget(this))
  , m_nav(new QButtonGroup(this))
  , m_pages(new QStackedWidget(this))
  , m_errorBanner(new QWidget(this))
{
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowTitle(QStringLiteral("Configuração"));
    setObjectName(QStringLiteral("configWindow"));
    setMinimumSize(600, 420);
    g_palette = LumshotTheme::palette(m_dark);

    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    m_side->setObjectName(QStringLiteral("side"));
    m_side->setAttribute(Qt::WA_StyledBackground);
    m_side->setFixedWidth(200);
    m_sideLayout = new QVBoxLayout(m_side);
    m_sideLayout->setContentsMargins(10, 14, 10, 14);
    m_sideLayout->setSpacing(3);
    root->addWidget(m_side);

    auto* right = new QWidget(this);
    auto* rightLayout = new QVBoxLayout(right);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(0);

    // Shown while the configuration file has errors
    m_errorBanner->setObjectName(QStringLiteral("errorBanner"));
    m_errorBanner->setAttribute(Qt::WA_StyledBackground);
    auto* bannerLayout = new QHBoxLayout(m_errorBanner);
    bannerLayout->setContentsMargins(24, 10, 24, 10);
    bannerLayout->addWidget(new QLabel(
      QStringLiteral("O arquivo de configuração tem erros."), m_errorBanner));
    bannerLayout->addStretch();
    auto* resolve = new QPushButton(QStringLiteral("Resolver"), m_errorBanner);
    resolve->setObjectName(QStringLiteral("secondary"));
    resolve->setCursor(Qt::PointingHandCursor);
    connect(resolve, &QPushButton::clicked, this, []() {
        QPointer<ConfigResolver> resolver = new ConfigResolver();
        resolver->exec();
        delete resolver;
    });
    bannerLayout->addWidget(resolve);
    m_errorBanner->setVisible(ConfigHandler().hasError());
    rightLayout->addWidget(m_errorBanner);
    rightLayout->addWidget(m_pages, 1);
    root->addWidget(right, 1);

    addSection(QStringLiteral("Captura"), QStringLiteral("captura"), capturePage());
    addSection(QStringLiteral("Salvar"), QStringLiteral("pasta"), savePage());
    addSection(QStringLiteral("Sistema"), QStringLiteral("monitor"), systemPage());
    addSection(QStringLiteral("Atalhos"), QStringLiteral("lancador"), shortcutsPage());
    addSection(QStringLiteral("Avançado"), QStringLiteral("config"), advancedPage());
    m_sideLayout->addStretch();
    m_nav->button(0)->setChecked(true);
    connect(m_nav, &QButtonGroup::idClicked, m_pages, &QStackedWidget::setCurrentIndex);

    connect(ConfigHandler::getInstance(),
            &ConfigHandler::fileChanged,
            this,
            &ConfigWindow::updateChildren);
    connect(this, &ConfigWindow::updateChildren, this, &ConfigWindow::refresh);
    connect(ConfigHandler::getInstance(), &ConfigHandler::error, this, [this]() {
        m_errorBanner->show();
        m_pages->setEnabled(false);
    });
    connect(ConfigHandler::getInstance(), &ConfigHandler::errorResolved, this, [this]() {
        m_errorBanner->hide();
        m_pages->setEnabled(true);
        // The pages were last filled while in error, with default values
        refresh();
    });
    m_pages->setEnabled(!ConfigHandler().hasError());

    connect(qApp->styleHints(), &QStyleHints::colorSchemeChanged, this, [this]() {
        m_dark = qApp->styleHints()->colorScheme() == Qt::ColorScheme::Dark;
        applyTheme();
    });
    applyTheme();
    refresh();
    placeOnScreen();
}

namespace {
// Kept apart from lumshot.ini, which flags unknown keys as errors
QSettings savedWindowState()
{
    return QSettings(QCoreApplication::applicationDirPath() +
                       QStringLiteral("/lumshot-janela.ini"),
                     QSettings::IniFormat);
}
}

// The size and place the user left last time; otherwise a size that fits the
// screen under the mouse. Always fully inside an available screen area.
void ConfigWindow::placeOnScreen()
{
    const bool restored = restoreGeometry(savedWindowState().value(QStringLiteral("geometry")).toByteArray());
    QScreen* screen = restored ? QGuiApplication::screenAt(geometry().center()) : nullptr;
    if (!screen) {
        screen = QGuiApplication::screenAt(QCursor::pos());
    }
    if (!screen) {
        screen = QGuiApplication::primaryScreen();
    }
    if (!screen) {
        resize(QSize(840, 620));
        return;
    }
    const QRect area = screen->availableGeometry();
    QSize size = restored ? this->size() : QSize(840, 620);
    size = size.boundedTo(QSize(area.width() * 9 / 10, area.height() * 9 / 10))
             .expandedTo(minimumSize());
    resize(size);
    QRect frame(restored ? pos() : QPoint(), size);
    if (!restored || !area.contains(frame)) {
        frame.moveCenter(area.center());
    }
    move(frame.topLeft());
}

// Narrow windows keep the room for the content: the side bar shows icons
// only, with the names as tooltips
void ConfigWindow::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    const bool compact = width() < 780;
    if (compact == m_compact) {
        return;
    }
    m_compact = compact;
    m_side->setFixedWidth(compact ? 60 : 200);
    for (QAbstractButton* button : m_nav->buttons()) {
        const QString name = button->property("sectionName").toString();
        button->setText(compact ? QString() : name);
        button->setToolTip(compact ? name : QString());
    }
}

void ConfigWindow::closeEvent(QCloseEvent* event)
{
    savedWindowState().setValue(QStringLiteral("geometry"), saveGeometry());
    QWidget::closeEvent(event);
}

void ConfigWindow::addSection(const QString& name, const QString& icon, QWidget* page)
{
    auto* button = new QPushButton(name, m_side);
    button->setObjectName(QStringLiteral("nav"));
    button->setProperty("sectionName", name);
    button->setCheckable(true);
    button->setCursor(Qt::PointingHandCursor);
    button->setIconSize(QSize(17, 17));
    m_iconPainters << [this, button, icon]() {
        const QString path = QStringLiteral(":img/material/black/menu-%1.svg").arg(icon);
        QIcon both;
        both.addPixmap(tinted(path, g_palette.muted, 17, devicePixelRatioF()), QIcon::Normal, QIcon::Off);
        both.addPixmap(tinted(path, g_palette.ink, 17, devicePixelRatioF()), QIcon::Normal, QIcon::On);
        button->setIcon(both);
    };
    m_nav->addButton(button, m_pages->count());
    m_sideLayout->addWidget(button);
    m_pages->addWidget(page);
}

QWidget* ConfigWindow::page(const QString& title,
                            const QString& subtitle,
                            const QString& icon,
                            QVBoxLayout*& content,
                            QWidget* extra)
{
    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    // The pages fit the width; a horizontal bar only appeared because the
    // vertical one takes a few pixels
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto* body = new QWidget(scroll);
    body->setObjectName(QStringLiteral("pageBody"));
    auto* centering = new QHBoxLayout(body);
    centering->setContentsMargins(0, 0, 0, 0);
    // A readable column when maximized: long rows are hard to scan
    auto* inner = new QWidget(body);
    inner->setObjectName(QStringLiteral("pageBody"));
    inner->setMaximumWidth(820);
    centering->addStretch();
    centering->addWidget(inner, 100);
    centering->addStretch();
    content = new QVBoxLayout(inner);
    content->setContentsMargins(26, 22, 26, 24);
    content->setSpacing(8);

    auto* header = new QHBoxLayout();
    header->setSpacing(12);
    auto* tile = new QLabel(inner);
    tile->setObjectName(QStringLiteral("pageIcon"));
    tile->setFixedSize(38, 38);
    tile->setAlignment(Qt::AlignCenter);
    m_iconPainters << [this, tile, icon]() {
        tile->setPixmap(tinted(QStringLiteral(":img/material/black/menu-%1.svg").arg(icon),
                               g_palette.ink, 20, devicePixelRatioF()));
    };
    header->addWidget(tile);
    auto* titles = new QVBoxLayout();
    titles->setSpacing(0);
    auto* heading = new QLabel(title, inner);
    heading->setObjectName(QStringLiteral("heading"));
    heading->setWordWrap(true);
    titles->addWidget(heading);
    titles->addWidget(hintLabel(subtitle, inner));
    header->addLayout(titles, 1);
    if (extra) {
        header->addWidget(extra);
    }
    content->addLayout(header);
    content->addSpacing(6);
    scroll->setWidget(body);
    return scroll;
}

QWidget* ConfigWindow::group(QVBoxLayout* content, const QString& heading)
{
    if (!heading.isEmpty()) {
        auto* label = new QLabel(heading, this);
        label->setObjectName(QStringLiteral("groupHeading"));
        content->addSpacing(6);
        content->addWidget(label);
    }
    auto* box = new QWidget(this);
    box->setObjectName(QStringLiteral("group"));
    box->setAttribute(Qt::WA_StyledBackground);
    auto* layout = new QVBoxLayout(box);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    content->addWidget(box);
    return box;
}

QWidget* ConfigWindow::addRow(QWidget* group,
                              const QString& title,
                              const QString& hint,
                              const QString& icon)
{
    auto* row = new QWidget(group);
    row->setObjectName(group->layout()->count() == 0 ? QStringLiteral("firstRow")
                                                    : QStringLiteral("row"));
    row->setAttribute(Qt::WA_StyledBackground);
    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(14, 10, 14, 10);
    layout->setSpacing(12);
    if (!icon.isEmpty()) {
        auto* glyph = new QLabel(row);
        glyph->setFixedSize(18, 18);
        m_iconPainters << [this, glyph, icon]() {
            glyph->setPixmap(tinted(icon, g_palette.muted, 16, devicePixelRatioF()));
        };
        layout->addWidget(glyph);
    }
    auto* texts = new QVBoxLayout();
    texts->setSpacing(1);
    auto* titleLabel = new QLabel(title, row);
    titleLabel->setObjectName(QStringLiteral("rowTitle"));
    titleLabel->setWordWrap(true);
    texts->addWidget(titleLabel);
    if (!hint.isEmpty()) {
        texts->addWidget(hintLabel(hint, row));
    }
    layout->addLayout(texts, 1);
    group->layout()->addWidget(row);
    return row;
}

void ConfigWindow::addToggle(QWidget* group,
                             const QString& title,
                             const QString& hint,
                             std::function<bool()> get,
                             std::function<void(bool)> set)
{
    QWidget* row = addRow(group, title, hint);
    auto* toggle = new Toggle(row);
    row->layout()->addWidget(toggle);
    connect(toggle, &QAbstractButton::toggled, this, [set](bool on) { set(on); });
    m_refreshers << [toggle, get]() {
        const QSignalBlocker blocker(toggle);
        toggle->setChecked(get());
        toggle->update();
    };
}

QWidget* ConfigWindow::capturePage()
{
    QVBoxLayout* content = nullptr;
    QWidget* result = page(QStringLiteral("Captura"),
                           QStringLiteral("O que acontece quando você aperta a tecla de captura"),
                           QStringLiteral("captura"),
                           content);

    QWidget* first = group(content);
    QWidget* keyRow = addRow(first,
                             QStringLiteral("Tecla de captura"),
                             QStringLiteral("Abre a seleção em qualquer tela"),
                             QStringLiteral(":img/material/black/menu-captura.svg"));
    auto* keys = new QWidget(keyRow);
    auto* keysLayout = new QHBoxLayout(keys);
    keysLayout->setContentsMargins(0, 0, 0, 0);
    keysLayout->setSpacing(4);
    keyRow->layout()->addWidget(keys);
    auto* change = new QPushButton(QStringLiteral("Trocar"), keyRow);
    change->setObjectName(QStringLiteral("secondary"));
    change->setCursor(Qt::PointingHandCursor);
    connect(change, &QPushButton::clicked, this, [this]() {
        m_nav->button(3)->click();
    });
    keyRow->layout()->addWidget(change);
    m_refreshers << [keysLayout]() {
        fillKeys(keysLayout, { ConfigHandler().shortcut(QStringLiteral("TAKE_SCREENSHOT")) });
    };

    QWidget* formatRow = addRow(first,
                                QStringLiteral("Formato ao copiar"),
                                QStringLiteral("PNG mantém a qualidade; JPG gera arquivos menores"),
                                QStringLiteral(":img/material/black/content-copy.svg"));
    auto* segment = new QWidget(formatRow);
    segment->setObjectName(QStringLiteral("segment"));
    segment->setAttribute(Qt::WA_StyledBackground);
    auto* segLayout = new QHBoxLayout(segment);
    segLayout->setContentsMargins(2, 2, 2, 2);
    segLayout->setSpacing(2);
    auto* formats = new QButtonGroup(segment);
    for (const QString& name : { QStringLiteral("PNG"), QStringLiteral("JPG") }) {
        auto* option = new QPushButton(name, segment);
        option->setObjectName(QStringLiteral("segOption"));
        option->setCheckable(true);
        option->setCursor(Qt::PointingHandCursor);
        option->setFixedWidth(54);
        formats->addButton(option, formats->buttons().size());
        segLayout->addWidget(option);
    }
    connect(formats, &QButtonGroup::idClicked, this, [](int id) {
        ConfigHandler().setUseJpgForClipboard(id == 1);
    });
    formatRow->layout()->addWidget(segment);
    m_refreshers << [formats]() {
        formats->button(ConfigHandler().useJpgForClipboard() ? 1 : 0)->setChecked(true);
    };

    QWidget* copy = group(content, QStringLiteral("Ao copiar e salvar"));
    addToggle(copy, QStringLiteral("Copiar com duplo clique na seleção"), {},
              [] { return ConfigHandler().copyOnDoubleClick(); },
              [](bool on) { ConfigHandler().setCopyOnDoubleClick(on); });
    addToggle(copy, QStringLiteral("Salvar também ao copiar"),
              QStringLiteral("Guarda um arquivo na pasta padrão toda vez que copiar"),
              [] { return ConfigHandler().saveAfterCopy(); },
              [](bool on) { ConfigHandler().setSaveAfterCopy(on); });
    addToggle(copy, QStringLiteral("Copiar o caminho do arquivo depois de salvar"), {},
              [] { return ConfigHandler().copyPathAfterSave(); },
              [](bool on) { ConfigHandler().setCopyPathAfterSave(on); });

    QWidget* selection = group(content, QStringLiteral("Seleção"));
    addToggle(selection, QStringLiteral("Lupa ao selecionar"),
              QStringLiteral("Mostra os pixels sob o cursor"),
              [] { return ConfigHandler().showMagnifier(); },
              [](bool on) { ConfigHandler().setShowMagnifier(on); });
    addToggle(selection, QStringLiteral("Lupa quadrada"), {},
              [] { return ConfigHandler().squareMagnifier(); },
              [](bool on) { ConfigHandler().setSquareMagnifier(on); });
    addToggle(selection, QStringLiteral("Começar com a última região"),
              QStringLiteral("A seleção abre onde estava na captura anterior"),
              [] { return ConfigHandler().saveLastRegion(); },
              [](bool on) { ConfigHandler().setSaveLastRegion(on); });
    addToggle(selection, QStringLiteral("Confirmar antes de sair com Esc"), {},
              [] { return ConfigHandler().showQuitPrompt(); },
              [](bool on) { ConfigHandler().setShowQuitPrompt(on); });
    content->addStretch();
    return result;
}

QWidget* ConfigWindow::savePage()
{
    QVBoxLayout* content = nullptr;
    QWidget* result = page(QStringLiteral("Salvar"),
                           QStringLiteral("Onde e com que nome as capturas são gravadas"),
                           QStringLiteral("pasta"),
                           content);

    QWidget* first = group(content);
    QWidget* folderRow = addRow(first, QStringLiteral("Pasta padrão"), {},
                                QStringLiteral(":img/material/black/menu-pasta.svg"));
    auto* folder = new QLineEdit(folderRow);
    folder->setReadOnly(true);
    folder->setMinimumWidth(140);
    auto* change = new QPushButton(QStringLiteral("Alterar…"), folderRow);
    change->setObjectName(QStringLiteral("secondary"));
    change->setCursor(Qt::PointingHandCursor);
    connect(change, &QPushButton::clicked, this, [this, folder]() {
        const QString chosen = QFileDialog::getExistingDirectory(
          this, QStringLiteral("Escolher pasta"), folder->text());
        if (!chosen.isEmpty()) {
            ConfigHandler().setSavePath(chosen);
            folder->setText(QDir::toNativeSeparators(chosen));
        }
    });
    // The path gets the room left on the row, more than the title
    folder->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    static_cast<QBoxLayout*>(folderRow->layout())->addWidget(folder, 3);
    folderRow->layout()->addWidget(change);
    m_refreshers << [folder]() {
        const QString path = ConfigHandler().savePath();
        folder->setText(QDir::toNativeSeparators(
          path.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::PicturesLocation)
                         : path));
    };

    addToggle(first, QStringLiteral("Salvar direto nessa pasta"),
              QStringLiteral("Sem perguntar onde salvar"),
              [] { return ConfigHandler().savePathFixed(); },
              [](bool on) { ConfigHandler().setSavePathFixed(on); });

    QWidget* extRow = addRow(first, QStringLiteral("Formato do arquivo"), {});
    auto* extension = new QComboBox(extRow);
    LumshotTheme::useStyledPopup(extension);
    extension->setMinimumWidth(110);
    // Only the formats people use for screenshots, among the ones Qt writes
    const QList<QByteArray> writable = QImageWriter::supportedImageFormats();
    for (const char* format : { "png", "jpg", "webp", "bmp", "tiff" }) {
        if (writable.contains(format)) {
            extension->addItem(QString::fromLatin1(format));
        }
    }
    connect(extension, &QComboBox::currentTextChanged, this, [](const QString& ext) {
        ConfigHandler().setSaveAsFileExtension(ext);
    });
    extRow->layout()->addWidget(extension);
    m_refreshers << [extension]() {
        const QSignalBlocker blocker(extension);
        const int index = extension->findText(ConfigHandler().saveAsFileExtension());
        extension->setCurrentIndex(index >= 0 ? index
                                              : extension->findText(QStringLiteral("png")));
    };

    QWidget* naming = group(content, QStringLiteral("Nome do arquivo"));
    auto* nameRow = new QWidget(naming);
    nameRow->setObjectName(QStringLiteral("firstRow"));
    nameRow->setAttribute(Qt::WA_StyledBackground);
    auto* nameLayout = new QVBoxLayout(nameRow);
    nameLayout->setContentsMargins(14, 12, 14, 14);
    nameLayout->setSpacing(8);

    // Ready-made names: picking one replaces the whole pattern
    auto* models = new QComboBox(nameRow);
    LumshotTheme::useStyledPopup(models);
    models->addItem(QStringLiteral("Escolher um modelo pronto…"));
    const QStringList presets = {
        QStringLiteral("Screenshot_{n}"),
        QStringLiteral("lumshot_%Y-%m-%d_%H-%M-%S"),
        QStringLiteral("%Y-%m-%d %H.%M.%S"),
        QStringLiteral("Captura %d-%m-%Y às %Hh%M"),
        QStringLiteral("{timestamp}"),
    };
    const auto describe = [](const QString& preset) {
        if (preset.contains(QStringLiteral("{n}"))) {
            return QStringLiteral("Screenshot_1, Screenshot_2, Screenshot_3…");
        }
        if (preset == QLatin1String("{timestamp}")) {
            return FileNameHandler().parseFilename(preset) +
                   QStringLiteral("  (segundos desde 1970)");
        }
        return FileNameHandler().parseFilename(preset);
    };
    for (const QString& preset : presets) {
        models->addItem(describe(preset), preset);
    }
    nameLayout->addWidget(models);

    auto* pattern = new QLineEdit(nameRow);
    pattern->setPlaceholderText(QStringLiteral("Nome do arquivo"));
    nameLayout->addWidget(pattern);

    // Pieces inserted where the cursor is, instead of typing the codes
    nameLayout->addWidget(hintLabel(QStringLiteral("Inserir no nome:"), nameRow));
    const QList<QPair<QString, QString>> pieces = {
        { QStringLiteral("Data"), QStringLiteral("%Y-%m-%d") },
        { QStringLiteral("Horário"), QStringLiteral("%H-%M-%S") },
        { QStringLiteral("Ano"), QStringLiteral("%Y") },
        { QStringLiteral("Mês"), QStringLiteral("%m") },
        { QStringLiteral("Dia"), QStringLiteral("%d") },
        { QStringLiteral("Hora"), QStringLiteral("%H") },
        { QStringLiteral("Minuto"), QStringLiteral("%M") },
        { QStringLiteral("Segundo"), QStringLiteral("%S") },
        { QStringLiteral("Número"), QStringLiteral("{n}") },
        { QStringLiteral("Timestamp"), QStringLiteral("{timestamp}") },
    };
    // Two rows of five, so they fit narrow windows
    auto* chips = new QWidget(nameRow);
    auto* chipsLayout = new QVBoxLayout(chips);
    chipsLayout->setContentsMargins(0, 0, 0, 0);
    chipsLayout->setSpacing(6);
    QHBoxLayout* chipRows[2] = { new QHBoxLayout(), new QHBoxLayout() };
    for (QHBoxLayout* chipRow : chipRows) {
        chipRow->setSpacing(6);
        chipsLayout->addLayout(chipRow);
    }
    for (int i = 0; i < pieces.size(); ++i) {
        auto* chip = new QPushButton(pieces.at(i).first, chips);
        chip->setObjectName(QStringLiteral("chip"));
        chip->setCursor(Qt::PointingHandCursor);
        chip->setToolTip(pieces.at(i).second == QLatin1String("{n}")
                           ? QStringLiteral("1, 2, 3… o próximo número livre na pasta")
                           : FileNameHandler().parseFilename(pieces.at(i).second));
        const QString code = pieces.at(i).second;
        connect(chip, &QPushButton::clicked, this, [pattern, code]() {
            pattern->insert(code);
            pattern->setFocus();
            ConfigHandler().setFilenamePattern(pattern->text());
        });
        chip->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        chipRows[i / 5]->addWidget(chip);
    }
    for (QHBoxLayout* chipRow : chipRows) {
        chipRow->addStretch();
    }
    nameLayout->addWidget(chips);

    auto* preview = new QLabel(nameRow);
    preview->setObjectName(QStringLiteral("preview"));
    preview->setWordWrap(true);
    nameLayout->addWidget(preview);
    naming->layout()->addWidget(nameRow);

    // Resolved in the save folder, so {n} shows the number the next capture gets
    auto updatePreview = [pattern, preview, extension, folder]() {
        preview->setText(QStringLiteral("Vai ficar assim:  <b>%1</b>")
                           .arg(FileNameHandler()
                                  .previewName(pattern->text(),
                                               QDir::fromNativeSeparators(folder->text()),
                                               extension->currentText())
                                  .toHtmlEscaped()));
    };
    connect(folder, &QLineEdit::textChanged, this, updatePreview);
    connect(pattern, &QLineEdit::textChanged, this, updatePreview);
    connect(extension, &QComboBox::currentTextChanged, this, updatePreview);
    connect(pattern, &QLineEdit::editingFinished, this, [pattern]() {
        ConfigHandler().setFilenamePattern(pattern->text());
    });
    connect(models, &QComboBox::activated, this, [models, pattern](int index) {
        if (index <= 0) {
            return;
        }
        pattern->setText(models->itemData(index).toString());
        ConfigHandler().setFilenamePattern(pattern->text());
        models->setCurrentIndex(0);
    });
    m_refreshers << [pattern, updatePreview]() {
        if (!pattern->hasFocus()) {
            pattern->setText(ConfigHandler().filenamePattern());
        }
        updatePreview();
    };
    content->addStretch();
    return result;
}

QWidget* ConfigWindow::systemPage()
{
    QVBoxLayout* content = nullptr;
    QWidget* result = page(QStringLiteral("Sistema"),
                           QStringLiteral("Como o Lumshot convive com o Windows"),
                           QStringLiteral("monitor"),
                           content);
    QWidget* first = group(content);
    addToggle(first, QStringLiteral("Iniciar com o Windows"),
              QStringLiteral("Fica pronto na bandeja assim que você entra"),
              [] { return ConfigHandler().startupLaunch(); },
              [](bool on) { ConfigHandler().setStartupLaunch(on); });
    addToggle(first, QStringLiteral("Ícone na bandeja"), {},
              [] { return !ConfigHandler().disabledTrayIcon(); },
              [](bool on) { ConfigHandler().setDisabledTrayIcon(!on); });
    addToggle(first, QStringLiteral("Mostrar notificações"),
              QStringLiteral("Avisos de captura copiada e de arquivo salvo"),
              [] { return ConfigHandler().showDesktopNotification(); },
              [](bool on) { ConfigHandler().setShowDesktopNotification(on); });
    addToggle(first, QStringLiteral("Liberar memória quando não estiver em uso"),
              QStringLiteral("Fecha o processo entre capturas; a primeira demora um pouco mais"),
              [] { return ConfigHandler().autoCloseIdleDaemon(); },
              [](bool on) { ConfigHandler().setAutoCloseIdleDaemon(on); });
    content->addStretch();
    return result;
}

void ConfigWindow::addShortcut(QWidget* group,
                               QWidget* heading,
                               const QString& icon,
                               const QString& title,
                               const QStringList& names)
{
    // Rows that combine several entries (the four arrows) are only shown
    const bool editable = names.size() == 1;
    auto* row = editable ? static_cast<QWidget*>(new ClickableRow(group, [this, names, title]() {
        QPointer<SetShortcutDialog> dialog = new SetShortcutDialog(nullptr, names.first(), title);
        if (dialog->exec() != 0 && dialog) {
            QKeySequence value = dialog->shortcut();
            // Backspace in the dialog clears the shortcut
            if (value == QKeySequence(Qt::Key_Backspace)) {
                value = QKeySequence();
            }
            if (!ConfigHandler().setShortcut(names.first(), value.toString())) {
                LumshotDialog::inform(this, QStringLiteral("lancador"),
                                      QStringLiteral("Essa tecla não pode ser usada"),
                                      QStringLiteral("Ela já está em uso por outra ação ou é "
                                                     "reservada. Escolha outra."));
            }
            refresh();
        }
        delete dialog;
    }))
                         : new QWidget(group);
    row->setObjectName(group->layout()->count() == 0 ? QStringLiteral("firstShortcut")
                                                    : QStringLiteral("shortcut"));
    row->setAttribute(Qt::WA_StyledBackground);
    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(14, 8, 14, 8);
    layout->setSpacing(12);
    auto* glyph = new QLabel(row);
    glyph->setFixedSize(18, 18);
    m_iconPainters << [this, glyph, icon]() {
        glyph->setPixmap(tinted(icon, g_palette.muted, 16, devicePixelRatioF()));
    };
    layout->addWidget(glyph);
    auto* label = new QLabel(title, row);
    label->setObjectName(QStringLiteral("rowTitle"));
    label->setWordWrap(true);
    layout->addWidget(label, 1);
    auto* keys = new QWidget(row);
    auto* keysLayout = new QHBoxLayout(keys);
    keysLayout->setContentsMargins(0, 0, 0, 0);
    keysLayout->setSpacing(4);
    layout->addWidget(keys);
    auto* edit = new QLabel(row);
    edit->setFixedSize(16, 16);
    if (editable) {
        edit->setToolTip(QStringLiteral("Clique para trocar"));
        m_iconPainters << [this, edit]() {
            edit->setPixmap(tinted(QStringLiteral(":img/material/black/menu-editar.svg"),
                                   g_palette.muted, 14, devicePixelRatioF()));
        };
    }
    layout->addWidget(edit);
    group->layout()->addWidget(row);
    m_refreshers << [keysLayout, names]() {
        QStringList sequences;
        for (const QString& name : names) {
            sequences << ConfigHandler().shortcut(name);
        }
        if (names.size() == 1 && names.first() == QLatin1String("TYPE_EXIT")) {
            sequences.prepend(QStringLiteral("Esc"));
        }
        fillKeys(keysLayout, sequences);
    };
    m_shortcutRows << ShortcutRow{ row, group, heading, title };
}

QWidget* ConfigWindow::shortcutsPage()
{
    auto* search = new QLineEdit(this);
    search->setObjectName(QStringLiteral("search"));
    search->setPlaceholderText(QStringLiteral("Buscar atalho"));
    search->setClearButtonEnabled(true);
    search->setMinimumWidth(120);
    search->setMaximumWidth(200);
    auto* searchIcon = search->addAction(QIcon(), QLineEdit::LeadingPosition);
    m_iconPainters << [this, searchIcon]() {
        searchIcon->setIcon(QIcon(tinted(QStringLiteral(":img/material/black/menu-buscar.svg"),
                                         g_palette.muted, 14, devicePixelRatioF())));
    };
    connect(search, &QLineEdit::textChanged, this, &ConfigWindow::filterShortcuts);

    QVBoxLayout* content = nullptr;
    QWidget* result = page(QStringLiteral("Atalhos"),
                           QStringLiteral("Clique numa linha para trocar a tecla"),
                           QStringLiteral("lancador"),
                           content,
                           search);

    const QString tools = QStringLiteral(":img/material/black/%1.svg");
    const QString menu = QStringLiteral(":img/material/black/menu-%1.svg");
    struct Item
    {
        QString icon, title;
        QStringList names;
    };
    const QList<QPair<QString, QList<Item>>> groups = {
        { QStringLiteral("Geral"),
          { { menu.arg("captura"), QStringLiteral("Capturar tela"), { "TAKE_SCREENSHOT" } } } },
        { QStringLiteral("Ferramentas"),
          { { tools.arg("pencil"), QStringLiteral("Lápis"), { "TYPE_PENCIL" } },
            { tools.arg("line"), QStringLiteral("Linha"), { "TYPE_DRAWER" } },
            { tools.arg("arrow-bottom-left"), QStringLiteral("Seta"), { "TYPE_ARROW" } },
            { tools.arg("square-outline"), QStringLiteral("Retângulo"), { "TYPE_SELECTION" } },
            { tools.arg("circle-outline"), QStringLiteral("Círculo"), { "TYPE_CIRCLE" } },
            { tools.arg("marker"), QStringLiteral("Marca-texto"), { "TYPE_MARKER" } },
            { tools.arg("text"), QStringLiteral("Texto"), { "TYPE_TEXT" } },
            { tools.arg("circlecount-outline"), QStringLiteral("Contador"), { "TYPE_CIRCLECOUNT" } },
            { tools.arg("circlecount-highlight"), QStringLiteral("Destaque numerado"), { "TYPE_CIRCLECOUNT_HIGHLIGHT" } },
            { tools.arg("pixelate"), QStringLiteral("Pixelar"), { "TYPE_PIXELATE" } } } },
        { QStringLiteral("Ações"),
          { { tools.arg("content-copy"), QStringLiteral("Copiar"), { "TYPE_COPY" } },
            { tools.arg("content-save"), QStringLiteral("Salvar"), { "TYPE_SAVE" } },
            { tools.arg("pin"), QStringLiteral("Fixar na tela"), { "TYPE_PIN" } },
            { tools.arg("close"), QStringLiteral("Fechar"), { "TYPE_EXIT" } },
            { tools.arg("undo-variant"), QStringLiteral("Desfazer"), { "TYPE_UNDO" } },
            { tools.arg("redo-variant"), QStringLiteral("Refazer"), { "TYPE_REDO" } },
            { menu.arg("editar"), QStringLiteral("Confirmar texto ou contador"), { "TYPE_COMMIT_CURRENT_TOOL" } },
            { tools.arg("close"), QStringLiteral("Apagar o objeto selecionado"), { "TYPE_DELETE_CURRENT_TOOL" } } } },
        { QStringLiteral("Seleção"),
          { { menu.arg("captura"), QStringLiteral("Selecionar o monitor inteiro"), { "TYPE_SELECT_ALL" } },
            { menu.arg("captura"), QStringLiteral("Mover a seleção"),
              { "TYPE_MOVE_LEFT", "TYPE_MOVE_UP", "TYPE_MOVE_DOWN", "TYPE_MOVE_RIGHT" } },
            { menu.arg("captura"), QStringLiteral("Aumentar ou diminuir a seleção"),
              { "TYPE_RESIZE_LEFT", "TYPE_RESIZE_UP", "TYPE_RESIZE_DOWN", "TYPE_RESIZE_RIGHT" } } } },
    };
    for (const auto& [name, items] : groups) {
        auto* heading = new QLabel(name, this);
        heading->setObjectName(QStringLiteral("groupHeading"));
        content->addSpacing(6);
        content->addWidget(heading);
        auto* box = new QWidget(this);
        box->setObjectName(QStringLiteral("group"));
        box->setAttribute(Qt::WA_StyledBackground);
        auto* boxLayout = new QVBoxLayout(box);
        boxLayout->setContentsMargins(0, 0, 0, 0);
        boxLayout->setSpacing(0);
        content->addWidget(box);
        for (const Item& item : items) {
            addShortcut(box, heading, item.icon, item.title, item.names);
        }
    }
    content->addStretch();
    return result;
}

void ConfigWindow::filterShortcuts(const QString& text)
{
    QHash<QWidget*, bool> groupVisible;
    for (const ShortcutRow& entry : m_shortcutRows) {
        const bool visible = text.isEmpty() || entry.name.contains(text, Qt::CaseInsensitive);
        entry.row->setVisible(visible);
        groupVisible[entry.group] = groupVisible.value(entry.group) || visible;
    }
    for (const ShortcutRow& entry : m_shortcutRows) {
        entry.group->setVisible(groupVisible.value(entry.group));
        entry.heading->setVisible(groupVisible.value(entry.group));
    }
}

QWidget* ConfigWindow::advancedPage()
{
    QVBoxLayout* content = nullptr;
    QWidget* result = page(QStringLiteral("Avançado"),
                           QStringLiteral("Ajustes finos e o arquivo de configuração"),
                           QStringLiteral("config"),
                           content);

    QWidget* first = group(content);
    QWidget* dimRow = addRow(first, QStringLiteral("Escurecimento do fundo"),
                             QStringLiteral("Quanto escurece a área fora da seleção"));
    auto* dim = new QSlider(Qt::Horizontal, dimRow);
    dim->setRange(0, 255);
    dim->setFixedWidth(170);
    // Tall enough for the whole handle, which is larger than the groove
    dim->setFixedHeight(24);
    auto* dimValue = new QLabel(dimRow);
    dimValue->setObjectName(QStringLiteral("value"));
    dimValue->setFixedWidth(40);
    dimValue->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    connect(dim, &QSlider::valueChanged, this, [dimValue](int value) {
        dimValue->setText(QStringLiteral("%1%").arg(qRound(value * 100 / 255.0)));
    });
    // Saved when dragging ends, and on every step taken with the keyboard or
    // the wheel, which never press the slider down
    connect(dim, &QSlider::sliderReleased, this, [dim]() {
        ConfigHandler().setContrastOpacity(dim->value());
    });
    connect(dim, &QSlider::valueChanged, this, [dim](int value) {
        if (!dim->isSliderDown() && value != ConfigHandler().contrastOpacity()) {
            ConfigHandler().setContrastOpacity(value);
        }
    });
    dimRow->layout()->addWidget(dim);
    dimRow->layout()->addWidget(dimValue);
    m_refreshers << [dim]() {
        if (!dim->isSliderDown()) {
            dim->setValue(ConfigHandler().contrastOpacity());
        }
    };

    QWidget* undoRow = addRow(first, QStringLiteral("Limite de desfazer"),
                              QStringLiteral("Quantas ações o Ctrl+Z consegue voltar"));
    auto* undo = new QSpinBox(undoRow);
    undo->setRange(1, 999);
    undo->setFixedWidth(80);
    undo->setAlignment(Qt::AlignCenter);
    undo->setButtonSymbols(QAbstractSpinBox::NoButtons);
    connect(undo, &QSpinBox::valueChanged, this, [](int value) {
        ConfigHandler().setUndoLimit(value);
    });
    undoRow->layout()->addWidget(undo);
    m_refreshers << [undo]() {
        const QSignalBlocker blocker(undo);
        undo->setValue(ConfigHandler().undoLimit());
    };

    QWidget* file = group(content, QStringLiteral("Arquivo de configuração"));
    QWidget* fileRow = addRow(file, QStringLiteral("Levar ou restaurar as preferências"),
                              QStringLiteral("Exporte para outro computador, importe ou volte ao padrão"));
    const QList<QPair<QString, void (ConfigWindow::*)()>> actions = {
        { QStringLiteral("Exportar"), &ConfigWindow::exportConfiguration },
        { QStringLiteral("Importar"), &ConfigWindow::importConfiguration },
        { QStringLiteral("Redefinir"), &ConfigWindow::resetConfiguration },
    };
    for (const auto& [label, action] : actions) {
        auto* button = new QPushButton(label, fileRow);
        button->setObjectName(QStringLiteral("secondary"));
        button->setCursor(Qt::PointingHandCursor);
        connect(button, &QPushButton::clicked, this, action);
        fileRow->layout()->addWidget(button);
    }
    content->addStretch();
    return result;
}

void ConfigWindow::refresh()
{
    for (const auto& refresher : m_refreshers) {
        refresher();
    }
}

void ConfigWindow::applyTheme()
{
    g_palette = LumshotTheme::palette(m_dark);
    const Palette& p = g_palette;
    auto c = [](const QColor& color) { return color.name(); };

    setStyleSheet(
      QStringLiteral(
        "#configWindow, #pageBody, QScrollArea, QStackedWidget { background: %1; }"
        "QWidget { color: %5; font-size: 13px; }"
        "#side { background: %2; border-right: 1px solid %4; }"
        "QPushButton#nav { text-align: left; padding: 8px 10px 8px 11px; border: none;"
        " border-left: 3px solid transparent; border-radius: 7px; background: transparent;"
        " color: %6; }"
        "QPushButton#nav:hover { background: %8; color: %5; }"
        "QPushButton#nav:checked { background: %9; color: %5; font-weight: 600;"
        " border-left: 3px solid %12; }"
        "QLabel#heading { font-size: 18px; font-weight: 600; }"
        "QLabel#hint { color: %6; font-size: 12px; }"
        "QLabel#rowTitle { font-size: 13px; }"
        "QLabel#groupHeading { font-size: 12.5px; font-weight: 600; color: %5; padding-left: 2px; }"
        "QLabel#pageIcon { background: %9; border-radius: 10px; }"
        "#group { border: 1px solid %4; border-radius: 10px; background: %3; }"
        "#row, #shortcut { border-top: 1px solid %4; background: transparent; }"
        "#firstRow, #firstShortcut { background: transparent; }"
        "#shortcut:hover, #firstShortcut:hover { background: %8; }"
        "QLabel#keyCap { font-size: 11.5px; font-weight: 600; min-width: 14px;"
        " padding: 2px 7px; border-radius: 6px; background: %10; border: 1px solid %11;"
        " border-bottom: 3px solid %11; }"
        "QLabel#keyJoin { color: %6; font-size: 11px; }"
        "QLabel#noKey { color: %6; font-style: italic; font-size: 12px; }"
        "QLabel#value { color: %6; }"
        "QPushButton#chip { border: 1px solid %7; border-radius: 12px; padding: 4px 10px;"
        " background: %3; color: %5; font-size: 12px; }"
        "QPushButton#chip:hover { background: %8; border-color: %12; }"
        "QLabel#preview { background: %9; border-radius: 7px; padding: 8px 10px; font-size: 12.5px; }"
        "QPushButton#secondary { border: 1px solid %7; border-radius: 7px;"
        " padding: 6px 14px; background: %3; color: %5; }"
        "QPushButton#secondary:hover { background: %8; }"
        "#segment { border: 1px solid %7; border-radius: 8px; background: %3; }"
        "QPushButton#segOption { border: none; padding: 4px 0; background: transparent;"
        " color: %6; border-radius: 6px; }"
        "QPushButton#segOption:checked { background: %5; color: %1; font-weight: 600; }"
        "QLineEdit, QComboBox, QSpinBox { border: 1px solid %7; border-radius: 7px;"
        " padding: 6px 9px; background: %3; color: %5; selection-background-color: %9; }"
        "QLineEdit:focus, QComboBox:focus, QSpinBox:focus { border-color: %12; }"
        "QComboBox::drop-down { border: none; width: 24px; }"
        "QComboBox::down-arrow { image: url(%13); width: 12px; height: 12px; }"
        "QComboBox QAbstractItemView { background: %3; color: %5; border: 1px solid %7;"
        " selection-background-color: %8; selection-color: %5; outline: none; }"
        "QSlider::groove:horizontal { height: 4px; border-radius: 2px; background: %7; }"
        "QSlider::sub-page:horizontal { background: %5; border-radius: 2px; }"
        "QSlider::handle:horizontal { width: 12px; height: 12px; margin: -6px 0;"
        " border-radius: 8px; background: %1; border: 2px solid %5; }"
        "QScrollBar:vertical { width: 10px; background: transparent; margin: 4px 2px; }"
        "QScrollBar::handle:vertical { background: %7; border-radius: 3px; min-height: 30px; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }"
        "#errorBanner { background: %9; border-bottom: 1px solid %4; }")
        .arg(c(p.paper), c(p.side), c(p.card), c(p.line), c(p.ink), c(p.muted),
             c(p.field), c(p.hover), c(p.nav), c(p.keyFill), c(p.keyEdge))
        .arg(c(p.accent),
             m_dark ? QStringLiteral(":img/material/white/menu-seta-baixo.svg")
                    : QStringLiteral(":img/material/black/menu-seta-baixo.svg")));
    for (auto* combo : findChildren<QComboBox*>()) {
        LumshotTheme::applyComboTheme(combo, m_dark);
    }

    for (const auto& painter : m_iconPainters) {
        painter();
    }
    for (auto* toggle : findChildren<QAbstractButton*>(QStringLiteral("toggle"))) {
        toggle->update();
    }
    setWindowIcon(QIcon(m_dark ? QStringLiteral(":img/app/lumshot-tray-dark.svg")
                               : QStringLiteral(":img/app/lumshot-tray-light.svg")));
}

void ConfigWindow::keyPressEvent(QKeyEvent* e)
{
    if (e->key() == Qt::Key_Escape) {
        close();
    }
}

void ConfigWindow::importConfiguration()
{
    const QString fileName = QFileDialog::getOpenFileName(this, QStringLiteral("Importar"));
    if (fileName.isEmpty()) {
        return;
    }
    QFile file(fileName);
    if (!file.open(QFile::ReadOnly)) {
        LumshotDialog::inform(this, QStringLiteral("sobre"),
                              QStringLiteral("Não foi possível importar"),
                              QStringLiteral("O arquivo escolhido não pôde ser lido."));
        return;
    }
    // Copied byte for byte: the file is UTF-8 and a round trip through the
    // Windows code page would corrupt accented paths
    const QByteArray data = file.readAll();
    file.close();
    if (data.trimmed().isEmpty()) {
        LumshotDialog::inform(this, QStringLiteral("sobre"),
                              QStringLiteral("Não foi possível importar"),
                              QStringLiteral("O arquivo escolhido está vazio."));
        return;
    }

    // Replaces the configuration only once the whole file is written
    QSaveFile config(ConfigHandler().configFilePath());
    if (!config.open(QIODevice::WriteOnly) || config.write(data) != data.size() ||
        !config.commit()) {
        LumshotDialog::inform(this, QStringLiteral("sobre"),
                              QStringLiteral("Não foi possível importar"),
                              QStringLiteral("A configuração atual não pôde ser substituída."));
        return;
    }
}

void ConfigWindow::exportConfiguration()
{
    const QString source = ConfigHandler().configFilePath();
    const QString fileName =
      QFileDialog::getSaveFileName(this, QStringLiteral("Exportar"), source);
    // Cancel, or the target is the configuration file itself
    if (fileName.isNull() ||
        QFileInfo(fileName).absoluteFilePath().compare(QFileInfo(source).absoluteFilePath(),
                                                       Qt::CaseInsensitive) == 0) {
        return;
    }
    QFile target(fileName);
    if (target.exists()) {
        target.remove();
    }
    if (!QFile::copy(source, fileName)) {
        LumshotDialog::inform(this, QStringLiteral("sobre"),
                              QStringLiteral("Não foi possível exportar"),
                              QStringLiteral("O arquivo não pôde ser gravado nesse lugar."));
    }
}

void ConfigWindow::resetConfiguration()
{
    if (LumshotDialog::ask(this, QStringLiteral("config"),
                           QStringLiteral("Voltar tudo ao padrão?"),
                           QStringLiteral("Cores, pasta, nome do arquivo e as outras opções voltam "
                                          "a ser as de fábrica. Os atalhos continuam."),
                           QStringLiteral("Redefinir"), QStringLiteral("Cancelar"))) {
        ConfigHandler().setDefaultSettings();
        refresh();
    }
}
