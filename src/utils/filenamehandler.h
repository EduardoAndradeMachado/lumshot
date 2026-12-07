// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#pragma once

#include <QObject>

class FileNameHandler : public QObject
{
    Q_OBJECT
public:
    explicit FileNameHandler(QObject* parent = nullptr);

    QString parsedPattern();
    QString parseFilename(const QString& name);
    // File name the pattern gives in that folder, with {n} already resolved
    QString previewName(const QString& pattern,
                        const QString& directory,
                        const QString& format);

    QString properScreenshotPath(QString filename,
                                 const QString& format = QString());

    static const int MAX_CHARACTERS = 70;

private:
    QString autoNumerateDuplicate(const QString& path);
};
