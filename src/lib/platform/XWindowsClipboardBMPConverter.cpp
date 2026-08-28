/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2012 - 2016 Synergy App Ltd
 * SPDX-FileCopyrightText: (C) 2004 Chris Schoeneman
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "base/Log.h"

#include "platform/XWindowsClipboardBMPConverter.h"

#include <limits>

// BMP file header structure
struct CBMPHeader
{
public:
  uint16_t type;
  uint32_t size;
  uint16_t reserved1;
  uint16_t reserved2;
  uint32_t offset;
};

// BMP is little-endian
static inline uint32_t fromLEU32(const uint8_t *data)
{
  return static_cast<uint32_t>(data[0]) | (static_cast<uint32_t>(data[1]) << 8) |
         (static_cast<uint32_t>(data[2]) << 16) | (static_cast<uint32_t>(data[3]) << 24);
}

static inline uint16_t fromLEU16(const uint8_t *data)
{
  return static_cast<uint16_t>(data[0]) | (static_cast<uint16_t>(data[1]) << 8);
}

static constexpr uint32_t kBmpFileHeaderSize = 14;
static constexpr uint32_t kBitmapCoreHeaderSize = 12;
static constexpr uint32_t kBitmapInfoHeaderSize = 40;
static constexpr uint32_t kBiBitfields = 3;
static constexpr uint32_t kBiAlphaBitfields = 6;

static uint32_t dibPixelOffset(const std::string &dib)
{
  if (dib.size() < sizeof(uint32_t)) {
    return 0;
  }

  const auto *raw = reinterpret_cast<const uint8_t *>(dib.data());
  const uint32_t headerSize = fromLEU32(raw);
  if (headerSize < kBitmapCoreHeaderSize || headerSize > dib.size()) {
    return 0;
  }

  uint64_t pixelOffset = headerSize;
  if (headerSize == kBitmapCoreHeaderSize) {
    if (dib.size() < kBitmapCoreHeaderSize) {
      return 0;
    }
    const uint16_t bitCount = fromLEU16(raw + 10);
    if (bitCount <= 8) {
      pixelOffset += (uint64_t{1} << bitCount) * 3;
    }
  } else {
    if (headerSize < kBitmapInfoHeaderSize || dib.size() < kBitmapInfoHeaderSize) {
      return 0;
    }

    const uint16_t bitCount = fromLEU16(raw + 14);
    const uint32_t compression = fromLEU32(raw + 16);
    const uint32_t colorsUsed = fromLEU32(raw + 32);

    // BITMAPINFOHEADER stores bit masks immediately after its 40-byte
    // header. Newer V2/V3/V4/V5 headers include the masks in headerSize.
    if (headerSize == kBitmapInfoHeaderSize) {
      if (compression == kBiBitfields) {
        pixelOffset += 3 * sizeof(uint32_t);
      } else if (compression == kBiAlphaBitfields) {
        pixelOffset += 4 * sizeof(uint32_t);
      }
    }

    if (colorsUsed != 0) {
      pixelOffset += uint64_t{colorsUsed} * 4;
    } else if (bitCount <= 8) {
      pixelOffset += (uint64_t{1} << bitCount) * 4;
    }
  }

  if (pixelOffset > dib.size() || pixelOffset > std::numeric_limits<uint32_t>::max()) {
    return 0;
  }
  return static_cast<uint32_t>(pixelOffset);
}

static void toLE(uint8_t *&dst, char src)
{
  dst[0] = static_cast<uint8_t>(src);
  dst += 1;
}

static void toLE(uint8_t *&dst, uint16_t src)
{
  dst[0] = static_cast<uint8_t>(src & 0xffu);
  dst[1] = static_cast<uint8_t>((src >> 8) & 0xffu);
  dst += 2;
}

static void toLE(uint8_t *&dst, uint32_t src)
{
  dst[0] = static_cast<uint8_t>(src & 0xffu);
  dst[1] = static_cast<uint8_t>((src >> 8) & 0xffu);
  dst[2] = static_cast<uint8_t>((src >> 16) & 0xffu);
  dst[3] = static_cast<uint8_t>((src >> 24) & 0xffu);
  dst += 4;
}

//
// XWindowsClipboardBMPConverter
//

XWindowsClipboardBMPConverter::XWindowsClipboardBMPConverter(Display *display)
    : m_atom(XInternAtom(display, "image/bmp", False))
{
  // do nothing
}

IClipboard::Format XWindowsClipboardBMPConverter::getFormat() const
{
  return IClipboard::Format::Bitmap;
}

Atom XWindowsClipboardBMPConverter::getAtom() const
{
  return m_atom;
}

int XWindowsClipboardBMPConverter::getDataSize() const
{
  return 8;
}

std::string XWindowsClipboardBMPConverter::fromIClipboard(const std::string &bmp) const
{
  return dibToBmp(bmp);
}

std::string XWindowsClipboardBMPConverter::toIClipboard(const std::string &bmp) const
{
  return bmpToDib(bmp);
}

std::string XWindowsClipboardBMPConverter::dibToBmp(const std::string &dib)
{
  const uint32_t pixelOffset = dibPixelOffset(dib);
  if (pixelOffset == 0 || dib.size() > std::numeric_limits<uint32_t>::max() - kBmpFileHeaderSize) {
    LOG_DEBUG("rejecting malformed clipboard dib, size: %zu bytes", dib.size());
    return {};
  }

  // Create a BMP file header. A DIB can use a 40-byte BITMAPINFOHEADER,
  // or a larger V4/V5 header. The pixel offset must follow that complete
  // header (and any masks or color table), rather than always using 54.
  uint8_t header[14];
  uint8_t *dst = header;
  toLE(dst, 'B');
  toLE(dst, 'M');
  toLE(dst, static_cast<uint32_t>(kBmpFileHeaderSize + dib.size()));
  toLE(dst, static_cast<uint16_t>(0));
  toLE(dst, static_cast<uint16_t>(0));
  toLE(dst, kBmpFileHeaderSize + pixelOffset);
  return std::string(reinterpret_cast<const char *>(header), sizeof(header)) + dib;
}

std::string XWindowsClipboardBMPConverter::bmpToDib(const std::string &bmp)
{
  if (bmp.size() <= kBmpFileHeaderSize + sizeof(uint32_t)) {
    return {};
  }

  const auto *raw = reinterpret_cast<const uint8_t *>(bmp.data());
  if (raw[0] != 'B' || raw[1] != 'M') {
    return {};
  }

  const uint32_t filePixelOffset = fromLEU32(raw + 10);
  if (filePixelOffset < kBmpFileHeaderSize || filePixelOffset > bmp.size()) {
    return {};
  }

  std::string dib = bmp.substr(kBmpFileHeaderSize);
  const uint32_t naturalPixelOffset = dibPixelOffset(dib);
  if (naturalPixelOffset == 0 || filePixelOffset < kBmpFileHeaderSize + naturalPixelOffset) {
    return {};
  }

  // DIB data has no field equivalent to bfOffBits. Remove an optional gap
  // between the structured DIB header and pixels so the offset is derivable
  // when another platform recreates the BMP file header.
  if (filePixelOffset > kBmpFileHeaderSize + naturalPixelOffset) {
    dib = dib.substr(0, naturalPixelOffset) + bmp.substr(filePixelOffset);
  }
  return dib;
}
