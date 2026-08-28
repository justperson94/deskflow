/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "server/ClientProxy1_9.h"

#include "base/Log.h"
#include "common/LogLevel.h"
#include "deskflow/ProtocolTypes.h"
#include "deskflow/ProtocolUtil.h"

#include <QString>

#include <cstring>

namespace {

QString sanitizeRemoteLog(const std::string &message)
{
  QString result = QString::fromUtf8(message);
  for (qsizetype i = 0; i < result.size(); ++i) {
    if (!result.at(i).isPrint()) {
      result[i] = QLatin1Char(' ');
    }
  }
  return result.trimmed();
}

void writeRemoteLog(LogLevel::Level level, const std::string &clientName, const QString &message)
{
  const auto *name = clientName.c_str();
  const auto payload = message.toUtf8();
  switch (level) {
  case LogLevel::Level::Fatal:
    LOG_CRIT("[client \"%s\"] %s", name, payload.constData());
    break;
  case LogLevel::Level::Error:
    LOG_ERR("[client \"%s\"] %s", name, payload.constData());
    break;
  case LogLevel::Level::Warning:
    LOG_WARN("[client \"%s\"] %s", name, payload.constData());
    break;
  case LogLevel::Level::Info:
    LOG_INFO("[client \"%s\"] %s", name, payload.constData());
    break;
  case LogLevel::Level::Debug:
    LOG_DEBUG("[client \"%s\"] %s", name, payload.constData());
    break;
  case LogLevel::Level::Verbose:
    LOG_VERBOSE("[client \"%s\"] %s", name, payload.constData());
    break;
  case LogLevel::Level::Print:
    break;
  }
}

} // namespace

ClientProxy1_9::ClientProxy1_9(
    const std::string &name, deskflow::IStream *adoptedStream, Server *server, IEventQueue *events
)
    : ClientProxy1_8(name, adoptedStream, server, events),
      m_remoteLogRateWindow(std::chrono::steady_clock::now())
{
}

bool ClientProxy1_9::parseMessage(const uint8_t *code)
{
  if (memcmp(code, kMsgDRemoteLog, 4) == 0) {
    return recvRemoteLog();
  }
  return ClientProxy1_8::parseMessage(code);
}

bool ClientProxy1_9::recvRemoteLog()
{
  uint8_t encodedLevel = 0;
  std::string message;
  if (!ProtocolUtil::readf(getStream(), kMsgDRemoteLog + 4, &encodedLevel, &message)) {
    return false;
  }

  if (encodedLevel > static_cast<uint8_t>(LogLevel::Level::Verbose) ||
      message.size() > PROTOCOL_MAX_REMOTE_LOG_LENGTH) {
    return false;
  }

  if (!remoteLogRateAllowed()) {
    return true;
  }

  const auto sanitizedMessage = sanitizeRemoteLog(message);
  if (!sanitizedMessage.isEmpty()) {
    writeRemoteLog(static_cast<LogLevel::Level>(encodedLevel), getName(), sanitizedMessage);
  }
  return true;
}

bool ClientProxy1_9::remoteLogRateAllowed()
{
  const auto now = std::chrono::steady_clock::now();
  if (now - m_remoteLogRateWindow >= std::chrono::seconds(1)) {
    m_remoteLogRateWindow = now;
    m_remoteLogsInWindow = 0;
    m_reportedRateLimit = false;
  }

  if (m_remoteLogsInWindow >= kMaximumRemoteLogsPerSecond) {
    if (!m_reportedRateLimit) {
      LOG_WARN("client \"%s\" exceeded the remote log rate limit; dropping lines", getName().c_str());
      m_reportedRateLimit = true;
    }
    return false;
  }

  ++m_remoteLogsInWindow;
  return true;
}
