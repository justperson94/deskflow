/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "client/RemoteLogOutputter.h"

#include "base/EventTypes.h"
#include "base/IEventQueue.h"

#include <utility>

thread_local uint32_t RemoteLogOutputter::s_suppressionDepth = 0;

ClientRemoteLogEventData::ClientRemoteLogEventData(
    LogLevel::Level level, std::string message, std::shared_ptr<std::atomic_size_t> pendingEventCount
)
    : m_level(level),
      m_message(std::move(message)),
      m_pendingEventCount(std::move(pendingEventCount))
{
}

ClientRemoteLogEventData::~ClientRemoteLogEventData()
{
  m_pendingEventCount->fetch_sub(1, std::memory_order_relaxed);
}

RemoteLogOutputter::ScopedSuppression::ScopedSuppression()
{
  ++s_suppressionDepth;
}

RemoteLogOutputter::ScopedSuppression::~ScopedSuppression()
{
  --s_suppressionDepth;
}

RemoteLogOutputter::RemoteLogOutputter(IEventQueue *events, void *eventTarget)
    : m_events(events),
      m_eventTarget(eventTarget),
      m_rateWindowStart(std::chrono::steady_clock::now()),
      m_pendingEventCount(std::make_shared<std::atomic_size_t>(0))
{
}

bool RemoteLogOutputter::write(LogLevel::Level level, const QString &message)
{
  if (s_suppressionDepth != 0 || level == LogLevel::Level::Print) {
    return true;
  }

  const auto now = std::chrono::steady_clock::now();
  if (now - m_rateWindowStart >= std::chrono::seconds(1)) {
    m_rateWindowStart = now;
    m_logsInWindow = 0;

    if (m_droppedLogs != 0) {
      if (queue(
              LogLevel::Level::Warning,
              QStringLiteral("%1 client log lines were dropped by the forwarding limits").arg(m_droppedLogs)
          )) {
        ++m_logsInWindow;
        m_droppedLogs = 0;
      }
    }
  }

  if (m_logsInWindow >= kMaximumLogsPerSecond) {
    ++m_droppedLogs;
    return true;
  }

  ++m_logsInWindow;
  if (!queue(level, payload(level, message))) {
    ++m_droppedLogs;
  }
  return true;
}

bool RemoteLogOutputter::queue(LogLevel::Level level, const QString &message) const
{
  const auto previousPending = m_pendingEventCount->fetch_add(1, std::memory_order_relaxed);
  if (previousPending >= kMaximumPendingEvents) {
    m_pendingEventCount->fetch_sub(1, std::memory_order_relaxed);
    return false;
  }

  auto *data = new ClientRemoteLogEventData(level, message.toUtf8().toStdString(), m_pendingEventCount);
  m_events->addEvent(Event(EventTypes::ClientRemoteLogSending, m_eventTarget, data));
  return true;
}

QString RemoteLogOutputter::payload(LogLevel::Level level, const QString &message)
{
  QString result = message;
  const auto prefixEnd = QStringLiteral("] %1: ").arg(LogLevel::toOption(level));
  if (result.startsWith(QLatin1Char('['))) {
    const auto prefixPosition = result.indexOf(prefixEnd);
    if (prefixPosition >= 0) {
      result = result.left(prefixPosition + 1) + QLatin1Char(' ') + result.mid(prefixPosition + prefixEnd.size());
    }
  }

  result.replace(QStringLiteral("\r\n"), QStringLiteral(" | "));
  result.replace(QLatin1Char('\r'), QLatin1Char(' '));
  result.replace(QLatin1Char('\n'), QStringLiteral(" | "));
  result.truncate(kMaximumLogCharacters);
  return result;
}
