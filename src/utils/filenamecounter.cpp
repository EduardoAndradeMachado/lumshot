// SPDX-License-Identifier: GPL-3.0-or-later

#include "filenamecounter.h"

#include <QFileInfo>

namespace FileNameCounter {

QString counterMarker()
{
    return QStringLiteral("{n}");
}

QString timestampMarker()
{
    return QStringLiteral("{timestamp}");
}

QString resolve(const QString& basePath, const QString& suffix)
{
    // Only the file name is numbered: a folder may itself be called {n}
    const qsizetype nameStart =
      qMax(basePath.lastIndexOf('/'), basePath.lastIndexOf('\\')) + 1;
    const QString folder = basePath.left(nameStart);
    const QString name = basePath.mid(nameStart);
    if (!name.contains(counterMarker())) {
        return basePath + suffix;
    }
    for (int number = 1;; ++number) {
        QString candidate = name;
        candidate.replace(counterMarker(), QString::number(number));
        candidate = folder + candidate + suffix;
        if (!QFileInfo::exists(candidate)) {
            return candidate;
        }
    }
}

QString expandTimestamp(const QString& name, qint64 secondsSinceEpoch)
{
    QString result = name;
    return result.replace(timestampMarker(), QString::number(secondsSinceEpoch));
}

}
