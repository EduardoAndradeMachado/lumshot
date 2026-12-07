// SPDX-License-Identifier: GPL-3.0-or-later

#include "configresolver.h"
#include "utils/confighandler.h"
#include "widgets/lumshotdialog.h"

#include <QFrame>
#include <QHash>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

namespace {

// Names of the settings the configuration window shows; other keys are
// listed as they are written in the file
QString friendlyName(const QString& key)
{
    static const QHash<QString, QString> names = {
        { QStringLiteral("savePath"), QStringLiteral("Pasta padrão") },
        { QStringLiteral("filenamePattern"), QStringLiteral("Nome do arquivo") },
        { QStringLiteral("saveAsFileExtension"), QStringLiteral("Formato do arquivo") },
        { QStringLiteral("drawColor"), QStringLiteral("Cor de desenho") },
        { QStringLiteral("toolColors"), QStringLiteral("Cores das ferramentas") },
        { QStringLiteral("recentColors"), QStringLiteral("Cores recentes") },
        { QStringLiteral("contrastOpacity"), QStringLiteral("Escurecimento do fundo") },
        { QStringLiteral("undoLimit"), QStringLiteral("Limite de desfazer") },
        { QStringLiteral("buttons"), QStringLiteral("Botões da captura") },
    };
    return names.value(key);
}

}

ConfigResolver::ConfigResolver(QWidget* parent)
  : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Lumshot"));
    LumshotDialog::style(this, 460);

    m_root = new QVBoxLayout(this);
    m_root->setContentsMargins(22, 20, 22, 18);
    m_root->setSpacing(16);

    auto* actions = new QHBoxLayout();
    actions->addStretch();
    auto* cancel = new QPushButton(QStringLiteral("Cancelar"), this);
    cancel->setObjectName(QStringLiteral("secondary"));
    cancel->setCursor(Qt::PointingHandCursor);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    actions->addWidget(cancel);
    m_fixAll = new QPushButton(QStringLiteral("Corrigir tudo"), this);
    m_fixAll->setObjectName(QStringLiteral("primary"));
    m_fixAll->setCursor(Qt::PointingHandCursor);
    m_fixAll->setDefault(true);
    connect(m_fixAll, &QPushButton::clicked, this, [this]() {
        ConfigHandler config;
        for (const QString& key : m_wrongValues) {
            config.resetValue(key);
        }
        for (const QString& key : m_unknownKeys) {
            config.remove(key);
        }
        QTimer::singleShot(0, this, &ConfigResolver::populate);
    });
    actions->addWidget(m_fixAll);
    m_root->addLayout(actions);

    populate();
    connect(ConfigHandler::getInstance(),
            &ConfigHandler::fileChanged,
            this,
            &ConfigResolver::populate);
}

void ConfigResolver::populate()
{
    ConfigHandler config;
    m_wrongValues.clear();
    m_unknownKeys.clear();
    config.checkUnrecognizedSettings(nullptr, &m_unknownKeys);
    config.checkSemantics(nullptr, &m_wrongValues);

    const int count = m_wrongValues.size() + m_unknownKeys.size();
    if (count == 0) {
        // Whoever opened the dialog may delete it as soon as it is accepted,
        // so nothing of it may run after accept(): queue it and stop here
        QMetaObject::invokeMethod(this, &QDialog::accept, Qt::QueuedConnection);
        return;
    }

    if (m_header) {
        m_header->deleteLater();
    }
    m_header = LumshotDialog::header(
      this,
      QStringLiteral("config"),
      count == 1
        ? QStringLiteral("Uma opção da configuração está com problema")
        : QStringLiteral("%1 opções da configuração estão com problema").arg(count),
      QStringLiteral("Corrija para continuar. Só as opções listadas mudam."));
    m_root->insertWidget(0, m_header);

    if (m_rows) {
        m_rows->deleteLater();
    }
    m_rows = new QFrame(this);
    m_rows->setObjectName(QStringLiteral("card"));
    auto* list = new QVBoxLayout(m_rows);
    list->setContentsMargins(14, 4, 10, 4);
    list->setSpacing(0);

    auto addRow = [&](const QString& key, const QString& problem, const QString& action,
                      auto fix) {
        if (list->count() > 0) {
            auto* line = new QFrame(m_rows);
            line->setObjectName(QStringLiteral("rowLine"));
            line->setFixedHeight(1);
            list->addWidget(line);
        }
        auto* row = new QWidget(m_rows);
        auto* rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 9, 0, 9);
        rowLayout->setSpacing(12);
        auto* texts = new QVBoxLayout();
        texts->setSpacing(1);
        const QString name = friendlyName(key);
        texts->addWidget(new QLabel(name.isEmpty() ? key : name, row));
        auto* detail = new QLabel(name.isEmpty() ? problem : problem + QStringLiteral(" · ") + key, row);
        detail->setObjectName(QStringLiteral("hint"));
        texts->addWidget(detail);
        rowLayout->addLayout(texts, 1);
        auto* button = new QPushButton(action, row);
        button->setObjectName(QStringLiteral("secondary"));
        button->setCursor(Qt::PointingHandCursor);
        connect(button, &QPushButton::clicked, this, [this, fix]() {
            fix();
            QTimer::singleShot(0, this, &ConfigResolver::populate);
        });
        rowLayout->addWidget(button);
        list->addWidget(row);
    };

    for (const QString& key : m_wrongValues) {
        addRow(key, QStringLiteral("Valor inválido"), QStringLiteral("Voltar ao padrão"),
               [key]() { ConfigHandler().resetValue(key); });
    }
    for (const QString& key : m_unknownKeys) {
        addRow(key, QStringLiteral("Opção desconhecida"), QStringLiteral("Remover"),
               [key]() { ConfigHandler().remove(key); });
    }
    m_root->insertWidget(1, m_rows);

    if (!config.checkShortcutConflicts()) {
        auto* conflicts = new QLabel(
          QStringLiteral("Alguns atalhos usam a mesma tecla. Isso não impede o "
                         "Lumshot de abrir; ajuste em Configuração → Atalhos."),
          m_rows);
        conflicts->setObjectName(QStringLiteral("hint"));
        conflicts->setWordWrap(true);
        conflicts->setContentsMargins(0, 8, 0, 8);
        list->addWidget(conflicts);
    }
    adjustSize();
}
