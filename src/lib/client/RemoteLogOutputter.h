/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "base/Event.h"
#include "base/ILogOutputter.h"

#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

class IEventQueue;

class ClientRemoteLogEventData : public EventData
{
public:
  ClientRemoteLogEventData(
      LogLevel::Level level, std::string message, std::shared_ptr<std::atomic_size_t> pendingEventCount
  );
  ~ClientRemoteLogEventData() override;

  LogLevel::Level level() const
  {
    return m_level;
  }

  const std::string &message() const
  {
    return m_message;
  }

private:
  LogLevel::Level m_level;
  std::string m_message;
  std::shared_ptr<std::atomic_size_t> m_pendingEventCount;
};

//! Forwards filtered client log output to the client event loop.
class RemoteLogOutputter : public ILogOutputter
{
public:
  class ScopedSuppression
  {
  public:
    ScopedSuppression();
    ~ScopedSuppression();

    ScopedSuppression(const ScopedSuppression &) = delete;
    ScopedSuppression &operator=(const ScopedSuppression &) = delete;
  };

  RemoteLogOutputter(IEventQueue *events, void *eventTarget);
  ~RemoteLogOutputter() override = default;

  void open(const QString &) override
  {
  }
  void close() override
  {
  }
  bool write(LogLevel::Level level, const QString &message) override;

private:
  bool queue(LogLevel::Level level, const QString &message) const;
  static QString payload(LogLevel::Level level, const QString &message);

  static constexpr size_t kMaximumLogsPerSecond = 100;
  static constexpr size_t kMaximumPendingEvents = 100;
  static constexpr qsizetype kMaximumLogCharacters = 4096;

  IEventQueue *m_events;
  void *m_eventTarget;
  std::chrono::steady_clock::time_point m_rateWindowStart;
  size_t m_logsInWindow = 0;
  size_t m_droppedLogs = 0;
  std::shared_ptr<std::atomic_size_t> m_pendingEventCount;

  static thread_local uint32_t s_suppressionDepth;
};
