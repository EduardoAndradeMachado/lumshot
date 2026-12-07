// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#include "lumshotdbusadapter.h"
#include "core/lumshot.h"
#include "core/lumshotdaemon.h"

LumshotDBusAdapter::LumshotDBusAdapter(QObject* parent)
  : QDBusAbstractAdaptor(parent)
{}

LumshotDBusAdapter::~LumshotDBusAdapter() = default;

void LumshotDBusAdapter::captureScreen()
{
    Lumshot::instance()->gui(CaptureRequest(CaptureRequest::GRAPHICAL_MODE));
}

void LumshotDBusAdapter::attachScreenshotToClipboard(const QByteArray& data)
{
    LumshotDaemon::instance()->attachScreenshotToClipboard(data);
}

void LumshotDBusAdapter::attachTextToClipboard(const QString& text,
                                                 const QString& notification)
{
    LumshotDaemon::instance()->attachTextToClipboard(text, notification);
}

void LumshotDBusAdapter::attachPin(const QByteArray& data)
{
    LumshotDaemon::instance()->attachPin(data);
}
