/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "base/Log.h"

#include "platform/XWindowsClipboardPNGConverter.h"

#include "platform/XWindowsClipboardBMPConverter.h"

#include <QBuffer>
#include <QImage>

#include <limits>

XWindowsClipboardPNGConverter::XWindowsClipboardPNGConverter(Display *display)
    : m_atom(XInternAtom(display, "image/png", False))
{
}

IClipboard::Format XWindowsClipboardPNGConverter::getFormat() const
{
  return IClipboard::Format::Bitmap;
}

Atom XWindowsClipboardPNGConverter::getAtom() const
{
  return m_atom;
}

int XWindowsClipboardPNGConverter::getDataSize() const
{
  return 8;
}

std::string XWindowsClipboardPNGConverter::fromIClipboard(const std::string &data) const
{
  return encodePng(data);
}

std::string XWindowsClipboardPNGConverter::toIClipboard(const std::string &data) const
{
  return decodePng(data);
}

std::string XWindowsClipboardPNGConverter::encodePng(const std::string &dib)
{
  const auto bmp = XWindowsClipboardBMPConverter::dibToBmp(dib);
  if (bmp.empty() || bmp.size() > static_cast<size_t>(std::numeric_limits<int>::max())) {
    return {};
  }

  QImage image;
  if (!image.loadFromData(reinterpret_cast<const uchar *>(bmp.data()), static_cast<int>(bmp.size()), "BMP")) {
    LOG_DEBUG("failed to decode clipboard dib while producing png");
    return {};
  }

  QByteArray png;
  QBuffer buffer(&png);
  if (!buffer.open(QIODevice::WriteOnly) || !image.save(&buffer, "PNG")) {
    LOG_DEBUG("failed to encode clipboard image as png");
    return {};
  }
  return std::string(png.constData(), static_cast<size_t>(png.size()));
}

std::string XWindowsClipboardPNGConverter::decodePng(const std::string &png)
{
  if (png.empty() || png.size() > static_cast<size_t>(std::numeric_limits<int>::max())) {
    return {};
  }

  QImage image;
  if (!image.loadFromData(reinterpret_cast<const uchar *>(png.data()), static_cast<int>(png.size()), "PNG")) {
    LOG_DEBUG("failed to decode clipboard png");
    return {};
  }

  QByteArray bmp;
  QBuffer buffer(&bmp);
  if (!buffer.open(QIODevice::WriteOnly) || !image.save(&buffer, "BMP")) {
    LOG_DEBUG("failed to encode clipboard image as bmp");
    return {};
  }
  return XWindowsClipboardBMPConverter::bmpToDib(bmp.toStdString());
}
