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
    if (!basePath.contains(counterMarker())) {
        return basePath + suffix;
    }
    for (int number = 1;; ++number) {
        QString candidate = basePath;
        candidate.replace(counterMarker(), QString::number(number));
        candidate += suffix;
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
