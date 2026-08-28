/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "server/ClientProxy1_8.h"

#include <chrono>
#include <cstddef>

//! Proxy for a client implementing protocol version 1.9.
class ClientProxy1_9 : public ClientProxy1_8
{
public:
  ClientProxy1_9(const std::string &name, deskflow::IStream *adoptedStream, Server *server, IEventQueue *events);
  ~ClientProxy1_9() override = default;

protected:
  bool parseMessage(const uint8_t *code) override;

private:
  bool recvRemoteLog();
  bool remoteLogRateAllowed();

  static constexpr size_t kMaximumRemoteLogsPerSecond = 100;

  std::chrono::steady_clock::time_point m_remoteLogRateWindow;
  size_t m_remoteLogsInWindow = 0;
  bool m_reportedRateLimit = false;
};
