// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright 2013-2017 Peter De Wachter and the brlaser contributors
// See COPYRIGHT.md.

#include "config.h"
#include "debug.h"
#include <iostream>
#include <typeinfo>

namespace {

template <typename T>
void dump(const char *name, const T &value) {
  std::cerr << "DEBUG: " PACKAGE ": page header: " << name << " = " << value << '\n';
}

template <typename T, int N>
void dump(const char *name, const T (&value)[N]) {
  std::cerr << "DEBUG: " PACKAGE ": page header: " << name << " =";
  for (int i = 0; i < N; ++i) {
    std::cerr << ' ' << value[i];
  }
  std::cerr << '\n';
}

void dump(const char *name, const char *value) {
  std::cerr << "DEBUG: " PACKAGE ": page header: " << name << " = \"" << value << "\"\n";
}

template <int N, int M>
void dump(const char *name, const char (&value)[N][M]) {
  std::cerr << "DEBUG: " PACKAGE ": page header: " << name << " =";
  for (int i = 0; i < N; ++i) {
    std::cerr << " \"" << value[i] << '"';
  }
  std::cerr << '\n';
}

}  // namespace


void dump_page_header(const cups_page_header2_t &h) {
#define d(f) dump(#f, h.f)
  d(MediaClass);
  d(MediaColor);
  d(MediaType);
  d(OutputType);
  d(AdvanceDistance);
  d(AdvanceMedia);
  d(Collate);
  d(CutMedia);
  d(Duplex);
  d(HWResolution);
  d(ImagingBoundingBox);
  d(InsertSheet);
  d(Jog);
  d(LeadingEdge);
  d(Margins);
  d(ManualFeed);
  d(MediaPosition);
  d(MediaWeight);
  d(MirrorPrint);
  d(NegativePrint);
  d(NumCopies);
  d(Orientation);
  d(OutputFaceUp);
  d(PageSize);
  d(Separations);
  d(TraySwitch);
  d(Tumble);
  d(cupsWidth);
  d(cupsHeight);
  d(cupsMediaType);
  d(cupsBitsPerColor);
  d(cupsBitsPerPixel);
  d(cupsBytesPerLine);
  d(cupsColorOrder);
  d(cupsColorSpace);
  d(cupsCompression);
  d(cupsRowCount);
  d(cupsRowFeed);
  d(cupsRowStep);
  d(cupsNumColors);
  d(cupsBorderlessScalingFactor);
  d(cupsPageSize);
  d(cupsImagingBBox);
  d(cupsInteger);
  d(cupsReal);
  d(cupsString);
  d(cupsMarkerType);
  d(cupsRenderingIntent);
  d(cupsPageSizeName);
#undef d
}
