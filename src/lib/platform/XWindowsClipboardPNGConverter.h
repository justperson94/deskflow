/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "platform/XWindowsClipboard.h"

//! Convert Deskflow bitmap data to/from the X11 image/png target.
class XWindowsClipboardPNGConverter : public IXWindowsClipboardConverter
{
public:
  explicit XWindowsClipboardPNGConverter(Display *display);
  ~XWindowsClipboardPNGConverter() override = default;

  IClipboard::Format getFormat() const override;
  Atom getAtom() const override;
  int getDataSize() const override;
  std::string fromIClipboard(const std::string &data) const override;
  std::string toIClipboard(const std::string &data) const override;

  static std::string encodePng(const std::string &dib);
  static std::string decodePng(const std::string &png);

private:
  Atom m_atom;
};
