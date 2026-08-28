/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2025 Chris Rizzitello <sithlord48@gmail.com>
 * SPDX-FileCopyrightText: (C) 2014 - 2016 Synergy App Ltd
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "ServerTests.h"

#include "deskflow/AppUtil.h"
#include "deskflow/ProtocolTypes.h"
#include "io/IStream.h"
#include "server/ClientProxy1_9.h"
#include "server/Server.h"

#include "../deskflow/MockEventQueue.h"

#include <algorithm>
#include <cstring>
#include <deque>
#include <iostream>
#include <sstream>

namespace {

class TestAppUtil : public AppUtil
{
public:
  int run() override
  {
    return 0;
  }
  void startNode() override
  {
  }
  std::vector<std::string> getKeyboardLayoutList() override
  {
    return {"en"};
  }
  std::string getCurrentLanguageCode() override
  {
    return "en";
  }
};

class FakeStream : public deskflow::IStream
{
public:
  void push(std::string bytes)
  {
    m_input.push_back(std::move(bytes));
  }

  void close() override
  {
    m_input.clear();
  }

  uint32_t read(void *buffer, uint32_t size) override
  {
    if (m_input.empty() || size == 0) {
      return 0;
    }
    auto &front = m_input.front();
    const auto bytesToRead = std::min<size_t>(size, front.size());
    if (buffer != nullptr) {
      std::memcpy(buffer, front.data(), bytesToRead);
    }
    front.erase(0, bytesToRead);
    if (front.empty()) {
      m_input.pop_front();
    }
    return static_cast<uint32_t>(bytesToRead);
  }

  void write(const void *, uint32_t) override
  {
  }
  void flush() override
  {
  }
  void shutdownInput() override
  {
    close();
  }
  void shutdownOutput() override
  {
  }
  void *getEventTarget() const override
  {
    return const_cast<FakeStream *>(this);
  }
  bool isReady() const override
  {
    return !m_input.empty();
  }
  uint32_t getSize() const override
  {
    size_t size = 0;
    for (const auto &chunk : m_input) {
      size += chunk.size();
    }
    return static_cast<uint32_t>(std::min<size_t>(size, UINT32_MAX));
  }

private:
  std::deque<std::string> m_input;
};

class TestClientProxy1_9 : public ClientProxy1_9
{
public:
  using ClientProxy1_9::ClientProxy1_9;

  bool parseRemoteLog()
  {
    return parseMessage(reinterpret_cast<const uint8_t *>(kMsgDRemoteLog));
  }
};

std::string remoteLogArguments(uint8_t level, const std::string &message)
{
  std::string result;
  result.push_back(static_cast<char>(level));
  const auto size = static_cast<uint32_t>(message.size());
  result.push_back(static_cast<char>((size >> 24U) & 0xffU));
  result.push_back(static_cast<char>((size >> 16U) & 0xffU));
  result.push_back(static_cast<char>((size >> 8U) & 0xffU));
  result.push_back(static_cast<char>(size & 0xffU));
  result += message;
  return result;
}

TestAppUtil &testAppUtil()
{
  static TestAppUtil util;
  return util;
}

Server *undereferenceableServer()
{
  static int storage = 0;
  return reinterpret_cast<Server *>(&storage);
}

} // namespace

void ServerTests::initTestCase()
{
  (void)testAppUtil();
  m_log.setFilter(LogLevel::Level::Verbose);
}

void ServerTests::SwitchToScreenInfo_alloc_screen()
{
  auto actual = new Server::SwitchToScreenInfo("test");
  QCOMPARE(actual->m_screen, "test");
  delete actual;
}

void ServerTests::KeyboardBroadcastInfo_alloc_stateAndSceens()
{
  auto info = new Server::KeyboardBroadcastInfo(Server::KeyboardBroadcastInfo::State::kOn, "test");
  QCOMPARE(info->m_state, Server::KeyboardBroadcastInfo::State::kOn);
  QCOMPARE(info->m_screens, "test");
  delete info;
}

void ServerTests::ClientProxy1_9_remoteLog_isSanitizedAndPrefixed()
{
  MockEventQueue events;
  auto *stream = new FakeStream;
  stream->push(remoteLogArguments(static_cast<uint8_t>(LogLevel::Level::Info), "client started\nforged line"));
  TestClientProxy1_9 proxy("mac", stream, undereferenceableServer(), &events);

  std::stringstream output;
  auto *previousBuffer = std::cout.rdbuf(output.rdbuf());
  const auto parsed = proxy.parseRemoteLog();
  std::cout.rdbuf(previousBuffer);

  QVERIFY(parsed);
  const auto logLine = QString::fromStdString(output.str()).simplified();
  QVERIFY(logLine.contains(QStringLiteral("INFO: [client \"mac\"] client started forged line")));
}

void ServerTests::ClientProxy1_9_remoteLog_rejectsInvalidLevel()
{
  MockEventQueue events;
  auto *stream = new FakeStream;
  stream->push(remoteLogArguments(255, "invalid"));
  TestClientProxy1_9 proxy("mac", stream, undereferenceableServer(), &events);

  QVERIFY(!proxy.parseRemoteLog());
}

QTEST_MAIN(ServerTests)
