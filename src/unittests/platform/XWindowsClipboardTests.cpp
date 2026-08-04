/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2025 Chris Rizzitello <sithlord48@gmail.com>
 * SPDX-FileCopyrightText: (C) 2012 - 2016 Synergy App Ltd
 * SPDX-FileCopyrightText: (C) 2011 Nick Bolton
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "XWindowsClipboardTests.h"

#include "platform/XWindowsClipboard.h"
#include "platform/XWindowsClipboardBMPConverter.h"
#include "platform/XWindowsClipboardPNGConverter.h"

#include <QImage>

#include <cstring>

namespace {

void writeLE16(std::string &data, size_t offset, uint16_t value)
{
  data[offset] = static_cast<char>(value & 0xffu);
  data[offset + 1] = static_cast<char>((value >> 8) & 0xffu);
}

void writeLE32(std::string &data, size_t offset, uint32_t value)
{
  data[offset] = static_cast<char>(value & 0xffu);
  data[offset + 1] = static_cast<char>((value >> 8) & 0xffu);
  data[offset + 2] = static_cast<char>((value >> 16) & 0xffu);
  data[offset + 3] = static_cast<char>((value >> 24) & 0xffu);
}

uint32_t readLE32(const std::string &data, size_t offset)
{
  const auto *raw = reinterpret_cast<const uint8_t *>(data.data() + offset);
  return static_cast<uint32_t>(raw[0]) | (static_cast<uint32_t>(raw[1]) << 8) | (static_cast<uint32_t>(raw[2]) << 16) |
         (static_cast<uint32_t>(raw[3]) << 24);
}

std::string makeBitmapV5Dib()
{
  constexpr uint32_t headerSize = 124;
  constexpr uint32_t pixelBytes = 16;
  std::string dib(headerSize + pixelBytes, '\0');
  writeLE32(dib, 0, headerSize);
  writeLE32(dib, 4, 2);
  writeLE32(dib, 8, static_cast<uint32_t>(-2)); // top-down
  writeLE16(dib, 12, 1);
  writeLE16(dib, 14, 32);
  writeLE32(dib, 16, 3); // BI_BITFIELDS
  writeLE32(dib, 20, pixelBytes);
  writeLE32(dib, 40, 0x00ff0000); // red mask
  writeLE32(dib, 44, 0x0000ff00); // green mask
  writeLE32(dib, 48, 0x000000ff); // blue mask
  writeLE32(dib, 52, 0xff000000); // alpha mask
  writeLE32(dib, 56, 0x73524742); // LCS_sRGB

  const uint8_t pixels[pixelBytes] = {
      0x00, 0x00, 0xff, 0xff, 0x00, 0xff, 0x00, 0xff, 0xff, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff,
  };
  std::memcpy(dib.data() + headerSize, pixels, pixelBytes);
  return dib;
}

} // namespace

class TestXWindowsClipboard : public XWindowsClipboard
{
public:
  class TestCICCCMGetClipboard : public CICCCMGetClipboard
  {
  public:
    TestCICCCMGetClipboard() : CICCCMGetClipboard(None, None, None)
    {
    }
  };
};

void XWindowsClipboardTests::defaultCtor()
{
  TestXWindowsClipboard::TestCICCCMGetClipboard clipboard;
  QCOMPARE(None, clipboard.error());
}

void XWindowsClipboardTests::extendedBitmapHeader()
{
  const auto dib = makeBitmapV5Dib();
  const auto bmp = XWindowsClipboardBMPConverter::dibToBmp(dib);

  QVERIFY(!bmp.empty());
  QCOMPARE(bmp.substr(0, 2), std::string("BM"));
  QCOMPARE(readLE32(bmp, 10), uint32_t{138}); // 14-byte file header + 124-byte V5 header
  QCOMPARE(XWindowsClipboardBMPConverter::bmpToDib(bmp), dib);
}

void XWindowsClipboardTests::bitmapGapIsRemoved()
{
  const auto dib = makeBitmapV5Dib();
  auto bmp = XWindowsClipboardBMPConverter::dibToBmp(dib);
  constexpr uint32_t gapBytes = 8;
  constexpr uint32_t naturalPixelOffset = 138;
  bmp.insert(naturalPixelOffset, gapBytes, '\0');
  writeLE32(bmp, 2, static_cast<uint32_t>(bmp.size()));
  writeLE32(bmp, 10, naturalPixelOffset + gapBytes);

  QCOMPARE(XWindowsClipboardBMPConverter::bmpToDib(bmp), dib);
}

void XWindowsClipboardTests::pngRoundTrip()
{
  const auto dib = makeBitmapV5Dib();
  const auto png = XWindowsClipboardPNGConverter::encodePng(dib);
  QVERIFY(png.size() > 8);
  QCOMPARE(QByteArray(png.data(), 8), QByteArray::fromHex("89504e470d0a1a0a"));

  const auto decoded = XWindowsClipboardPNGConverter::decodePng(png);
  QVERIFY(!decoded.empty());
  const auto bmp = XWindowsClipboardBMPConverter::dibToBmp(decoded);
  QVERIFY(!bmp.empty());

  QImage image;
  QVERIFY(image.loadFromData(reinterpret_cast<const uchar *>(bmp.data()), static_cast<int>(bmp.size()), "BMP"));
  QCOMPARE(image.size(), QSize(2, 2));
}

void XWindowsClipboardTests::malformedBitmapIsRejected()
{
  std::string invalid(40, '\0');
  writeLE32(invalid, 0, 124);
  QVERIFY(XWindowsClipboardBMPConverter::dibToBmp(invalid).empty());
  QVERIFY(XWindowsClipboardPNGConverter::encodePng(invalid).empty());
  QVERIFY(XWindowsClipboardPNGConverter::decodePng("not a png").empty());
}

// Only work on XWindows
#if !WINAPI_LIBEI && !WINAPI_PORTAL
void XWindowsClipboardTests::initTestCase()
{
  m_display = XOpenDisplay(nullptr);
  int screen = DefaultScreen(m_display);
  Window root = XRootWindow(m_display, screen);

  XSetWindowAttributes attr;
  attr.do_not_propagate_mask = 0;
  attr.override_redirect = True;
  attr.cursor = Cursor();

  m_window = XCreateWindow(m_display, root, 0, 0, 1, 1, 0, 0, InputOnly, nullptr, 0, &attr);
}

void XWindowsClipboardTests::cleanupTestCase()
{
  XDestroyWindow(m_display, m_window);
  XCloseDisplay(m_display);
}

void XWindowsClipboardTests::open()
{
  m_clipboard = std::make_unique<XWindowsClipboard>(m_display, m_window, 0);
  QVERIFY(m_clipboard->open(0));
  QVERIFY(m_clipboard->empty());
}

void XWindowsClipboardTests::singleFormat()
{
  auto &clipboard = getClipboard();
  QVERIFY(clipboard.empty());
  clipboard.add(XWindowsClipboard::kText, m_testString);
  QVERIFY(!clipboard.has(XWindowsClipboard::kText));
  QCOMPARE(clipboard.get(XWindowsClipboard::kText), m_testString);

  clipboard.add(XWindowsClipboard::kText, m_testString2);
  QCOMPARE(clipboard.get(XWindowsClipboard::kText), m_testString2);
}

XWindowsClipboard &XWindowsClipboardTests::getClipboard()
{
  return *m_clipboard;
}
#endif
QTEST_MAIN(XWindowsClipboardTests)
