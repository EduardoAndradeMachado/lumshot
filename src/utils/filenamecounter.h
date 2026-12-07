// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>

// Markers of the file name pattern that strftime does not know:
//   {n}          the smallest number (from 1) that gives a file that does
//                not exist yet, like Lightshot's Screenshot_1, Screenshot_2
//   {timestamp}  seconds since 1970-01-01 UTC
namespace FileNameCounter {

QString counterMarker();
QString timestampMarker();

// basePath is the path without suffix and may contain {n}; suffix includes
// the dot (".png") or is empty
QString resolve(const QString& basePath, const QString& suffix);

QString expandTimestamp(const QString& name, qint64 secondsSinceEpoch);

}
